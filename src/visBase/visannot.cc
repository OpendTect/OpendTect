/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visannot.h"

#include "axislayout.h"
#include "iopar.h"
#include "ranges.h"
#include "samplingdata.h"
#include "stringview.h"
#include "uistring.h"
#include "visdata.h"
#include "visdataman.h"
#include "vismaterial.h"
#include "vistext.h"


mImplFactory( visBase::Annotation, visBase::Annotation::factory )


RefMan<visBase::Annotation> visBase::Annotation::create(
						const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<Annotation>( dCast(Annotation*,created) );
}


visBase::DataObject* visBase::Annotation::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Annotation> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Annotation::getStaticClassName()
{
    return "visBase::Annotation";
}


const char* visBase::Annotation::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Annotation::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Annotation::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


namespace visBase
{

const char* Annotation::textprefixstr()	    { return "Text "; }
const char* Annotation::cornerprefixstr()   { return "Corner "; }
const char* Annotation::showtextstr()	    { return "Show Text"; }
const char* Annotation::showscalestr()	    { return "Show Scale"; }

static const int dim0psindexes[] = { 2, 5, 3, 4 };
static const int dim0coordindexes[] = { 0, 4, 7, 3 };

static const int dim1psindexes[] = { 0, 5, 1, 4 };
static const int dim1coordindexes[] = { 0, 4, 5, 1 };

static const int dim2psindexes[] = { 0, 3, 1, 2 };
static const int dim2coordindexes[] = { 0, 3, 2, 1 };

static const int* psindexarr[] =
    { dim0psindexes, dim1psindexes, dim2psindexes };
static const int* coordindexarr[] =
    { dim0coordindexes, dim1coordindexes, dim2coordindexes };


static TrcKeyZSampling getNiceScale( const TrcKeyZSampling& tkzs )
{
    TrcKeyZSampling scale = tkzs;

    const AxisLayout<int> inlal( (Interval<int>)tkzs.hsamp_.inlRange() );
    scale.hsamp_.start_.inl() = inlal.sd_.start_;
    scale.hsamp_.step_.inl() = inlal.sd_.step_;

    const AxisLayout<int> crlal( (Interval<int>)tkzs.hsamp_.crlRange() );
    scale.hsamp_.start_.crl() = crlal.sd_.start_;
    scale.hsamp_.step_.crl() = crlal.sd_.step_;

    const AxisLayout<float> zal( (Interval<float>)tkzs.zsamp_ );
    scale.zsamp_.start_ = zal.sd_.start_;
    scale.zsamp_.step_ = zal.sd_.step_;

    return scale;
}


static SamplingData<float> getAxisSD( const TrcKeyZSampling& tkzs, int dim,
				      int* stopidx=nullptr )
{
    SamplingData<float> sd;
    float stop;

    if ( dim==0 )
    {
	sd.set( AxisLayout<int>(tkzs.hsamp_.inlRange()).sd_ );
	stop = sCast(float,tkzs.hsamp_.inlRange().stop_);
    }
    else if ( dim==1 )
    {
	sd.set( AxisLayout<int>(tkzs.hsamp_.crlRange()).sd_ );
	stop = sCast(float,tkzs.hsamp_.crlRange().stop_);
    }
    else
    {
	sd.set( AxisLayout<float>(tkzs.zsamp_).sd_ );
	stop = tkzs.zsamp_.stop_;
    }

    const float eps = 1e-6f;
    if ( stopidx )
	*stopidx = sCast(int,sd.getfIndex( stop + eps*sd.step_ ));

    return sd;
}


Annotation::Annotation( const char* backendkey )
    : VisualObjectImpl(backendkey,false)
    , tkzs_(true)
    , scale_(false)
{
    ref();
    axisnames_ = Text2::create( backendKey() );
    axisannot_ = Text2::create( backendKey() );
    tkzsdefaultscale_ = getNiceScale( tkzs_ );

    scalefactor_[0] = scalefactor_[1] = scalefactor_[2] = 1.;
    annotcolor_ = OD::Color::White();
    setPickable( false, false );

    corners_[0] = Coord3( 0., 0., 0. );
    corners_[1] = Coord3( 0., 0., 1. );
    corners_[2] = Coord3( 0., 1., 1. );
    corners_[3] = Coord3( 0., 1., 0. );
    corners_[4] = Coord3( 1., 0., 0. );
    corners_[5] = Coord3( 1., 0., 1. );
    corners_[6] = Coord3( 1., 1., 1. );
    corners_[7] = Coord3( 1., 1., 0. );

    addChild( axisannot_ );
    addChild( axisnames_ );

#define mAddText \
    { \
	const int txtidx = axisnames_->addText(); \
	text = axisnames_->text( txtidx ); \
	text->setJustification( Text::Right ); \
    }

    Text* text = nullptr;
    mAddText mAddText mAddText

    updateTextPos();

    mAttachCB( getMaterial()->change, Annotation::updateTextColor );
    getMaterial()->setColor( annotcolor_ );
    unRefNoDelete();
}


Annotation::~Annotation()
{
    detachAllNotifiers();
}


void Annotation::setScene( Scene* newscene )
{
    RefMan<DataObject> dataobj = scene_.get();
    RefMan<Scene> scene = dCast(Scene*,dataobj.ptr());
    if ( scene )
	mDetachCB( scene->contextIsUp, Annotation::firstTraversal );

    scene = newscene;
    scene_ = scene.ptr();
    if ( scene )
	mAttachCB( scene->contextIsUp, Annotation::firstTraversal );
}


void Annotation::firstTraversal( CallBacker* )
{
    RefMan<DataObject> dataobj = scene_.get();
    RefMan<Scene> scene = dCast(Scene*,dataobj.ptr());
    if ( !scene )
	return;

    mDetachCB( scene->contextIsUp, Annotation::firstTraversal );
    if ( allowshading_ )
	enableShading();
}


void Annotation::updateAutoScale()
{
    if ( !autoscale_ )
	return;

    TrcKeyZSampling scalecs = tkzs_;
    scalecs.zsamp_.scale( sCast(float,scalefactor_[2]) );
    scale_ = getNiceScale( scalecs );
}


void Annotation::setFont( const FontData& fd )
{
    axisnames_->setFontData( fd );
    axisannot_->setFontData( fd );
}


const FontData& Annotation::getFont() const
{
    return axisnames_->text()->getFontData();
}


void Annotation::setScale( const TrcKeyZSampling& tkzs,
			   const double* scalefacs, int nrvals,
			   bool makescalenice )
{
    scale_ = makescalenice ? getNiceScale(tkzs) : tkzs;
    autoscale_ = makescalenice;
    if ( scalefacs && *scalefacs && nrvals==3 )
	OD::memCopy( scalefactor_, scalefacs, sizeof(double)*nrvals );

    updateTextPos();
    updateGridLines();
}


const TrcKeyZSampling& Annotation::getScale( bool getdefault ) const
{
    return getdefault ? tkzsdefaultscale_
		      : scale_.isEmpty() ? tkzsdefaultscale_ : scale_;
}


void Annotation::setPixelDensity( float dpi )
{
    VisualObjectImpl::setPixelDensity( dpi );

    axisnames_->setPixelDensity( dpi );
    axisannot_->setPixelDensity( dpi );
}


void Annotation::setText( int dim, const uiString& string )
{
    axisnames_->text(dim)->setText( string );
}


void Annotation::showText( bool yn )
{
    if ( yn==isTextShown() )
	return;

    if ( yn )
	addChild( axisnames_ );
    else
	removeChild( axisnames_ );
}


bool Annotation::isTextShown() const
{
    return childIndex( axisnames_ )!=-1;
}


void Annotation::showScale( bool yn )
{
    if ( yn==isScaleShown() )
	return;

    if ( yn )
	addChild( axisannot_ );
    else
	removeChild( axisannot_ );
}


bool Annotation::isScaleShown() const
{
    return childIndex( axisannot_ )!=-1;
}


void Annotation::showGridLines( bool yn )
{
    if ( yn==isGridLinesShown() )
	return;

    showGridLinesImpl( yn );
}


bool Annotation::isGridLinesShown() const
{
    return gridLinesShown();
}


void Annotation::setDisplayTransformation( const Transformation* tr )
{
    displaytrans_ = tr;
    setTrcKeyZSampling( tkzs_ );
}


void Annotation::setTrcKeyZSampling( const TrcKeyZSampling& tkzs )
{
    tkzs_ = tkzs;
    tkzsdefaultscale_ = getNiceScale( tkzs_ );
    updateAutoScale();

    const Interval<int> inlrg = tkzs.hsamp_.inlRange();
    const Interval<int> crlrg = tkzs.hsamp_.crlRange();
    const Interval<float>& zrg = tkzs.zsamp_;

    setCorner( 0, sCast(float,inlrg.start_), sCast(float,crlrg.start_),
	       zrg.start_ );
    setCorner( 1, sCast(float,inlrg.stop_), sCast(float,crlrg.start_),
	       zrg.start_ );
    setCorner( 2, sCast(float,inlrg.stop_), sCast(float,crlrg.stop_),
	       zrg.start_ );
    setCorner( 3, sCast(float,inlrg.start_), sCast(float,crlrg.stop_),
	       zrg.start_ );
    setCorner( 4, sCast(float,inlrg.start_), sCast(float,crlrg.start_),
	       zrg.stop_ );
    setCorner( 5, sCast(float,inlrg.stop_), sCast(float,crlrg.start_),
	       zrg.stop_ );
    setCorner( 6, sCast(float,inlrg.stop_), sCast(float,crlrg.stop_),
	       zrg.stop_ );
    setCorner( 7, sCast(float,inlrg.start_), sCast(float,crlrg.stop_),
	       zrg.stop_ );
    applyBox( corners_ );

    updateTextPos();
    updateGridLines();
}


const TrcKeyZSampling& Annotation::getTrcKeyZSampling() const
{
    return tkzs_;
}


void Annotation::setCorner( int idx, float x, float y, float z )
{
    Coord3 crd;
    Transformation::transform( displaytrans_.ptr(), Coord3(x,y,z), crd );
    corners_[idx] = Coord3( sCast(float,crd.x_), sCast(float,crd.y_),
			    sCast(float,crd.z_) );
}


static void roundToFloat( Coord3& crd )
{
    // main kept these values in osg::Vec3 (float)
    crd.x_ = sCast(float,crd.x_);
    crd.y_ = sCast(float,crd.y_);
    crd.z_ = sCast(float,crd.z_);
}


void Annotation::getAxisCoords( int dim, Coord3& p0, Coord3& p1 ) const
{
    int pidx1;
    if ( dim==0 )
	pidx1 = 1;
    else if ( dim==1 )
	pidx1 = 3;
    else
	pidx1 = 4;

    Transformation::transformBack( displaytrans_.ptr(), corners_[0], p0 );
    Transformation::transformBack( displaytrans_.ptr(), corners_[pidx1], p1 );
    roundToFloat( p0 );
    roundToFloat( p1 );
}


void Annotation::updateGridLines()
{
    TypeSet<Coord3> coords;
    TypeSet<int> faceidxs[6];
    Coord3 lineorigins[6];
    Coord3 linedirs[6];

    for ( int dim=0; dim<3; dim++ )
    {
	const double currscalefact = scalefactor_[dim];
	Coord3 p0;
	Coord3 p1;
	getAxisCoords( dim, p0, p1 );

	Coord3 dir( 0., 0., 0. );
	dir[dim] = 1.;
	Transformation::transformDir( displaytrans_.ptr(), dir );
	dir = dir.normalize();

	Coord3 lstart0;
	Coord3 lstart1;
	Transformation::transform( displaytrans_.ptr(), p0, lstart0 );
	Transformation::transform( displaytrans_.ptr(), p1, lstart1 );
	lineorigins[dim*2] = lstart0;
	linedirs[dim*2] = dir;
	lineorigins[dim*2+1] = lstart1;
	linedirs[dim*2+1] = -dir;

	Interval<float> range( sCast(float,p0[dim]), sCast(float,p1[dim]) );
	range.scale( sCast(float,currscalefact) );

	int stopidx;
	const SamplingData<float> sd = getAxisSD( getScale(false),
						  dim, &stopidx );

	const int* psindexes = psindexarr[dim];
	const int* cornerarr = coordindexarr[dim];

	Coord3 corners[] = { corners_[cornerarr[0]],
			     corners_[cornerarr[1]],
			     corners_[cornerarr[2]],
			     corners_[cornerarr[3]] };

	if ( displaytrans_ )
	{
	    for ( int cidx=0; cidx<4; cidx++ )
	    {
		displaytrans_->transformBack( corners[cidx] );
		roundToFloat( corners[cidx] );
	    }
	}

	for ( int idx=0; idx<=stopidx; idx++ )
	{
	    const float val = sd.atIndex( idx );
	    if ( val <= range.start_ )		continue;
	    else if ( val > range.stop_ )	break;

	    const float unscaledval = sCast(float,val / currscalefact);
	    corners[0][dim] = corners[1][dim] = corners[2][dim] =
			      corners[3][dim] = unscaledval;

	    const int firstcoordindex = coords.size();
	    for ( int idy=0; idy<4; idy++ )
	    {
		Coord3 posc;
		Transformation::transform( displaytrans_.ptr(),
					   corners[idy], posc );
		coords += posc;

		faceidxs[psindexes[idy]] += firstcoordindex + idy;
		faceidxs[psindexes[idy]] +=
			idy!=3 ? firstcoordindex+idy+1 : firstcoordindex;
	    }
	}
    }

    applyGridLines( coords, faceidxs );
    for ( int idx=0; idx<6; idx++ )
	applyGridLinePlane( idx, lineorigins[idx], linedirs[idx] );
}


void Annotation::updateTextPos()
{
    const OD::Color col = getMaterial()->getColor();
    const FontData& fd = getFont();
    int curscale = 0;
    for ( int dim=0; dim<3; dim++ )
    {
	const double currscalefact = scalefactor_[dim];
	Coord3 p0;
	Coord3 p1;
	getAxisCoords( dim, p0, p1 );

	const float tpx = (sCast(float,p0.x_)+sCast(float,p1.x_)) / 2;
	const float tpy = (sCast(float,p0.y_)+sCast(float,p1.y_)) / 2;
	const float tpz = (sCast(float,p0.z_)+sCast(float,p1.z_)) / 2;
	Coord3 tpcrd( tpx, tpy, tpz );
	Transformation::transform( displaytrans_.ptr(), tpcrd );
	axisnames_->text(dim)->setPosition( tpcrd, true );

	Interval<float> range( sCast(float,p0[dim]), sCast(float,p1[dim]) );
	range.scale( sCast(float,currscalefact) );

	int stopidx;
	const SamplingData<float> sd = getAxisSD( getScale(false),
						  dim, &stopidx );

	for ( int idx=0; idx<=stopidx; idx++ )
	{
	    const float val = sd.atIndex( idx );
	    if ( val <= range.start_ )		continue;
	    else if ( val > range.stop_ )	break;

	    if ( curscale>=axisannot_->nrTexts() )
		axisannot_->addText();

	    Text* text = axisannot_->text( curscale++ );

	    Coord3 pos( p0 );
	    const double unscaledval = val / currscalefact;
	    pos[dim] = sCast(float,unscaledval);
	    Transformation::transform( displaytrans_.ptr(), pos );
	    text->setPosition( pos, true );
	    text->setText( toUiString(val) );
	    text->setColor( col );
	}
    }

    for ( int idx=axisannot_->nrTexts()-1; idx>=curscale; idx-- )
	axisannot_->removeText( axisannot_->text(idx) );

    setFont( fd );
    getMaterial()->setColor( col );
}


void Annotation::updateTextColor( CallBacker* )
{
    for ( int idx=0; idx<axisannot_->nrTexts(); idx++ )
	axisannot_->text(idx)->setColor( getMaterial()->getColor() );

    for ( int idx=0; idx<axisnames_->nrTexts(); idx++ )
	axisnames_->text(idx)->setColor( getMaterial()->getColor() );
}


void Annotation::fillPar( IOPar& par ) const
{
    BufferString key;
    for ( int idx=0; idx<8; idx++ )
    {
	key = cornerprefixstr();
	key += idx;
	const Coord3& pos = corners_[idx];
	par.set( key, sCast(float,pos.x_), sCast(float,pos.y_),
		 sCast(float,pos.z_) );
    }

    par.setYN( showtextstr(), isTextShown() );
    par.setYN( showscalestr(), isScaleShown() );
}


bool Annotation::usePar( const IOPar& par )
{
    BufferString key;
    for ( int idx=0; idx<8; idx++ )
    {
	key = cornerprefixstr();
	key += idx;

	double x, y, z;
	if ( !par.get( key, x, y, z ) )
	{
	    applyBox( corners_ );
	    return false;
	}

	setCorner( idx, sCast(float,x), sCast(float,y), sCast(float,z) );
    }

    applyBox( corners_ );

    for ( int idx=0; idx<3; idx++ )
    {
	key = textprefixstr();
	key += idx;

	if ( par.hasKey(key) )
	    return -1;

	const BufferString text = par.find( key );
	setText( idx, toUiString(text) );
    }

    bool yn = true;
    par.getYN( showtextstr(), yn );
    showText( yn );

    yn = true;
    par.getYN( showscalestr(), yn );
    showScale( yn );

    return true;
}

} // namespace visBase
