/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "viswell.h"
#include "viscoord.h"
#include "visdrawstyle.h"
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
#include "uistrings.h"
#include "zaxistransform.h"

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


void Well::setTrack( const TypeSet<Coord3>& pts )
{
    TrcKeyZSampling cs( false );
    for ( int idx=0; idx<pts.size(); idx++ )
        cs.include( SI().transform(pts[idx]), (float) pts[idx].z_ );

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
    if ( mIsUdf(val) ) return mUdf(float);

    if ( val < 0 ) val = 0;
    if ( val > 100 ) val = 100;
    if ( sclog ) mSclogval(val);

    return val;
}


bool Well::hasLog( Side side ) const
{
    return displaylog_[(int)side];
}


BufferString Well::getLogName( Side side ) const
{
    if ( displaylog_[(int)side] )
	return lognames_.get( (int)side );

    return BufferString::empty();
}

void Well::showLogName( bool yn )
{
}


bool Well::logNameShown() const
{ return false; }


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


bool Well::usePar( const IOPar& par )
{
    int res = VisualObjectImpl::usePar( par );
    if ( res!=1 ) return res;

    BufferString linestyle;
    if ( par.get(linestylestr(),linestyle) )
    {
	OD::LineStyle lst;
	lst.fromString( linestyle );
	setLineStyle( lst );
    }

#define mParGetYN(str,func) \
    doshow = true; \
    par.getYN(str,doshow); \
    func( doshow );

    bool doshow;
    mParGetYN(showwelltopnmstr(),showWellTopName);
    mParGetYN(showwellbotnmstr(),showWellBotName);
    mParGetYN(showmarkerstr(),showMarkers);	showmarkers_ = doshow;
    mParGetYN(showmarknmstr(),showMarkerName);  showlogs_ = doshow;
    mParGetYN(showlogsstr(),showLogs);
    mParGetYN(showlognmstr(),showLogName);

    par.get( markerszstr(), markersize_ );
    setMarkerScreenSize( markersize_ );

    return 1;
}


} // namespace visBase
