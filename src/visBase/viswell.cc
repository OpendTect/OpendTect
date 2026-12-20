/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "viswell.h"

#include "viscoord.h"
#include "vismarkerset.h"
#include "vismaterial.h"
#include "vispolyline.h"
#include "vistext.h"
#include "vistransform.h"

#include "coltabsequence.h"
#include "indexedshape.h"
#include "iopar.h"
#include "scaler.h"
#include "survinfo.h"
#include "ranges.h"
#include "trckeyzsampling.h"
#include "zaxistransform.h"

#include <osg/Switch>
#include <osg/Node>
#include <osgGeo/WellLog>
#include <osgGeo/PlaneWellLog>
#include <osgGeo/TubeWellLog>
#include <osgText/Text>


mCreateFactoryEntry( visBase::Well );

namespace visBase
{

const char* Well::linestylestr()	{ return "Line style"; }
const char* Well::showwelltopnmstr()	{ return "Show top name"; }
const char* Well::showwellbotnmstr()	{ return "Show bottom name"; }
const char* Well::showmarkerstr()	{ return "Show markers"; }
const char* Well::showmarknmstr()	{ return "Show markername"; }
const char* Well::markerszstr()		{ return "Marker size"; }
const char* Well::showlogsstr()		{ return "Show logs"; }
const char* Well::showlognmstr()	{ return "Show logname"; }
const char* Well::logwidthstr()		{ return "Screen width"; }

Well::Well()
    : VisualObjectImpl(false)
    , leftlogdisplay_(new osgGeo::PlaneWellLog)
    , rightlogdisplay_(new osgGeo::PlaneWellLog)
    , centerlogdisplay_(new osgGeo::PlaneWellLog)
    , pixeldensity_(getDefaultPixelDensity())
{
    ref();
    markerset_ = MarkerSet::create();
    addChild( markerset_->osgNode() );
    RefMan<Material> newmat1 = Material::create();
    markerset_->setMaterial( newmat1.ptr() );

    track_ = PolyLine::create();
    track_->setColorBindType( VertexShape::BIND_OVERALL );

    track_->addPrimitiveSet( Geometry::RangePrimitiveSet::create() );
    addChild( track_->osgNode() );

    RefMan<Material> newmat2 = Material::create();
    track_->setMaterial( newmat2.ptr() );

    welltoptxt_ =  Text2::create();
    wellbottxt_ =  Text2::create();
    welltoptxt_->setMaterial( track_->getMaterial() );
    wellbottxt_->setMaterial( track_->getMaterial() );

    addChild( welltoptxt_->osgNode() );
    addChild( wellbottxt_->osgNode() );

    markernames_ = Text2::create();
    addChild( markernames_->osgNode() );

    refOsgPtr( leftlogdisplay_ );
    addChild( leftlogdisplay_ );

    refOsgPtr( centerlogdisplay_ );
    addChild( centerlogdisplay_ );

    refOsgPtr( rightlogdisplay_ );
    addChild( rightlogdisplay_ );

    for ( int idx=0; idx<3; idx++ )
    {
	displaytube_[idx] = false;
	displaylog_[idx] = false;
	lognames_.add( "" );
    }

    markerset_->addPolygonOffsetNodeState();
    unRefNoDelete();
}


Well::~Well()
{
    if ( track_ && track_->osgNode() &&track_->osgNode()->getNumParents() > 0 )
	removeChild( track_->osgNode() );

    removeLogs();
    if ( leftlogdisplay_ && leftlogdisplay_->getNumParents() > 0 )
	removeChild( leftlogdisplay_ );

    if ( rightlogdisplay_ && rightlogdisplay_->getNumParents() > 0 )
	removeChild( rightlogdisplay_ );

    if ( centerlogdisplay_ && centerlogdisplay_->getNumParents() > 0 )
	removeChild( centerlogdisplay_ );

    unRefOsgPtr( leftlogdisplay_ );
    unRefOsgPtr( rightlogdisplay_ );
    unRefOsgPtr( centerlogdisplay_ );
}


osgGeo::WellLog*& Well::getLogDisplay( Side side )
{
    switch ( side )
    {
	case Left:
	    return leftlogdisplay_;
	case Right:
	    return rightlogdisplay_;
	case Center:
	    return centerlogdisplay_;
    }

    return centerlogdisplay_;
}


const osgGeo::WellLog* Well::getLogDisplay( Side side ) const
{
    return const_cast<Well*>( this )->getLogDisplay( side );
}


void Well::setLogTubeDisplay( Side side, bool yn )
{
    const int sideidx = (int)side;
    if ( sideidx < 0 || sideidx >= 3 )
	return;

    if ( displaytube_[sideidx] == yn )
	return;

    displaytube_[sideidx] = yn;

    osgGeo::WellLog*& log = getLogDisplay( side );

    if ( log )
    {
	removeChild( log );
	unRefAndNullOsgPtr( log );
    }

    if ( yn )
	log = new osgGeo::TubeWellLog;
    else
	log = new osgGeo::PlaneWellLog;

    refOsgPtr( log );
    addChild( log );
}


void Well::setZAxisTransform( ZAxisTransform* zat, TaskRunner* )
{
    if ( zaxistransform_.ptr() == zat )
	return;

    zaxistransform_ = zat;
}


void Well::transformZIfNeeded( Coord3& crd ) const
{
    if ( !zaxistransform_ )
	return;

    if (  zaxistransform_->toZDomainInfo().isDepth() )
	return;

    crd.z_ = zaxistransform_->transform( crd );
}


void Well::setPixelDensity(float dpi)
{
    DataObject::setPixelDensity( dpi );
    pixeldensity_ = dpi;

    track_->setPixelDensity( dpi );
    markerset_->setPixelDensity( dpi );
}


void Well::setTrack( const TypeSet<Coord3>& pts )
{
    TrcKeyZSampling cs( false );
    for ( int idx=0; idx<pts.size(); idx++ )
	cs.include( SI().transform(pts[idx]), (float)pts[idx].z_ );

    if ( zaxistransform_ && zaxistransform_->needsVolumeOfInterest() )
    {
	if ( voiidx_ < 0 )
	    voiidx_ = zaxistransform_->addVolumeOfInterest( cs, true );
	else
	    zaxistransform_->setVolumeOfInterest( voiidx_, cs, true );

	zaxistransform_->loadDataIfMissing( voiidx_ );
    }

    track_->getCoordinates()->setEmpty();
    int ptidx = 0;
    for ( int idx=0; idx<pts.size(); idx++ )
    {
	if ( !pts[idx].isDefined() )
	    continue;

	Coord3 crd = pts[idx];
	transformZIfNeeded( crd );

	if ( !crd.isDefined() )
	    continue;

	track_->getCoordinates()->setPos( ptidx, crd );
	ptidx++;
    }

    RefMan<Geometry::RangePrimitiveSet> rps = 0;
    if ( !track_->nrPrimitiveSets() )
    {
	rps = Geometry::RangePrimitiveSet::create();
	track_->addPrimitiveSet( rps.ptr() );

    }
    else
    {
	rps = (Geometry::RangePrimitiveSet*) track_->getPrimitiveSet( 0 );
    }

    rps->setRange( Interval<int>( 0, ptidx-1 ) );
}


void Well::setTrackProperties( OD::Color& col, int width)
{
    OD::LineStyle lst;
    lst.color_ = col;
    lst.width_ = width;
    setLineStyle( lst );
}


void Well::setLineStyle( const OD::LineStyle& lst )
{
    track_->setLineStyle( lst );
}


const OD::LineStyle& Well::lineStyle() const
{
    return track_->lineStyle();
}


void Well::updateText( Text* vistxt, const char* txt, const Coord3* pos,
		       const FontData& fnt, bool sizedynamic )
{
    vistxt->setText( toUiString(txt) );
    vistxt->setFontData( fnt, getPixelDensity() );
    vistxt->setPosition( *pos );
    vistxt->setCharacterSizeMode( sizedynamic ? Text::Object : Text::Screen );
    vistxt->setAxisAlignment( Text::OnScreen );
}


void Well::setWellName( const TrackParams& tp )
{
    track_->setName( tp.name_ );

    if ( welltoptxt_->nrTexts()<1 )
	 welltoptxt_->addText();

    if ( wellbottxt_->nrTexts()<1 )
	 wellbottxt_->addText();

    Coord3 crdtop = *tp.toppos_;
    Coord3 crdbot = *tp.botpos_;

    transformZIfNeeded( crdtop );
    transformZIfNeeded( crdbot );

    const int nrpos = track_->getCoordinates()->size();
    if ( nrpos>1 && mIsUdf(crdtop.z_) )
	crdtop.z_ = track_->getCoordinates()->getPos( 0 ).z_;

    if ( nrpos>1 && mIsUdf(crdbot.z_) )
	crdbot.z_ = track_->getCoordinates()->getPos( nrpos-1 ).z_;

    welltoptxt_->text(0)->setJustification( Text::Bottom );
    updateText( welltoptxt_->text(0), tp.isdispabove_ ? tp.name_.str() : 0,
		&crdtop, tp.font_, tp.nmsizedynamic_ );
    OD::Color textcol = tp.col_;
    if ( textcol == OD::Color::NoColor() )
	textcol.setTransparency( 0 );

    welltoptxt_->text(0)->setColor( textcol );

    wellbottxt_->text(0)->setJustification( Text::Top );
    updateText( wellbottxt_->text(0), tp.isdispbelow_ ? tp.name_.str() : 0,
		&crdbot, tp.font_, tp.nmsizedynamic_ );
    wellbottxt_->text(0)->setColor( textcol );
}


void Well::showWellTopName( bool yn )
{
    welltoptxt_->turnOn( yn );
}


void Well::showWellBotName( bool yn )
{
    wellbottxt_->turnOn( yn );
}


bool Well::wellTopNameShown() const
{
    return welltoptxt_->isOn();
}


bool Well::wellBotNameShown() const
{
   return wellbottxt_->isOn();
}


void Well::setMarkerSetParams( const MarkerParams& mp )
{
   MarkerStyle3D markerstyle;
   markerset_->setMarkerHeightRatio( 1.0f );

    switch ( mp.shapeint_ )
    {
    case 0:
	markerstyle = MarkerStyle3D::Cylinder;
	markerset_->setMarkerHeightRatio( (float)mp.cylinderheight_/mp.size_ );
	break;
    case 1:
	markerstyle = MarkerStyle3D::Cube;
	break;
    case 2:
	markerstyle = MarkerStyle3D::Sphere;
	break;
    case 3:
	markerstyle = MarkerStyle3D::Cone;
	break;
    default:
	pErrMsg( "Shape not implemented" );
	return;
    }

    markerstyle.size_ = mp.size_;
    markersize_ = mp.size_;
    markerset_->setMarkerStyle( markerstyle );
    markerset_->setMinimumScale( 1.0f );
    markerset_->setMaximumScale( 25.5f );

    markerset_->setAutoRotateMode( MarkerSet::NO_ROTATION );
}


void Well::addMarker( const MarkerParams& mp )
{
    Coord3 markerpos = *mp.pos_;
    transformZIfNeeded( markerpos );
    if ( mIsUdf(markerpos.z_) )
	  return;

    const int markerid = markerset_->addPos( markerpos );
    markerset_->getMaterial()->setColor( mp.col_, markerid ) ;

    const int textidx = markernames_->addText();
    Text* txt = markernames_->text( textidx );
    txt->setColor( mp.namecol_ );
    txt->setJustification( Text::BottomLeft );

    updateText( txt, mp.name_, &markerpos, mp.font_, mp.nmsizedynamic_ );

    return;
}


void Well::updateMakerSize(float sizefactor)
{
    markerset_->setScreenSize( markersize_ +
			       (markersize_/sizefactor)*markersize_ );
}


void Well::updateMakerNamePosition(Side side,float sizefactor)
{
    const int sideidx = (int)side;
    if ( sideidx < 0 || sideidx >= 3 )
	return;

    const float ratio = displaytube_[sideidx] ? 2 : 1;
    for ( int idx=0; idx<markernames_->nrTexts(); idx++ )
    {
	const Coord3 pos = markernames_->text(idx)->getPosition();
	const osg::Vec3 delta(0.0f,-sizefactor*ratio,0.0f);
	const osg::Vec3 osgpos = Conv::to<osg::Vec3>(pos);
	const osg::Vec3 newpos = osgpos + delta;
	const Coord3 txtpos = Conv::to<Coord3>( newpos );
	markernames_->text(idx)->setPosition( txtpos );
    }
}


void Well::removeAllMarkers()
{
    markerset_->clearMarkers();
    markernames_->removeAll();
}


void Well::setMarkerScreenSize( int size )
{
    markersize_ = size;
    markerset_->setScreenSize( size );
}


int Well::markerScreenSize() const
{
    //TODO: Should we simply cast to int?
    return mNINT32(markerset_->getScreenSize());
}


bool Well::canShowMarkers() const
{
    return markerset_->getCoordinates()->size();
}


void Well::showMarkers( bool yn )
{
   markerset_->turnOn( yn );
}


bool Well::markersShown() const
{
    return markerset_->isOn();
}

void Well::showMarkerName( bool yn )
{
    markernames_->turnOn(yn);
}


bool Well::markerNameShown() const
{
    return markernames_->isOn();
}


#define mSclogval(val)\
{\
    val += 1;\
    val = ::log( val );\
}


#define FULLFILLVALUE 100

void Well::setLogData( const TypeSet<Coord3Value>& crdvals,
		       const TypeSet<Coord3Value>& crdvalsF,
		       const LogParams& lp, bool isfilled )
{
    float rgStartF(.0);
    float rgStopF(.0);
    LinScaler scalerF;
    LinScaler scaler;

    float rgStart(.0);
    float rgStop(.0);

    getLinScale(lp,scaler,false);
    Interval<float> selrg = lp.range_;
    getLinScaleRange( scaler,selrg,rgStart,rgStop,lp.islogarithmic_ );

    if ( isfilled )
    {
	getLinScale(lp,scalerF);
	Interval<float> selrgF = lp.fillrange_;
	getLinScaleRange( scalerF,selrgF,rgStartF,rgStopF,lp.islogarithmic_ );
    }

    const bool rev = lp.range_.start_ > lp.range_.stop_;
    const bool isfullfilled = lp.isleftfilled_ && lp.isrightfilled_ &&
			      lp.style_ != Seismic;
    bool sidefilled = false;
    switch ( lp.side_ )
    {
	case Left:
	    sidefilled = rev ? lp.isrightfilled_ : lp.isleftfilled_;
	    break;
	case Right:
	case Center:
	    sidefilled = rev ? lp.isleftfilled_ : lp.isrightfilled_;
	    break;
    }

    const bool fillrev = !isfullfilled && sidefilled;

    auto logdisplay = getLogDisplay( lp.side_ );
    if ( !logdisplay )
	return;

    logdisplay->setRevScale( rev );
    logdisplay->setFillRevScale( fillrev );
    logdisplay->setFullFilled( isfullfilled );

    float maxval( 0 );
    for ( int idx=0; idx<crdvals.size(); idx++ )
    {
	float val = isfullfilled ? FULLFILLVALUE :
		    getValue( crdvals, idx, lp.islogarithmic_, scaler );

	const Coord3& pos = getPos( crdvals, idx );
	if ( mIsUdf(pos.z_) || mIsUdf(val) )
	    continue;

	osg::Vec3Array* logPath = logdisplay->getPath();
	osg::FloatArray* shapeLog = logdisplay->getShapeLog();

	if ( !logPath || !shapeLog )
	    continue;

	logPath->push_back(
		    osg::Vec3d((float) pos.x_,(float) pos.y_,(float) pos.z_) );
	shapeLog->push_back(val);
	if ( val > maxval )
	    maxval = val;

	if ( isfilled )
	{
	    osg::FloatArray* fillLog = logdisplay->getFillLogValues();
	    osg::FloatArray* fillLogDepths = logdisplay->getFillLogDepths();
	    if ( !fillLog || !fillLogDepths )
		continue;

	    if ( idx < crdvalsF.size() )
		val = getValue( crdvalsF, idx, lp.islogarithmic_, scalerF );
	    else
		val = mUdf(float);
// ToDo: check if we need to support an udfval
// At the moment 1e30 is capped to the maxval in osgGeo/PlaneWellLog.cpp

	    fillLog->push_back( val );
	    fillLogDepths->push_back(pos.z_);
	}
    }

    if ( maxval )
    {
	updateMakerSize( maxval );
	updateMakerNamePosition( lp.side_, maxval );
    }

    logdisplay->setMaxFillValue( rgStopF );
    logdisplay->setMinFillValue( rgStartF );
    logdisplay->setMaxShapeValue( rgStop );
    logdisplay->setMinShapeValue( rgStart );

    showLog( showlogs_, lp.side_ );

    const int sideidx = (int)lp.side_;
    if ( sideidx < 0 || sideidx >= 3 )
	return;

    displaylog_[sideidx] = true;
    lognames_.get( sideidx ) = lp.name_;
}


void Well::getLinScaleRange( const LinScaler& scaler,Interval<float>& selrg,
			     float& rgstart, float& rgstop, bool islogarithmic )
{
    selrg.sort();
    rgstop = scaler.scale( selrg.stop_ );
    rgstart = scaler.scale( selrg.start_ );
    if ( islogarithmic )
    {
	mSclogval( rgstop );
	mSclogval( rgstart );
    }
}


void Well::getLinScale( const LogParams& lp,LinScaler& scaler, bool isfill )
{
    Interval<float> rg;
    if ( isfill )
	rg = lp.valfillrange_;
    else
	rg = lp.valrange_;

    rg.sort();
    float minval = rg.start_;
    float maxval = rg.stop_;
    scaler.set( minval, 0, maxval, 100 );
}


#define mGetCoordVal(varnm,crdvals,idx) \
    if ( idx >= crdvals.size() ) \
	{ pErrMsg("Req idx out of range"); idx = crdvals.size() - 1; } \
    const Coord3Value& varnm = crdvals[idx]


Coord3 Well::getPos( const TypeSet<Coord3Value>& crdvals, int idx ) const
{
    mGetCoordVal(cv,crdvals,idx);

    Coord3 crd = cv.first;
    transformZIfNeeded( crd );
    if ( mIsUdf(crd.z_) )
	return crd;

    Coord3 pos( crd );
    if ( transformation_ )
	transformation_->transform( crd, pos );

    return pos;
}


float Well::getValue( const TypeSet<Coord3Value>& crdvals, int idx,
		      bool sclog, const LinScaler& scaler ) const
{
    mGetCoordVal(cv,crdvals,idx);

    float val = (float) scaler.scale( cv.second );
    if ( mIsUdf(val) )
	return mUdf(float);

    val = getLimited( val, 0.f, 100.f );

    if ( sclog )
	mSclogval(val);

    return val;
}


void Well::clearLog( Side side )
{
    const int sideidx = (int)side;
    if ( sideidx < 0 || sideidx >= 3 )
	return;

    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->clearLog();
    displaylog_[sideidx] = false;
}


void Well::removeLogs()
{
    leftlogdisplay_->clearLog();
    rightlogdisplay_->clearLog();
    centerlogdisplay_->clearLog();
    for ( int idx=0; idx<3; idx++ )
	displaylog_[idx] = false;
}


void Well::setRepeat( int rpt, Side side )
{
    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setRepeatNumber( rpt );
}


unsigned int Well::getRepeat( Side side ) const
{
    const osgGeo::WellLog* logdisplay = getLogDisplay( side );
    return logdisplay->getRepeatNumber();
}


float Well::getRepeatStep( Side side ) const
{
    const osgGeo::WellLog* logdisplay = getLogDisplay( side );
    return logdisplay->getRepeatStep();
}


void Well::setOverlapp( float ovlap, Side side )
{
    ovlap = 100 - ovlap;
    ovlap = mIsUdf(ovlap) ? 0.f : getLimited( ovlap, 0.f, 100.f );

    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setRepeatGap( ovlap );
}


void Well::setLogFill( bool fill, Side side )
{
    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setLogFill( fill );
}


void Well::setLogStyle( int style, Side side )
{
    setLogTubeDisplay( side, style == Logtube );
    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setSeisLogStyle( style == Seismic );
}


void Well::getLogStyle( Side side, int& style ) const
{
    const osgGeo::WellLog* logdisplay = getLogDisplay( side );

    if ( logdisplay->getSeisLogStyle() )
    {
	style = (int)Seismic;
	return;
    }

    const int sideidx = (int)side;
    if ( sideidx < 0 || sideidx >= 3 )
    {
	style = (int)Welllog;
	return;
    }

    if ( displaytube_[sideidx] )
	style = (int)Logtube;
    else
	style = (int)Welllog;
}


void Well::setLogColor( const OD::Color& col, Side side )
{
    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    const osg::Vec4 osgCol = Conv::to<osg::Vec4>(col);
    logdisplay->setLineColor( osgCol );
}


const OD::Color& Well::logColor( Side side ) const
{
    const osgGeo::WellLog* logdisplay = getLogDisplay( side );
    static OD::Color color;
    const osg::Vec4d& col = logdisplay->getLineColor();
    const int r = mNINT32(col[0]*255);
    const int g = mNINT32(col[1]*255);
    const int b = mNINT32(col[2]*255);
    color.set( (unsigned char)r, (unsigned char)g, (unsigned char)b );
    return color;
}


void Well::setLogFillColorTab( const LogParams& lp, Side side )
{
    int seqidx = ColTab::SM().indexOf( lp.seqname_ );
    if ( seqidx<0 || mIsUdf(seqidx) )
	seqidx = 0;

    const ColTab::Sequence* seq = ColTab::SM().get( seqidx );
    const bool issinglecol = lp.style_==Seismic || lp.issinglcol_;

    osg::ref_ptr<osg::Vec4Array> clrTable = new osg::Vec4Array;
    for ( int idx=0; idx<256; idx++ )
    {
	const float colstep = lp.iscoltabflipped_ ? 1.f-(float)idx/255
						  : (float)idx/255;
	const OD::Color col = issinglecol ? lp.seiscolor_
					  : seq->color( colstep );
	clrTable->push_back( osg::Vec4(float(col.r())/255.f,
				       float(col.g())/255.f,
				       float(col.b())/255.f,1.f) );
    }

    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setFillLogColorTab( clrTable );
}


void Well::setLogLineDisplayed( bool isdisp, Side side )
{
    osgGeo::PlaneWellLog::DisplaySide dispside;
    switch ( side )
    {
	case Left:
	    dispside = osgGeo::PlaneWellLog::Left;
	    break;
	case Right:
	    dispside = osgGeo::PlaneWellLog::Right;
	    break;
	case Center:
	default:
	    dispside = osgGeo::PlaneWellLog::Center;
	    break;
    }

    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setDisplaySide( dispside );
}


bool Well::logLineDisplayed( Side side ) const
{
    osgGeo::WellLog* logdisplay =
			    const_cast<osgGeo::WellLog*>(getLogDisplay( side ));
    return logdisplay->getDisplayStatus();
}


void Well::setLogWidth( float width, Side side )
{
    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay ->setLogWidth( width );
}


float Well::getLogWidth( Side side ) const
{
    const osgGeo::WellLog* logdisplay = getLogDisplay( side );
    return logdisplay->getLogWidth();
}


void Well::setLogLineWidth( int width, Side side )
{
    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setLineWidth( width );
}


int Well::getLogLineWidth() const
{
    return mNINT32( leftlogdisplay_->getLineWidth() );
}


void Well::showLogs( bool yn )
{
    if ( yn == logsShown() )
	return;

    if ( yn )
    {
	addChild( leftlogdisplay_ );
	addChild( rightlogdisplay_ );
	addChild( centerlogdisplay_ );
    }
    else
    {
	removeChild( leftlogdisplay_ );
	removeChild( rightlogdisplay_ );
	removeChild( centerlogdisplay_ );
    }
}


void Well::showLog( bool yn, Side side )
{
    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    logdisplay->setShowLog( yn );
}


bool Well::logsShown() const
{
    const bool logsshown = childIndex( leftlogdisplay_ ) != -1 ||
			   childIndex( rightlogdisplay_ ) != -1 ||
			   childIndex( centerlogdisplay_ ) != -1 ;
    return logsshown ;
}


bool Well::hasLog( Side side ) const
{
    const int sideidx = (int)side;
    if ( sideidx < 0 || sideidx >= 3 )
	return false;

    return displaylog_[sideidx];
}


BufferString Well::getLogName( Side side ) const
{
    const int sideidx = (int)side;
    if ( sideidx < 0 || sideidx >= 3 || !displaylog_[sideidx] )
	return BufferString::empty();

    return lognames_.get( sideidx );
}

void Well::showLogName( bool yn )
{}


bool Well::logNameShown() const
{
    return false;
}


void Well::setDisplayTransformation( const mVisTrans* nt )
{
    transformation_ = nt;
    track_->setDisplayTransformation( transformation_.ptr() );

    wellbottxt_->setDisplayTransformation( transformation_.ptr() );
    welltoptxt_->setDisplayTransformation( transformation_.ptr() );
    markernames_->setDisplayTransformation( transformation_.ptr() );
    markerset_->setDisplayTransformation( transformation_.ptr() );
}


const mVisTrans* Well::getDisplayTransformation() const
{
    return transformation_.ptr();
}


void Well::fillPar( IOPar& par ) const
{
    BufferString linestyle;
    lineStyle().toString( linestyle );
    par.set( linestylestr(), linestyle );

    par.setYN( showwelltopnmstr(), welltoptxt_->isOn() );
    par.setYN( showwellbotnmstr(), wellbottxt_->isOn() );
    par.setYN( showmarkerstr(), markersShown() );
    par.setYN( showmarknmstr(), markerNameShown() );
    par.setYN( showlogsstr(), logsShown() );
    par.setYN( showlognmstr(), logNameShown() );
    par.set( markerszstr(), markersize_ );
    par.set( logwidthstr(), getLogLineWidth() );
}


static bool readShowFlag( const IOPar& par, const char* key )
{
    bool doshow = true;
    par.getYN( key, doshow );
    return doshow;
}


bool Well::usePar( const IOPar& par )
{
    const int res = VisualObjectImpl::usePar( par );
    if ( res != 1 )
	return res;

    BufferString linestyle;
    if ( par.get(linestylestr(),linestyle) )
    {
	OD::LineStyle lst;
	lst.fromString( linestyle );
	setLineStyle( lst );
    }

    showWellTopName( readShowFlag(par,showwelltopnmstr()) );
    showWellBotName( readShowFlag(par,showwellbotnmstr()) );

    const bool showmarkers = readShowFlag( par, showmarkerstr() );
    showMarkers( showmarkers );
    showmarkers_ = showmarkers;

    const bool showmarkernames = readShowFlag( par, showmarknmstr() );
    showMarkerName( showmarkernames );
    showlogs_ = showmarkernames;

    showLogs( readShowFlag(par,showlogsstr()) );
    showLogName( readShowFlag(par,showlognmstr()) );

    par.get( markerszstr(), markersize_ );
    setMarkerScreenSize( markersize_ );

    return 1;
}


bool Well::getLogOsgData( LogStyle style, Side side, TypeSet<Coord3>& coords,
			TypeSet<OD::Color>& colors, TypeSet<TypeSet<int> >& pss,
			TypeSet<Coord3>& normals, bool path ) const
{
    const int sideidx = (int)side;
    if ( sideidx < 0 || sideidx >= 3 )
	return false;

    if ( style==Logtube && !displaytube_[sideidx] )
	return false;

    if ( style==Welllog && displaytube_[sideidx] )
	return false;

    const osgGeo::WellLog* logdisplay = getLogDisplay( side );

    if ( !logdisplay )
	return false;

    osg::ref_ptr<osg::Geometry> geom = nullptr;

    if ( style == Welllog || style== Seismic)
    {
	geom = path ? logdisplay->getLogPathGeometry()
		    : logdisplay->getLogGeometry();
    }
    else
    {
	geom = logdisplay->getTubeGeometry();
    }

    if ( !geom )
	return false;

    if ( geom->getNumPrimitiveSets()==0 ||
	 geom->getVertexArray()->getNumElements()==0 )
	return false;

    coords.erase();
    normals.erase();
    colors.erase();
    for ( int idx=0; idx<pss.size(); idx++ )
	pss[idx].erase();

    pss.erase();

    for ( int idx=0; idx<geom->getNumPrimitiveSets(); idx++ )
    {
	const osg::PrimitiveSet* osgps = geom->getPrimitiveSet( idx );
	if ( !osgps || osgps->getNumIndices()== 0 )
	    continue;

	TypeSet<int> ps;
	for ( int idy = 0; idy<osgps->getNumIndices(); idy++ )
	    ps += osgps->index( idy );

	pss += ps;
    }

    const osg::Vec3Array* vertices = mGetOsgVec3Arr( geom->getVertexArray() );
    const osg::Vec3Array* osgnormals = mGetOsgVec3Arr( geom->getNormalArray() );
    const osg::Vec4Array* clrarr = mGetOsgVec4Arr( geom->getColorArray() );

    for ( int idx=0; idx<vertices->size(); idx++ )
	coords += Conv::to<Coord3>( (*vertices)[idx] );

    for ( int idx=0; idx<osgnormals->size(); idx++ )
	normals += Conv::to<Coord3>( (*osgnormals)[idx] );

    for ( int idx=0; idx<clrarr->size(); idx++ )
	colors += Conv::to<::OD::Color>( (*clrarr)[idx] );

    return true;
}

} // namespace visBase
