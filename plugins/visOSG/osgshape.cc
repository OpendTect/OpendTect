/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgshape.h"

#include "osgcoord.h"
#include "osgdrawstyle.h"
#include "osgmaterial.h"
#include "osgnodebundle.h"
#include "osgnormals.h"
#include "osgtexturechannels.h"
#include "osgtexturecoords.h"
#include "visbackend.h"
#include "viscoord.h"
#include "visdrawstyle.h"
#include "vismaterial.h"
#include "visnormals.h"
#include "visosg.h"
#include "vistexturechannels.h"
#include "vistexturecoords.h"
#include <osg/CullFace>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/LightModel>
#include <osg/LineStipple>
#include <osgGeo/LayeredTexture>
#include <osgUtil/CullVisitor>
#include <osgUtil/SmoothingVisitor>

#include <algorithm>

namespace visBase
{

void OSGShapePart::initClass()
{
    ShapePart::factory().addCreator( createPart, sKeyOSGBackend() );
}


ShapePart* OSGShapePart::createPart( VertexShape& shape )
{
    return new OSGShapePart( shape );
}


void OSGShapePart::applyRenderLighting( osg::StateSet& stateset, bool yn )
{
    stateset.setMode( GL_LIGHTING, yn ? osg::StateAttribute::ON
				      : osg::StateAttribute::OFF );
}


void OSGShapePart::applyRenderMode( osg::StateSet& stateset, RenderMode mode )
{
    osg::ref_ptr<osg::LightModel> lightmodel = new osg::LightModel;
    lightmodel->setTwoSided( true );
    stateset.setAttributeAndModes( lightmodel, osg::StateAttribute::ON );
    stateset.removeAttribute( osg::StateAttribute::CULLFACE );
    if ( mode == RenderBothSides )
	return;

    osg::ref_ptr<osg::CullFace> cullface = new osg::CullFace;
    cullface->setMode( mode>=RenderFrontSide ? osg::CullFace::FRONT
					     : osg::CullFace::BACK );
    stateset.setAttributeAndModes( cullface, osg::StateAttribute::ON );
}


void OSGShapePart::enableRenderLighting( bool yn )
{
    osg::StateSet* stateset = OSGNodeBundle::stateSet( owner_ );
    if ( stateset )
	applyRenderLighting( *stateset, yn );
}


void OSGShapePart::setRenderMode( RenderMode mode )
{
    osg::StateSet* stateset = OSGNodeBundle::stateSet( owner_ );
    if ( stateset )
	applyRenderMode( *stateset, mode );
}

//=============================================================================

class OSGShapePart::TextureCallbackHandler :
				public osgGeo::LayeredTexture::Callback
{
public:
    explicit TextureCallbackHandler( OSGShapePart& part )
	: part_(part)
    {}

    void requestRedraw() const override	{ part_.forceRedraw( true ); }

protected:
    OSGShapePart&		part_;
};


class OSGShapePart::NodeCallbackHandler : public osg::NodeCallback
{
public:
    explicit NodeCallbackHandler( OSGShapePart& part )
	: part_(part)
    {}

    void		operator()(osg::Node*,osg::NodeVisitor*) override;
    void		updateTexture();

protected:
    OSGShapePart&		part_;
};


#define mGetLayeredTexture( laytex ) \
    TextureChannels* channels = part_.textureChannels(); \
    osgGeo::LayeredTexture* laytex = channels \
	? dCast(OSGTextureChannels*,channels)->getOsgTexture() : nullptr;

void OSGShapePart::NodeCallbackHandler::operator()( osg::Node* node,
						    osg::NodeVisitor* nv )
{
    mGetLayeredTexture( laytex );

    if ( laytex && nv->getVisitorType()==osg::NodeVisitor::UPDATE_VISITOR )
    {
	part_.forceRedraw( false );

	if ( part_.needsTextureUpdate() || laytex->needsRetiling() )
	    updateTexture();

	traverse( node, nv );
    }
    else if ( laytex && nv->getVisitorType()==osg::NodeVisitor::CULL_VISITOR )
    {
	auto* cv = dCast(osgUtil::CullVisitor*,nv);
	if ( laytex->getSetupStateSet() )
	    cv->pushStateSet( laytex->getSetupStateSet() );

	traverse( node, nv );

	if ( laytex->getSetupStateSet() )
	    cv->popStateSet();
    }
    else
	traverse( node, nv );
}


void OSGShapePart::NodeCallbackHandler::updateTexture()
{
    mGetLayeredTexture( laytex );

    if ( !laytex || !part_.geom_ || !part_.textureCoords() )
	return;

    laytex->setTextureSizePolicy( osgGeo::LayeredTexture::AnySize );
    laytex->reInitTiling();

#ifdef __debug__
    const Coord size( Conv::to<Coord>(laytex->imageEnvelopeSize()) );
    if ( size.x_>laytex->maxTextureSize() || size.y_>laytex->maxTextureSize() )
    {
	pErrMsg( "Texture size overflow, because tiling not yet supported" );
    }

    const int nrcoords = part_.coordinates()->size();
    const int nrtexturecoords = part_.textureCoords()->size();
    if ( laytex->isOn() && nrcoords!=nrtexturecoords )
    {
	pErrMsg( "One texture coordinate per vertex expected" );
    }
#endif

    const osg::Vec2f origin( 0.0f, 0.0f );
    const osg::Vec2f opposite( laytex->textureEnvelopeSize() );
    std::vector<osgGeo::LayeredTexture::TextureCoordData> tcdata;

    part_.geom_->setStateSet( !laytex->isOn() ? nullptr :
		    laytex->createCutoutStateSet(origin, opposite, tcdata) );

    const int maxbuiltin = osgGeo::LayeredTexture::maxBuiltinTextureCoords();
    const int nrunits = laytex->nrTextureUnits();
    for ( int unit=0; unit<nrunits && unit<maxbuiltin; unit++ )
	part_.geom_->setTexCoordArray( unit, nullptr );

    auto* osgtexcoords = dCast(OSGTextureCoords*,part_.textureCoords());
    osg::Vec2Array* sharedcoords =
		osgtexcoords ? osgtexcoords->osgArray() : nullptr;
    for ( int idx=0; idx<tcdata.size(); idx++ )
    {
	const int unit = tcdata[idx]._textureUnit;
	if ( unit<0 || unit>=maxbuiltin )
	    continue;

	part_.geom_->setTexCoordArray( unit, sharedcoords );
    }

    if ( !tcdata.empty() )
	part_.geom_->setTexCoordArray( 0, sharedcoords );

    part_.setTextureUpdate( false );
}


//=============================================================================

OSGShapePart::OSGShapePart( VertexShape& owner )
    : ShapePart(owner)
    , root_(new osg::Group)
    , geode_(new osg::Geode)
    , geom_(new osg::Geometry)
{
    OSGNodeBundle::setNode( owner_, root_ );

    nodecallbackhandler_ = new NodeCallbackHandler( *this );
    refOsgPtr( nodecallbackhandler_ );
    root_->setCullCallback( nodecallbackhandler_ );
    texturecallbackhandler_ = new TextureCallbackHandler( *this );
    refOsgPtr( texturecallbackhandler_ );

    geom_->setDataVariance( osg::Object::STATIC );
    geode_->addDrawable( geom_.get() );
    root_->addChild( geode_.get() );
    useVertexBufferRender( false );
}


OSGShapePart::~OSGShapePart()
{
    if ( owner_.getMaterial() )
	detachMaterial( *owner_.getMaterial() );

    setTextureChannels( textureChannels(), nullptr );
    unRefOsgPtr( texturecallbackhandler_ );
    forceRedraw( false );
    if ( nodecallbackhandler_ )
	root_->setCullCallback( nullptr );

    unRefOsgPtr( nodecallbackhandler_ );
}


void OSGShapePart::useVertexBufferRender( bool yn )
{
    geom_->setUseDisplayList( !yn );
    geom_->setUseVertexBufferObjects( yn );
}


void OSGShapePart::setCoordinates( Coordinates* coords )
{
    auto* osgcoords = dCast(OSGCoordinates*,coords);
    geom_->setVertexArray( osgcoords ? osgcoords->osgArray() : nullptr );
}


void OSGShapePart::setLineStyleOverride( DrawStyle* drawstyle )
{
    auto* osgdrawstyle = dCast(OSGDrawStyle*,drawstyle);
    osg::LineStipple* stipple =
		osgdrawstyle ? osgdrawstyle->getLineStipple() : nullptr;
    if ( !stipple )
	return;

    geom_->getOrCreateStateSet()->setAttributeAndModes( stipple,
		    osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE );
}


void OSGShapePart::setPrimitiveType( Geometry::PrimitiveSet::PrimitiveType tp )
{
    if ( tp==Geometry::PrimitiveSet::Lines ||
	 tp==Geometry::PrimitiveSet::LineStrips ||
	 tp==Geometry::PrimitiveSet::Points )
    {
	geom_->getOrCreateStateSet()->setMode( GL_LIGHTING,
					       osg::StateAttribute::OFF );
    }
}


void OSGShapePart::dirtyCoordinates( bool autonormals,
				     VertexShape::BindType normalbind )
{
    geom_->dirtyGLObjects();
    geom_->dirtyBound();
    if ( autonormals )
    {
	osgUtil::SmoothingVisitor::smooth( *geom_ );
	geom_->setNormalBinding(
		osg::Geometry::AttributeBinding(normalbind) );
    }
}


void OSGShapePart::dirtyGeometry()
{
    geom_->dirtyGLObjects();
}


Coord3 OSGShapePart::getComputedNormal( int idx ) const
{
    const auto* osgnormals =
		dCast(const osg::Vec3Array*,geom_->getNormalArray());
    if ( !osgnormals || idx<0 || idx>=int(osgnormals->size()) )
	return Coord3( 0., 0., 0. );

    return Conv::to<Coord3>( (*osgnormals)[idx] );
}


void OSGShapePart::attachMaterial( Material& mat )
{
    auto* osgmat = dCast(OSGMaterial*,&mat);
    if ( osgmat )
	osgmat->attachGeometry( geom_.get() );
}


void OSGShapePart::detachMaterial( Material& mat )
{
    auto* osgmat = dCast(OSGMaterial*,&mat);
    if ( osgmat )
	osgmat->detachGeometry( geom_.get() );

    geom_->setColorArray( nullptr );
}


void OSGShapePart::setNormals( Normals* normals,
			       VertexShape::BindType normalbind )
{
    auto* osgnormals = dCast(OSGNormals*,normals);
    geom_->setNormalArray( osgnormals ? osgnormals->osgArray() : nullptr );
    if ( normals )
	setNormalBinding( normalbind );
}


void OSGShapePart::setNormalBinding( VertexShape::BindType normalbind )
{
    geom_->setNormalBinding( osg::Geometry::AttributeBinding(normalbind) );
}

//=============================================================================

void OSGShapePart::setTextureChannels( TextureChannels* prev,
				      TextureChannels* next )
{
    if ( prev && texturecallbackhandler_ )
	dCast(OSGTextureChannels*,prev)->getOsgTexture()->removeCallback(
						texturecallbackhandler_ );

    if ( next && texturecallbackhandler_ )
	dCast(OSGTextureChannels*,next)->getOsgTexture()->addCallback(
						texturecallbackhandler_ );
}


const unsigned char* OSGShapePart::getTextureData( int& width, int& height,
						   int& pixelsz ) const
{
    const TextureChannels* channels = textureChannels();
    const osgGeo::LayeredTexture* laytex = channels
		? dCast(const OSGTextureChannels*,channels)->getOsgTexture()
		: nullptr;
    auto* laytexture = const_cast<osgGeo::LayeredTexture*>( laytex );
    if ( !laytexture )
	return nullptr;

    const osg::Image* img = laytexture->getCompositeTextureImage();
    if ( !img )
	return nullptr;

    width = img->s();
    height = img->t();
    pixelsz = img->getPixelSizeInBits();
    return img->data();
}


void OSGShapePart::forceRedraw( bool yn )
{
    Threads::Locker lckr( redrawlock_, Threads::Locker::WriteLock );
    if ( isredrawing_!=yn && nodecallbackhandler_ )
    {
	isredrawing_ = yn;
	root_->setUpdateCallback( yn ? nodecallbackhandler_ : nullptr );
    }
}


//=============================================================================


void OSGShapePart::addPrimitiveSet( Geometry::PrimitiveSet& ps )
{
    auto* osgps = dCast(OSGPrimitiveSet*,&ps);
    if ( osgps )
	geom_->addPrimitiveSet( osgps->getPrimitiveSet() );
}


void OSGShapePart::removePrimitiveSet( const Geometry::PrimitiveSet& ps )
{
    const auto* osgps = dCast(const OSGPrimitiveSet*,&ps);
    if ( !osgps )
	return;

    const int idx = geom_->getPrimitiveSetIndex( osgps->getPrimitiveSet() );
    geom_->removePrimitiveSet( idx );
}


void OSGShapePart::removeAllPrimitiveSets()
{
    for ( int idx=geom_->getNumPrimitiveSets()-1; idx>=0; idx-- )
	geom_->removePrimitiveSet( idx );
}


#define mImplOsgFuncs \
osg::PrimitiveSet* getPrimitiveSet() override { return element_.get(); } \
const osg::PrimitiveSet* getPrimitiveSet() const override \
{ return element_.get(); } \
void setPrimitiveType( Geometry::PrimitiveSet::PrimitiveType tp ) override \
{ \
    Geometry::PrimitiveSet::setPrimitiveType( tp ); \
    element_->setMode( getGLEnum( getPrimitiveType() )); \
}


/*!\brief An osg::DrawElements* that draws nothing while it has no indices.
  osg::DrawElements*::draw passes &front() to GL, which asserts on an empty
  vector in Debug builds. The sets are empty between their creation and the
  first set() or append(), and after setEmpty(). */

template <class T>
class OSGDrawElements : public T
{
public:
    void draw( osg::State& state, bool usevbo ) const override
    {
	if ( !this->empty() )
	    T::draw( state, usevbo );
    }
};


template <class DrawElementsType>
class OSGIndexedPrimitiveSet : public Geometry::IndexedPrimitiveSet,
			       public OSGPrimitiveSet
{
public:
			typedef OSGDrawElements<DrawElementsType> T;

			OSGIndexedPrimitiveSet()
			    : element_( new T ) {}

			mImplOsgFuncs
    void		setEmpty() override
			{ element_->erase(element_->begin(),element_->end()); }
    void		append( int idx ) override
			{ element_->push_back( idx ); }
    int			pop() override { return 0; }
    int			set(int,int) override { return 0; }

    void set( const int* ptr, int num ) override
    {
	element_->clear();
	element_->reserve( num );
	for ( int idx=0; idx<num; idx++, ptr++ )
	    element_->push_back( *ptr );
    }
    void append( const int* ptr, int num ) override
    {
	element_->reserve( size() +num );
	for ( int idx=0; idx<num; idx++, ptr++ )
	    element_->push_back( *ptr );
    }

    int get( int idx ) const override
    {
	if ( idx >= size())
	    return 0;
	else
	    return element_->at( idx );
    }

    int	size() const override
    {
	return element_->size();
    }

    int	indexOf( const int idx ) override
    {
	typename T::const_iterator res = std::find(
	    element_->begin(), element_->end(), idx );
	if ( res==element_->end() ) return -1;
	return sCast( int,res-element_->begin() );
    }

    osg::ref_ptr<T>	element_;
};


class OSGRangePrimitiveSet : public Geometry::RangePrimitiveSet,
			     public OSGPrimitiveSet
{
public:
			OSGRangePrimitiveSet()
			    : element_( new osg::DrawArrays )
			{}

			mImplOsgFuncs

    int			size() const override   { return element_->getCount();}
    int			get(int idx) const override
			{ return element_->getFirst()+idx;}

    void		setRange( const Interval<int>& rg ) override
    {
	element_->setFirst( rg.start_ );
	element_->setCount( rg.width(false)+1 );
    }

    Interval<int>	getRange() const override
    {
	const int first = element_->getFirst();
	return Interval<int>( first, first+element_->getCount()-1 );
    }

    int			indexOf( const int ) override	{ return -1; }
    void		append( int ) override				{};
    void		append(const int* ptr, int num) override	{};
    void		setEmpty() override				{};

    osg::ref_ptr<osg::DrawArrays> element_;
};


Geometry::PrimitiveSet*
    OSGPrimitiveSetCreator::doCreate( bool indexed, bool large )
{
    if ( indexed )
	return large
	       ? static_cast<Geometry::IndexedPrimitiveSet*>(
			new OSGIndexedPrimitiveSet<osg::DrawElementsUInt> )
	       : static_cast<Geometry::IndexedPrimitiveSet*>(
			new OSGIndexedPrimitiveSet<osg::DrawElementsUShort> );

    return new OSGRangePrimitiveSet;
}

} // namespace visBase
