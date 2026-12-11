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
#include "visbackend.h"
#include "viscoord.h"
#include "visdrawstyle.h"
#include "vismaterial.h"
#include "visnormals.h"
#include "visosg.h"
#include <osg/CullFace>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/LightModel>
#include <osg/LineStipple>
#include <osgUtil/SmoothingVisitor>

#include <algorithm>

// Textures: back when the Textures group is converted
#if 0
#include "osgtexturecoords.h"
#include "vistexturechannels.h"
#include "vistexturecoords.h"
#include <osgGeo/LayeredTexture>
#include <osgUtil/CullVisitor>
#endif // Textures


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

// Textures: back when the Textures group is converted; moves into
// OSGShapePart then
#if 0
class VertexShape::TextureCallbackHandler :
				public osgGeo::LayeredTexture::Callback
{
public:
    TextureCallbackHandler( VertexShape& vtxshape )
	: vtxshape_( vtxshape )
    {}

    void requestRedraw() const override		{ vtxshape_.forceRedraw(); }

protected:
    VertexShape&		vtxshape_;
};


class VertexShape::NodeCallbackHandler: public osg::NodeCallback
{
public:
    NodeCallbackHandler( VertexShape& vtxshape )
	: vtxshape_( vtxshape )
    {}

    void		operator()(osg::Node*,osg::NodeVisitor*) override;
    void		updateTexture();

protected:
    VertexShape&		vtxshape_;
};


#define mGetLayeredTexture( laytex ) \
    osgGeo::LayeredTexture* laytex = \
		vtxshape_.channels_ ? vtxshape_.channels_->getOsgTexture() : 0;

void VertexShape::NodeCallbackHandler::operator()( osg::Node* node,
						   osg::NodeVisitor* nv )
{
    mGetLayeredTexture( laytex );

    if ( laytex && nv->getVisitorType()==osg::NodeVisitor::UPDATE_VISITOR )
    {
	vtxshape_.forceRedraw( false );

	if ( vtxshape_.needstextureupdate_ || laytex->needsRetiling() )
	    updateTexture();

	traverse( node, nv );
    }
    else if ( laytex && nv->getVisitorType()==osg::NodeVisitor::CULL_VISITOR )
    {
	osgUtil::CullVisitor* cv = dynamic_cast<osgUtil::CullVisitor*>(nv);
	if ( laytex->getSetupStateSet() )
	    cv->pushStateSet( laytex->getSetupStateSet() );

	traverse( node, nv );

	if ( laytex->getSetupStateSet() )
	    cv->popStateSet();
    }
    else
	traverse( node, nv );
}


void VertexShape::NodeCallbackHandler::updateTexture()
{
    mGetLayeredTexture( laytex );

    if ( !laytex || !vtxshape_.osggeom_ || !vtxshape_.texturecoords_ )
	return;

    laytex->setTextureSizePolicy( osgGeo::LayeredTexture::AnySize );
    laytex->reInitTiling();

#ifdef __debug__
    const Coord size( Conv::to<Coord>(laytex->imageEnvelopeSize()) );
    if ( size.x_>laytex->maxTextureSize() || size.y_>laytex->maxTextureSize() )
    {
	pErrMsg( "Texture size overflow, because tiling not yet supported" );
    }

    const int nrcoords = vtxshape_.coords_->size();
    const int nrtexturecoords = vtxshape_.texturecoords_->size();
    if ( laytex->isOn() && nrcoords!=nrtexturecoords )
    {
	pErrMsg( "One texture coordinate per vertex expected" );
    }
#endif

    const osg::Vec2f origin( 0.0f, 0.0f );
    const osg::Vec2f opposite( laytex->textureEnvelopeSize() );
    std::vector<osgGeo::LayeredTexture::TextureCoordData> tcdata;

    vtxshape_.osggeom_->setStateSet( !laytex->isOn() ? 0 :
		    laytex->createCutoutStateSet(origin, opposite, tcdata) );

    const int maxbuiltin = osgGeo::LayeredTexture::maxBuiltinTextureCoords();
    const int nrunits = laytex->nrTextureUnits();
    for ( int unit=0; unit<nrunits && unit<maxbuiltin; unit++ )
	vtxshape_.osggeom_->setTexCoordArray( unit, 0 );

    auto* osgtexcoords =
		dCast(OSGTextureCoords*,vtxshape_.texturecoords_.ptr());
    osg::Vec2Array* sharedcoords =
		osgtexcoords ? osgtexcoords->osgArray() : nullptr;
    for ( int idx=0; idx<tcdata.size(); idx++ )
    {
	const int unit = tcdata[idx]._textureUnit;
	if ( unit<0 || unit>=maxbuiltin )
	    continue;

	vtxshape_.osggeom_->setTexCoordArray( unit, sharedcoords );
    }

    if ( !tcdata.empty() )
	vtxshape_.osggeom_->setTexCoordArray( 0, sharedcoords );

    vtxshape_.setUpdateVar( vtxshape_.needstextureupdate_ , false );
}
#endif // Textures


//=============================================================================

OSGShapePart::OSGShapePart( VertexShape& owner )
    : ShapePart(owner)
    , root_(new osg::Group)
    , geode_(new osg::Geode)
    , geom_(new osg::Geometry)
{
    OSGNodeBundle::setNode( owner_, root_ );

// Textures
#if 0
    nodecallbackhandler_ = new NodeCallbackHandler( *this );
    refOsgPtr( nodecallbackhandler_ );
    node_->setCullCallback( nodecallbackhandler_ );
    texturecallbackhandler_ = new TextureCallbackHandler( *this );
    refOsgPtr( texturecallbackhandler_ );
#endif // Textures

    geom_->setDataVariance( osg::Object::STATIC );
    geode_->addDrawable( geom_.get() );
    root_->addChild( geode_.get() );
    useVertexBufferRender( false );
}


OSGShapePart::~OSGShapePart()
{
    if ( owner_.getMaterial() )
	detachMaterial( *owner_.getMaterial() );

// Textures
#if 0
    setTextureChannels( nullptr );
    unRefOsgPtr( texturecallbackhandler_ );
    forceRedraw( false );
    if ( nodecallbackhandler_ )
	node_->setCullCallback( nullptr );

    unRefOsgPtr( nodecallbackhandler_ );
#endif // Textures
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

// Textures: back when the Textures group is converted; moves into
// OSGShapePart then
#if 0
void VertexShape::setTextureChannels( TextureChannels* channels )
{
    if ( channels_ && texturecallbackhandler_ )
	channels_->getOsgTexture()->removeCallback( texturecallbackhandler_ );

    channels_ = channels;

    if ( channels_ && texturecallbackhandler_ )
	channels_->getOsgTexture()->addCallback( texturecallbackhandler_ );

    setUpdateVar( needstextureupdate_, true );
}


const unsigned char* VertexShape::getTextureData( int& width, int& height,
    int& pixelsz ) const
{
    const osgGeo::LayeredTexture* laytex =
	channels_ ? channels_->getOsgTexture() : 0;

    osgGeo::LayeredTexture* laytexture =
	const_cast<osgGeo::LayeredTexture*>( laytex );

    if ( !laytexture ) return 0;

    const osg::Image* img = laytexture->getCompositeTextureImage();
    if ( !img ) return 0;
    width = img->s();
    height = img->t();
    pixelsz = img->getPixelSizeInBits();

    return img->data();
}


void VertexShape::forceRedraw( bool yn )
{
    Threads::Locker lckr( redrawlock_, Threads::Locker::WriteLock );
    if ( isredrawing_!=yn && nodecallbackhandler_ )
    {
	isredrawing_ = yn;
	node_->setUpdateCallback( yn ? nodecallbackhandler_ : 0 );
    }
}


void VertexShape::setUpdateVar( bool& variable, bool yn )
{
    if ( yn )
	forceRedraw( true );

    variable = yn;
}
#endif // Textures

//=============================================================================


void OSGShapePart::addPrimitiveSet( Geometry::PrimitiveSet& ps )
{
    auto* osgps = dCast(OSGPrimitiveSet*,&ps);
    if ( osgps )
	geom_->addPrimitiveSet( osgps->getPrimitiveSet() );
}


void OSGShapePart::removePrimitiveSet( const Geometry::PrimitiveSet& ps )
{
    // getPrimitiveSet() is not const; the OSG set is only looked up here
    auto* osgps = dCast(OSGPrimitiveSet*,
			const_cast<Geometry::PrimitiveSet*>(&ps));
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
void setPrimitiveType( Geometry::PrimitiveSet::PrimitiveType tp ) override \
{ \
    Geometry::PrimitiveSet::setPrimitiveType( tp ); \
    element_->setMode( getGLEnum( getPrimitiveType() )); \
}


template <class T>
class OSGIndexedPrimitiveSet : public Geometry::IndexedPrimitiveSet,
			       public OSGPrimitiveSet
{
public:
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
