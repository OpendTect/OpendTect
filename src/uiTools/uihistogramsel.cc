/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uihistogramsel.h"

#include "uiaxishandlerbase.h"
#include "uifunctiondisplayserver.h"
#include "uihistogramdisplay.h"
#include "uistrings.h"
#include "uitoolbutton.h"

#include "datapackbase.h"
#include "keystrs.h"
#include "timer.h"

static const int cRangeDelay = 100;


uiHistogramSel::uiHistogramSel( uiParent* p,
				const uiHistogramDisplay::Setup& su, int id )
    : uiGroup( p, "Histogram with slider" )
    , id_(id)
    , rangeChanged(this)
    , rangetimer_(*new Timer("Range changed"))
{
    histogramdisp_ =
	GetFunctionDisplayServer().createHistogramDisplay( this, su, true );
    mAttachCB( histogramdisp_->mousePressed, uiHistogramSel::mousePressed );
    mAttachCB( histogramdisp_->mouseReleased, uiHistogramSel::mouseReleased );
    mAttachCB( histogramdisp_->plot().mouseMoveNotifier(),
	       uiHistogramSel::mouseMoved );
    mAttachCB( histogramdisp_->drawRangeChanged, uiHistogramSel::histDRChanged);
    mAttachCB( rangetimer_.tick, uiHistogramSel::sendRangeCB );

    init();
    mAttachCB( postFinalize(), uiHistogramSel::finalizedCB );
}


uiHistogramSel::~uiHistogramSel()
{
    detachAllNotifiers();
    delete &rangetimer_;
}


void uiHistogramSel::setEmpty()
{
    histogramdisp_->setEmpty();
    histogramdisp_->setVerticalLine( minlineidx_, mUdf(float) );
    histogramdisp_->setVerticalLine( maxlineidx_, mUdf(float) );
}


bool uiHistogramSel::setDataPackID( const DataPackID& dpid,
				    const DataPackMgr::MgrID& dmid, int version)
{
    ConstRefMan<DataPack> dp = DPM(dmid).getDP( dpid );
    return dp ? setDataPack( *dp.ptr(), version ) : false;
}


bool uiHistogramSel::setDataPack( const DataPack& dp, int version )
{
    const bool retval = histogramdisp_->setDataPack( dp, version );
    const bool nodata = histogramdisp_->plot().xVals().isEmpty();
    datarg_ = nodata ? Interval<float>(0,1)
			       : histogramdisp_->plot().setup().xrg_;
    if ( nodata )
	cliprg_ = datarg_;

    if ( retval )
	drawAgain();

    return retval;
}


void uiHistogramSel::setData( const Array2D<float>* data )
{
    histogramdisp_->setData( data );
    const bool nodata = histogramdisp_->plot().xVals().isEmpty();
    cliprg_ = datarg_ = nodata ? Interval<float>(0,1)
			       : histogramdisp_->plot().setup().xrg_;
    drawAgain();
}


void uiHistogramSel::setData( const float* array, int sz )
{
    histogramdisp_->setData( array, sz );
    const bool nodata = histogramdisp_->plot().xVals().isEmpty();
    cliprg_ = datarg_ = nodata ? Interval<float>(0,1)
			       : histogramdisp_->plot().setup().xrg_;
    drawAgain();
}


void uiHistogramSel::setMarkValue( float val, bool forx )
{
    if ( histogramdisp_ )
	histogramdisp_->plot().setMarkValue( val, forx );
}


void uiHistogramSel::init()
{
    OD::LineStyle ls( OD::LineStyle::Solid, 2, OD::Color(0,255,0) );
    minlineidx_ = histogramdisp_->addVerticalLine( ls, true );
    maxlineidx_ = histogramdisp_->addVerticalLine( ls, true );

    auto* button = new uiToolButton( nullptr, "refresh", tr("Reset selection"),
				     mCB(this,uiHistogramSel,resetPressed) );
    histogramdisp_->addButton( button );
}


static int reqNrDec( float val )
{
    if ( mIsZero(val,mDefEps) )
	return 0;
    if ( val < 0 )
	val = -val;

    const int logval = (int) Math::Log( val );
    int ret = 2 - logval;
    return ret < 0 ? 0 : (ret > 8 ? 8 : ret);
}


void uiHistogramSel::drawText()
{
    const bool showtext = slidertextpol_ == Always ||
			( slidertextpol_ == OnMove && mousedown_ );
    uiString mintext, maxtext;
    if ( showtext )
    {
	mintext = toUiString( cliprg_.start_, reqNrDec(cliprg_.start_) );
	maxtext = toUiString( cliprg_.stop_, reqNrDec(cliprg_.stop_) );
    }

    histogramdisp_->setVerticalLineText( minlineidx_, mintext,
					 Alignment::Left );
    histogramdisp_->setVerticalLineText( maxlineidx_, maxtext,
					 Alignment::Right );
}


void uiHistogramSel::drawLines()
{
    histogramdisp_->setVerticalLine( minlineidx_, cliprg_.start_ );
    histogramdisp_->setVerticalLine( maxlineidx_, cliprg_.stop_ );
}


void uiHistogramSel::drawAgain()
{
    drawText();
    drawLines();
    drawColorBar();
}


void uiHistogramSel::finalizedCB( CallBacker* cb )
{
    setDefaultSelRange( cliprg_ );
}


void uiHistogramSel::setDataRange( const Interval<float>& rg )
{
    datarg_ = rg;
    cliprg_ = datarg_;
    drawAgain();
}


void uiHistogramSel::setSelRange( const Interval<float>& rg )
{
    cliprg_ = rg;
    drawAgain();
}


void uiHistogramSel::setDefaultSelRange( const Interval<float>& rg )
{
    initialcliprg_ = rg;
}


void uiHistogramSel::setSliderTextPolicy( uiHistogramSel::SliderTextPolicy pol )
{
    slidertextpol_ = pol;
}


uiHistogramSel::SliderTextPolicy uiHistogramSel::sliderTextPolicy() const
{
    return slidertextpol_;
}


bool uiHistogramSel::changeLinePos( const Geom::PointF& mousepos,
				    bool firstclick )
{
    uiFuncDispBase& plot = histogramdisp_->plot();
    const float startpix =
		plot.mapToPosition( Geom::PointF(cliprg_.start_,0.f) ).x_;
    const float stoppix =
		plot.mapToPosition( Geom::PointF(cliprg_.stop_,0.f) ).x_;
    if ( !firstclick && Math::Abs(stoppix-startpix) <= 1.f )
	return false;

    const float mouseposval = plot.mapToValue( mousepos ).x_;
    const Interval<float> histxrg = plot.xAxis()->range();
    const bool insiderg = histxrg.includes(mouseposval,true);
    if ( mouseposval < (cliprg_.start_+cliprg_.stop_)/2 )
    {
	if ( firstclick && !histogramdisp_->isNearLine(mousepos,cliprg_.start_))
	    return false;

	cliprg_.start_ = insiderg ? mouseposval : histxrg.start_;
	makeSymmetricalIfNeeded( true );
    }
    else
    {
	if ( firstclick && !histogramdisp_->isNearLine(mousepos,cliprg_.stop_) )
	    return false;

	cliprg_.stop_ = insiderg ? mouseposval : histxrg.stop_;
	makeSymmetricalIfNeeded( false );
    }

    rangetimer_.start( cRangeDelay, true );
    return true;
}


void uiHistogramSel::mousePressed( CallBacker* cb )
{
    if ( mousedown_ )
	return;

    mCBCapsuleUnpack(const Geom::PointF&,mousepos,cb);
    mousedown_ = true;
    if ( changeLinePos(mousepos,true) )
	drawAgain();
    else
	mousedown_ = false;
}


void uiHistogramSel::mouseMoved( CallBacker* cb )
{
    if ( !mousedown_ )
	return;

    mCBCapsuleUnpack(const Geom::PointF&,mousepos,cb);
    if ( changeLinePos(mousepos) )
	drawAgain();
}


void uiHistogramSel::mouseReleased( CallBacker* cb )
{
    if ( !mousedown_ )
	return;

    mCBCapsuleUnpack(const Geom::PointF&,mousepos,cb);
    changeLinePos( mousepos );
    mousedown_ = false;
    drawAgain();
    sendRangeCB( nullptr );
}


void uiHistogramSel::histDRChanged( CallBacker* cb )
{
    const Interval<float>& drg = histogramdisp_->getDrawRange();
    if ( cliprg_.start_<drg.start_ )
	cliprg_.start_ = drg.start_;
    if ( cliprg_.stop_>drg.stop_ )
	cliprg_.stop_ = drg.stop_;

    drawAgain();
    sendRangeCB( nullptr );
}


void uiHistogramSel::resetPressed( CallBacker* )
{
    setSelRange( initialcliprg_ );
    sendRangeCB( nullptr );
}


void uiHistogramSel::sendRangeCB( CallBacker* )
{
    rangetimer_.stop();
    useClipRange();
    rangeChanged.trigger();
}
