/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdataobject.h"
#include "visannot.h"
#include "visosg.h"
#include "axislayout.h"
#include "iopar.h"
#include "ranges.h"
#include "samplingdata.h"
#include "survinfo.h"
#include "threadwork.h"
#include "uistring.h"
#include "vistext.h"
#include "visdatagroup.h"
#include "vismaterial.h"
#include "visosg.h"
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/Switch>
#include <osg/Shader>
#include <osgGeo/OneSideRender>
#include <osgGeo/VolumeTechniques>

mCreateFactoryEntry( visBase::Annotation )

namespace visBase
{
#define mImplSwitches( str, node ) \
void Annotation::show##str( bool yn ) \
{ \
    if ( yn==is##str##Shown() ) \
	return; \
    if ( yn ) \
    { \
	addChild( node ); \
    } \
    else \
    { \
	removeChild( node ); \
    } \
} \
 \
 \
bool Annotation::is##str##Shown() const \
{ \
    return childIndex( node )!=-1; \
}
Annotation::Annotation( const char* backendkey )
    : VisualObjectImpl( backendkey, false )
    , geode_(new osg::Geode)
    , gridlines_(new osgGeo::OneSideRender)
    , scale_(false)
    , tkzs_(true)
{
    ref();
    axisnames_ = Text2::create( backendKey() );
    axisannot_ = Text2::create( backendKey() );
    tkzsdefaultscale_ = getNiceScale( tkzs_ );

    OSGDataObject::stateSet(*this)->setMode( GL_LIGHTING, osg::StateAttribute::OFF );
    refOsgPtr( geode_ );
    addChild( geode_ );

    scalefactor_[0] = scalefactor_[1] = scalefactor_[2] = 1.;

    annotcolor_ = OD::Color::White();

    setPickable( false, false );

    osg::Vec3f ptr[8];

    ptr[0] = osg::Vec3f( 0, 0, 0 );
    ptr[1] = osg::Vec3f( 0, 0, 1 );
    ptr[2] = osg::Vec3f( 0, 1, 1 );
    ptr[3] = osg::Vec3f( 0, 1, 0 );
    ptr[4] = osg::Vec3f( 1, 0, 0 );
    ptr[5] = osg::Vec3f( 1, 0, 1 );
    ptr[6] = osg::Vec3f( 1, 1, 1 );
    ptr[7] = osg::Vec3f( 1, 1, 0 );

    osg::ref_ptr<osg::Vec3Array> coords = new osg::Vec3Array( 8, ptr );
    box_ = new osg::Geometry;
    refOsgPtr( box_ );
    box_->setName( "Box" );

    box_->setVertexArray( coords );

    GLubyte indices[] = { 0, 1, 1, 2, 2, 3, 3, 0,
			   4, 5, 5, 6, 6, 7, 7, 4,
			   0, 4, 1, 5, 2, 6, 3, 7 };

    box_->addPrimitiveSet(
	    new osg::DrawElementsUByte( GL_LINES, 24, indices  ) );

    geode_->addDrawable( box_ );

    addChild( axisannot_.ptr() );
    addChild( axisnames_.ptr() );

#define mAddText \
    { \
	const int txtidx = axisnames_->addText(); \
	text = axisnames_->text( txtidx ); \
	text->setJustification( Text::Right ); \
    }

    Text* text = nullptr;
    mAddText mAddText mAddText

    refOsgPtr( gridlines_ );
    gridlinecoords_ = new osg::Vec3Array;
    refOsgPtr( gridlinecoords_ );
    updateTextPos();

    mAttachCB( getMaterial()->change, Annotation::updateTextColor );
    getMaterial()->setColor( annotcolor_ );
    unRefNoDelete();
}


Annotation::~Annotation()
{
    detachAllNotifiers();
    unRefOsgPtr( box_ );
    unRefOsgPtr( gridlinecoords_ );
    unRefOsgPtr( geode_ );
    unRefOsgPtr( gridlines_ );
}


void Annotation::firstTraversal( CallBacker* )
{
    RefMan<DataObject> dataobj = scene_.get();
    RefMan<Scene> scene = dynamic_cast<Scene*>( dataobj.ptr() );
    if ( !scene )
	return;

    //Only once per scene, hence detaching
    mDetachCB( scene->contextIsUp, Annotation::firstTraversal );
    if ( allowshading_ && osgGeo::RayTracedTechnique::isShadingSupported() )
    {
	osg::ref_ptr<osg::Program> program = new osg::Program;

	BufferString code =
	    "void main(void)\n"
	    "{\n"
	    "	 gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;"
	    "	 gl_FrontColor = gl_FrontMaterial.diffuse;"
	    "}\n";

	osg::ref_ptr<osg::Shader> vertexShader =
		new osg::Shader( osg::Shader::VERTEX, code.str() );
	program->addShader( vertexShader.get() );

	const float factor = 1.1;
	code = "void main(void)\n"
	       "{\n"
	       "    gl_FragDepth = gl_FragCoord.z";

	code.add(" * ").add(toStringDec(factor,1) );
	code.add(";\n");
	code.add(""
		 "    if ( gl_FragDepth>0.999999 ) gl_FragDepth = 0.999999; \n"
		 "    gl_FragColor.a = gl_FrontMaterial.diffuse.a;\n"
		 "    gl_FragColor.rgb = gl_Color.rgb;\n"
		 "}\n");

	osg::ref_ptr<osg::Shader> fragmentShader =
		new osg::Shader( osg::Shader::FRAGMENT, code.str() );
	program->addShader( fragmentShader.get() );

	gridlines_->getOrCreateStateSet()->setAttributeAndModes(program.get());
    }
}


void Annotation::setDisplayTransformation( const Transformation* tr )
{
    displaytrans_ = tr;
    setTrcKeyZSampling( tkzs_ );
}


mImplSwitches( Text, OSGDataObject::node(*axisnames_) )
mImplSwitches( Scale, OSGDataObject::node(*axisannot_) )
mImplSwitches( GridLines, gridlines_ )


const FontData& Annotation::getFont() const
{
    return axisnames_->text()->getFontData();
}

void Annotation::setTrcKeyZSampling( const TrcKeyZSampling& tkzs )
{
    tkzs_ = tkzs;
    tkzsdefaultscale_ = getNiceScale( tkzs_ );
    updateAutoScale();

    const Interval<int> inlrg = tkzs.hsamp_.inlRange();
    const Interval<int> crlrg = tkzs.hsamp_.crlRange();
    const Interval<float>& zrg = tkzs.zsamp_;

    setCorner( 0, inlrg.start_, crlrg.start_, zrg.start_ );
    setCorner( 1, inlrg.stop_, crlrg.start_, zrg.start_ );
    setCorner( 2, inlrg.stop_, crlrg.stop_, zrg.start_ );
    setCorner( 3, inlrg.start_, crlrg.stop_, zrg.start_ );
    setCorner( 4, inlrg.start_, crlrg.start_, zrg.stop_ );
    setCorner( 5, inlrg.stop_, crlrg.start_, zrg.stop_ );
    setCorner( 6, inlrg.stop_, crlrg.stop_, zrg.stop_ );
    setCorner( 7, inlrg.start_, crlrg.stop_, zrg.stop_ );

    box_->dirtyBound();
    box_->dirtyDisplayList();
    geode_->dirtyBound();

    updateTextPos();
    updateGridLines();
}


const TrcKeyZSampling& Annotation::getTrcKeyZSampling() const
{ return tkzs_; }


void Annotation::setCorner( int idx, float x, float y, float z )
{
    auto* cornercoords = sCast(const osg::Vec3f*,
			       box_->getVertexArray()->getDataPointer());
    osg::Vec3f& coord = cCast(osg::Vec3&,cornercoords[idx]);
    Coord3 crd;
    mVisTrans::transform( displaytrans_.ptr(), Coord3(x,y,z), crd );
    coord = Conv::to<osg::Vec3f>( crd );
}


void Annotation::updateGridLines()
{
    osg::Vec3Array* coords = mGetOsgVec3Arr( gridlinecoords_ );

    for ( int idx=gridlines_->getNumDrawables()-1; idx>=0; idx-- )
	gridlines_->removeDrawable( gridlines_->getDrawable( idx ) );

    for ( int idx=gridlines_->getNumDrawables(); idx<6; idx++ )
    {
	osg::Geometry* geometry = new osg::Geometry;
	gridlines_->addDrawable( geometry );
	geometry->setVertexArray( mGetOsgVec3Arr(gridlinecoords_) );
	geometry->addPrimitiveSet(
		    new osg::DrawElementsUByte( osg::PrimitiveSet::LINES) );
    }

#define mGetDrawElements( i ) \
    ((osg::DrawElementsUByte*) \
     ((osg::Geometry*)gridlines_->getDrawable(i))->getPrimitiveSet(0))

    for ( int idx=0; idx<6; idx++ )
    {
	mGetDrawElements(idx)->resize( 0 );
    }

    coords->resize( 0 );

    auto* cornercoords = sCast(const osg::Vec3f*,
			       box_->getVertexArray()->getDataPointer());
    for ( int dim=0; dim<3; dim++ )
    {
	const double currscalefact = scalefactor_[dim];
	osg::Vec3 p0;
	osg::Vec3 p1;
	getAxisCoords( dim, p0, p1 );

	osg::Vec3 dir(0,0,0);
	dir[dim] = 1;
	Coord3 dircrd = Conv::to<Coord3>( dir );
	mVisTrans::transformDir( displaytrans_.ptr(), dircrd );
	dir = Conv::to<osg::Vec3>( dircrd );
	dir.normalize();

	Coord3 lstart0c, lstart1c;
	mVisTrans::transform( displaytrans_.ptr(), Conv::to<Coord3>(p0),
			      lstart0c );
	mVisTrans::transform( displaytrans_.ptr(), Conv::to<Coord3>(p1),
			      lstart1c );
	const osg::Vec3 lstart0 = Conv::to<osg::Vec3>( lstart0c );
	const osg::Vec3 lstart1 = Conv::to<osg::Vec3>( lstart1c );
	gridlines_->setLine( dim*2, osgGeo::Line3(lstart0, dir) );
	gridlines_->setLine( dim*2+1, osgGeo::Line3(lstart1, -dir) );

	Interval<float> range( p0[dim], p1[dim] );
	range.scale( currscalefact );

	int stopidx;
	const SamplingData<float> sd = getAxisSD( getScale(false),
						  dim, &stopidx );

	const int* psindexes = psindexarr[dim];
	const int* cornerarr = coordindexarr[dim];


	osg::Vec3f corners[] = { cornercoords[cornerarr[0]],
				 cornercoords[cornerarr[1]],
				 cornercoords[cornerarr[2]],
				 cornercoords[cornerarr[3]] };

	if ( displaytrans_ )
	{
	    for ( int cidx=0; cidx<4; cidx++ )
	    {
		Coord3 crd = Conv::to<Coord3>( corners[cidx] );
		displaytrans_->transformBack( crd );
		corners[cidx] = Conv::to<osg::Vec3f>( crd );
	    }
	}

	for ( int idx=0; idx<=stopidx; idx++ )
	{
	    const float val = sd.atIndex(idx);
	    if ( val <= range.start_ )		continue;
	    else if ( val > range.stop_ )	break;

	    const float unscaledval = val / currscalefact;
	    corners[0][dim] = corners[1][dim] = corners[2][dim] =
			      corners[3][dim] = unscaledval;

	    const unsigned short firstcoordindex = coords->size();
	    for ( int idy=0; idy<4; idy++ )
	    {
		Coord3 posc;
		mVisTrans::transform( displaytrans_.ptr(),
				      Conv::to<Coord3>(corners[idy]), posc );
		const osg::Vec3 pos = Conv::to<osg::Vec3>( posc );
		coords->push_back( pos );

		mGetDrawElements(psindexes[idy])->push_back(
			firstcoordindex+idy);
		mGetDrawElements(psindexes[idy])->push_back(
			idy!=3 ? firstcoordindex+idy+1 : firstcoordindex );
	    }
	}
    }

    for ( int idx=gridlines_->getNumDrawables()-1; idx>=0; idx-- )
    {
	auto* geom = (osg::Geometry*)gridlines_->getDrawable( idx );
	if ( mGetDrawElements(idx)->empty() )
	    geom->removePrimitiveSet( 0 );

	geom->dirtyDisplayList();
    }

    gridlines_->dirtyBound();
}


void Annotation::getAxisCoords( int dim, osg::Vec3& p0, osg::Vec3& p1 ) const
{
    int pidx0;
    int pidx1;

    if ( dim==0)
    {
	pidx0 = 0;
	pidx1 = 1;
    }
    else if ( dim==1 )
    {
	pidx0 = 0;
	pidx1 = 3;
    }
    else
    {
	pidx0 = 0;
	pidx1 = 4;
    }

    auto* cornercoords = sCast(const osg::Vec3f*,
			       box_->getVertexArray()->getDataPointer());
    Coord3 p0c, p1c;
    mVisTrans::transformBack( displaytrans_.ptr(),
			      Conv::to<Coord3>(cornercoords[pidx0]), p0c );
    mVisTrans::transformBack( displaytrans_.ptr(),
			      Conv::to<Coord3>(cornercoords[pidx1]), p1c );
    p0 = Conv::to<osg::Vec3>( p0c );
    p1 = Conv::to<osg::Vec3>( p1c );
}


void Annotation::updateTextPos()
{
    // Color and Font are not set to extra added text. Hence this hack.
    // Both are set again at the end of this function.
    const OD::Color col = getMaterial()->getColor();
    const FontData& fd = getFont();
    int curscale = 0;
    for ( int dim=0; dim<3; dim++ )
    {
	const double currscalefact = scalefactor_[dim];
	osg::Vec3 p0;
	osg::Vec3 p1;
	getAxisCoords( dim, p0, p1 );

	osg::Vec3 tp;
	tp[0] = (p0[0]+p1[0]) / 2;
	tp[1] = (p0[1]+p1[1]) / 2;
	tp[2] = (p0[2]+p1[2]) / 2;

	Coord3 tpcrd = Conv::to<Coord3>( tp );
	mVisTrans::transform( displaytrans_.ptr(), tpcrd );
	tp = Conv::to<osg::Vec3>( tpcrd );
	axisnames_->text(dim)->setPosition( tp );

	Interval<float> range( p0[dim], p1[dim] );
	range.scale( currscalefact );

	int stopidx;
	const SamplingData<float> sd = getAxisSD( getScale(false),
						  dim, &stopidx );

	for ( int idx=0; idx<=stopidx; idx++ )
	{
	    float val = sd.atIndex(idx);
	    if ( val <= range.start_ )		continue;
	    else if ( val > range.stop_ )	break;

	    if ( curscale>=axisannot_->nrTexts() )
	    {
		axisannot_->addText();
	    }

	    Text* text = axisannot_->text(curscale++);

	    osg::Vec3 pos( p0 );
	    const double unscaledval = val/currscalefact;
	    pos[dim] = unscaledval;

	    Coord3 poscrd = Conv::to<Coord3>( pos );
	    mVisTrans::transform( displaytrans_.ptr(), poscrd );
	    pos = Conv::to<osg::Vec3>( poscrd );
	    text->setPosition( pos );
	    text->setText( toUiString(val) );
	    text->setColor( col );
	}
    }

    for ( int idx=axisannot_->nrTexts()-1; idx>=curscale; idx-- )
    {
	axisannot_->removeText( axisannot_->text(idx) );
    }

    setFont( fd );
    getMaterial()->setColor( col );
}


void Annotation::fillPar( IOPar& par ) const
{
    BufferString key;

    auto* cornercoords = sCast(const osg::Vec3f*,
			       box_->getVertexArray()->getDataPointer());
    for ( int idx=0; idx<8; idx++ )
    {
	key = cornerprefixstr();
	key += idx;
	const osg::Vec3f& pos = cornercoords[idx];
	par.set( key, pos[0], pos[1], pos[2] );
    }

    par.setYN( showtextstr(), isTextShown() );
    par.setYN( showscalestr(), isScaleShown() );
}


} // namespace visBase
