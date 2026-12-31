/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uihistogramdisplay.h"

#include "uiaxishandler.h"
#include "uigraphicsitemimpl.h"
#include "uigraphicsscene.h"
#include "uimsg.h"
#include "uipixmap.h"
#include "uistrings.h"
#include "uitoolbutton.h"

#include "arrayndimpl.h"
#include "bufstring.h"
#include "coltabsequence.h"
#include "datapointset.h"
#include "mousecursor.h"
#include "statparallelcalc.h"

static const int cOverlayZValue = 40;
static const int cColorBarHeight = 20;
static const int cMaxLineDistance = 12;
static const int cButtonSize = 25;
static const int cButtonMargin = 2;


// uiHistogramDisplayBase
uiHistogramDisplayBase::uiHistogramDisplayBase( CallBacker* cb,
						uiFuncDispBase& plot,
						bool withheader )
    : drawRangeChanged(cb)
    , doubleClicked(cb)
    , mousePressed(cb)
    , mouseReleased(cb)
    , colorbarseq_(*new ColTab::Sequence)
    , plot_(plot)
    , rc_(*new Stats::ParallelCalc<float>(Stats::CalcSetup(false)
					    .require(Stats::Min)
					    .require(Stats::Max)
					    .require(Stats::Average)
					    .require(Stats::Median)
					    .require(Stats::StdDev)
					    .require(Stats::RMS)) )
    , withheader_(withheader)
    , mydrawrg_(mUdf(float),mUdf(float))
{
    plot_.xAxis()->setCaption( uiStrings::sValue() );
    plot_.yAxis(false)->setCaption( tr("Count") );
}


uiHistogramDisplayBase::~uiHistogramDisplayBase()
{
    deepErase( verticallines_ );
    delete &colorbarseq_;
    delete &rc_;
}


uiFuncDispBase::Setup uiHistogramDisplayBase::getHistogramSetup(
					const uiFuncDispBase::Setup& su )
{
    uiFuncDispBase::Setup histsu( su );
    histsu.fillbelow(true).yannotinint(true)
	  .noy2axis(true).noy2gridline(true)
	  .yrg(Interval<float>(0,mUdf(float)))
	  .fixdrawrg(true);
    return histsu;
}


void uiHistogramDisplayBase::setEmpty()
{
    plot_.setEmpty();
    rc_.setEmpty();
    updateAndDraw();
}


bool uiHistogramDisplayBase::setDataPackID( const DataPackID& dpid,
				const DataPackMgr::MgrID& dmid, int version )
{
    ConstRefMan<DataPack> dp = DPM(dmid).getDP( dpid );
    return dp ? setDataPack( *dp.ptr(), version ) : false;
}


bool uiHistogramDisplayBase::setDataPack( const DataPack& dp, int version )
{
    BufferString dpversionnm;
    rc_.setEmpty();

    mDynamicCastGet(const VolumeDataPack*,voldp,&dp)
    mDynamicCastGet(const FlatDataPack*,fdp,&dp)
    mDynamicCastGet(const DataPointSet*,dps,&dp)
    if ( voldp )
    {
	if ( voldp->isEmpty() )
	    return false;

	dpversionnm = voldp->getComponentName( version );
	setData( &voldp->data(version) );
    }
    else if ( fdp )
    {
	dpversionnm = fdp->name();
	mDynamicCastGet(const MapDataPack*,mdp,fdp)
	const Array2D<float>& data = mdp ? mdp->rawData() : fdp->data();
	setData( &data );
    }
    else if ( dps )
    {
	dpversionnm = dps->name();
	setDataDPS( *dps, dps->nrCols()-1 );
    }
    else
	return false;

    if ( withheader_ )
	plot_.setTitle( toUiString(dpversionnm) );

    return true;
}


void uiHistogramDisplayBase::setDataDPS( const DataPointSet& dpset, int dpsidx )
{
    TypeSet<float> vals;
    for ( int idx=0; idx<dpset.size(); idx++ )
    {
	const float val = dpset.value( dpsidx, idx );
	if ( !mIsUdf(val) )
	    vals += val;
    }

    setData( vals.arr(), vals.size() );
}


void uiHistogramDisplayBase::setData( const Array2D<float>* array )
{
    if ( !array )
    {
	rc_.setEmpty();
	return;
    }

    if ( array->getData() )
    {
	setData( array->getData(), array->info().getTotalSz() );
	return;
    }

    const int sz2d0 = array->info().getSize( 0 );
    const int sz2d1 = array->info().getSize( 1 );
    LargeValVec<float> vals;
    for ( int idx0=0; idx0<sz2d0; idx0++ )
    {
	for ( int idx1=0; idx1<sz2d1; idx1++ )
	{
	    const float val = array->get( idx0, idx1 );
	    if ( !mIsUdf(val) )
		vals += val;
	}
    }

    rc_.setValues( vals.arr(), vals.size() );
    updateAndDraw();
}


void uiHistogramDisplayBase::setData( const Array3D<float>* array )
{
    if ( !array )
    {
	rc_.setEmpty();
	return;
    }

    if ( array->getData() )
    {
	setData( array->getData(), array->info().getTotalSz() );
	return;
    }

    const int sz0 = array->info().getSize( 0 );
    const int sz1 = array->info().getSize( 1 );
    const int sz2 = array->info().getSize( 2 );
    LargeValVec<float> vals;
    for ( int idx0=0; idx0<sz0; idx0++ )
    {
	for ( int idx1=0; idx1<sz1; idx1++ )
	{
	    for ( int idx2=0; idx2<sz2; idx2++ )
	    {
		const float val = array->get( idx0, idx1, idx2 );
		if ( !mIsUdf(val) )
		    vals += val;
	    }
	}
    }

    rc_.setValues( vals.arr(), vals.size() );
    updateAndDraw();
}


void uiHistogramDisplayBase::setData( const LargeValVec<float>& vals )
{
    setData( vals.arr(), vals.size() );
}


void uiHistogramDisplayBase::setData( const float* array, od_int64 sz )
{
    if ( !array || sz < 1 )
    {
	rc_.setEmpty();
	return;
    }

    if ( array != originaldata_.arr() )
    {
	originaldata_.setSize( sz, mUdf(float) );
	if ( originaldata_.arr() )
	    OD::memCopy( originaldata_.arr(), array, sz*sizeof(float) );
	else
	{
	    for ( od_int64 idx=0; idx<sz; idx++ )
		originaldata_[idx] = array[idx];
	}
    }

    LargeValVec<float> mydisplaydata;
    const bool usedrawrg = usemydrawrg_ && !mIsUdf(mydrawrg_.start_) &&
			   !mIsUdf(mydrawrg_.stop_);
    if ( usedrawrg )
    {
	mydisplaydata.setSize( sz, mUdf(float) );
	od_int64 addedcount = 0;
	for ( od_int64 idx=0; idx<sz; idx++ )
	{
	    const float& arrval = array[idx];
	    if ( mIsUdf(arrval) )
		continue;

	    if ( mydrawrg_.includes(arrval,false) )
		mydisplaydata[addedcount++] = arrval;
	}

	rc_.setValues( mydisplaydata.arr(), addedcount );
    }
    else
	rc_.setValues( originaldata_.arr(), originaldata_.size() );

    updateAndDraw();
}


void uiHistogramDisplayBase::updateAndDraw()
{
    updateHistogram();
    plot_.draw();
}


void uiHistogramDisplayBase::updateHistogram()
{
    if ( !rc_.execute() )
    {
	uiMSG().error( rc_.errMsg() );
	return;
    }

    fillHistogram();
}


void uiHistogramDisplayBase::fillHistogram()
{
    const od_int64 nrpts = rc_.count();
    TypeSet<float> histdata( nrclasses_, 0 );
    const float min = rc_.min();
    const float max = rc_.max();
    const float step = (max - min) / nrclasses_;
    if ( mIsZero(step,1e-6) )
    {
	histdata[nrclasses_/2] = float(nrpts);
	setHistogram( histdata, Interval<float>(min-1,max+1), nrpts );
	return;
    }

    nrinpvals_ = 0;
    for ( od_int64 idx=0; idx<nrpts; idx++ )
    {
	int seg = sCast(int,(rc_.medvals_[idx] - min) / step);
	if ( seg<-1 || seg>nrclasses_ )
	{
	    pErrMsg("Huh");
	    continue;
	}

	if ( seg < 0 )
	    seg = 0;

	if ( seg == nrclasses_ )
	    seg = nrclasses_ - 1;

	histdata[seg] += 1; nrinpvals_++;
    }

    setHistogram( histdata, Interval<float>(min + 0.5f*step, max - 0.5f*step),
		  nrinpvals_ );
}


void uiHistogramDisplayBase::useDrawRange( bool yn )
{
   if ( usemydrawrg_==yn )
      return;

    usemydrawrg_ = yn;
    if ( usemydrawrg_ && !mIsUdf(mydrawrg_.start_) && !mIsUdf(mydrawrg_.stop_) )
    {
	setData( originaldata_ );
	drawRangeChanged.trigger();
    }
}


void uiHistogramDisplayBase::setDrawRange( const Interval<float>& ni )
{
    if ( mIsEqual(ni.start_,mydrawrg_.start_,1e-5) &&
	 mIsEqual(ni.stop_,mydrawrg_.stop_,1e-5) )
	return;

    mydrawrg_ = ni;
    if ( usemydrawrg_ )
    {
	setData( originaldata_ );
	drawRangeChanged.trigger();
    }
}


void uiHistogramDisplayBase::setHistogram( const TypeSet<float>& histdata,
					   Interval<float> xrg, int nrvals )
{
    nrinpvals_ = nrvals;
    const float xstep = xrg.width() / (histdata.size()-1);
    plot_.setup().xrg( Interval<float>(xrg.start_-xstep/2,
				       xrg.stop_+xstep/2) );
    plot_.setVals( xrg, histdata.arr(), histdata.size() );
}


void uiHistogramDisplayBase::setNrClasses( int nr )
{
    if ( nr < 2 || nr == nrclasses_ )
	return;

    nrclasses_ = nr;
    if ( rc_.count() < 1 )
	return;

    fillHistogram();
    plot_.draw();
}


Geom::PointF uiHistogramDisplayBase::getValueAndCount(
					const Geom::PointF& pos ) const
{
    const TypeSet<float>& xvals = plot_.xVals();
    if ( xvals.isEmpty() )
	return Geom::PointF::udf();

    const float value = plot_.mapToValue( pos ).x_;
    int nearestidx = 0;
    for ( int idx=1; idx<xvals.size(); idx++ )
    {
	if ( Math::Abs(value-xvals[idx]) <
	     Math::Abs(value-xvals[nearestidx]) )
	    nearestidx = idx;
    }

    return Geom::PointF( xvals[nearestidx], plot_.yVals()[nearestidx] );
}


bool uiHistogramDisplayBase::isNearLine( const Geom::PointF& pos,
					 float lineval ) const
{
    if ( mIsUdf(lineval) )
	return false;

    const Geom::PointF linepos =
			plot_.mapToPosition( Geom::PointF(lineval,0.f) );
    return Math::Abs(linepos.x_-pos.x_) <= cMaxLineDistance;
}


void uiHistogramDisplayBase::putN()
{
    setCornerText( tr("N=%1").arg(nrinpvals_) );
}


int uiHistogramDisplayBase::addVerticalLine( const OD::LineStyle& linestyle,
					     bool draggable )
{
    auto* line = new VerticalLine;
    line->draggable_ = draggable;
    verticallines_.add( line );
    verticalLineAdded( linestyle );
    return verticallines_.size()-1;
}


void uiHistogramDisplayBase::setVerticalLine( int lineidx, float value )
{
    if ( !verticallines_.validIdx(lineidx) )
	return;

    verticallines_.get( lineidx )->value_ = value;
    drawVerticalLine( lineidx );
}


void uiHistogramDisplayBase::setVerticalLineText( int lineidx,
						  const uiString& text,
						  Alignment::HPos side )
{
    if ( !verticallines_.validIdx(lineidx) )
	return;

    VerticalLine* line = verticallines_.get( lineidx );
    line->text_ = text;
    line->textside_ = side;
    drawVerticalLine( lineidx );
}


bool uiHistogramDisplayBase::isLineVisible( const VerticalLine& line ) const
{
    return !mIsUdf(line.value_) &&
	   plot_.xAxis()->range().includes( line.value_, true );
}


void uiHistogramDisplayBase::setShadedRanges(
				const TypeSet<Interval<float>>& ranges )
{
    shadedrgs_ = ranges;
    drawShadedRanges();
}


void uiHistogramDisplayBase::setColorBar( const ColTab::Sequence& sequence,
					  const Interval<float>& colorrg )
{
    colorbarseq_ = sequence;
    colorbarrg_ = colorrg;
    drawColorBar();
}


void uiHistogramDisplayBase::drawOverlays()
{
    for ( int idx=0; idx<verticallines_.size(); idx++ )
	drawVerticalLine( idx );

    drawShadedRanges();
    drawColorBar();
}


// uiHistogramDisplay
uiHistogramDisplay::uiHistogramDisplay( uiParent* p, const Setup& su,
					bool withheader )
    : uiFunctionDisplay(p,getHistogramSetup(su))
    , uiHistogramDisplayBase(this,*this,withheader)
{
    MouseEventHandler& meh = getMouseEventHandler();
    mAttachCB( meh.buttonPressed, uiHistogramDisplay::mousePressedCB );
    mAttachCB( meh.buttonReleased, uiHistogramDisplay::mouseReleasedCB );
    mAttachCB( meh.doubleClick, uiHistogramDisplay::doubleClickedCB );
}


uiHistogramDisplay::~uiHistogramDisplay()
{
    detachAllNotifiers();
    for ( auto* items : verticallineitems_ )
    {
	delete items->line_;
	delete items->text_;
    }

    deepErase( verticallineitems_ );
    deepErase( colorbarlines_ );
    deepErase( colorbaritems_ );
    deepErase( shadeitems_ );
    deepErase( baritems_ );
    delete corneritem_;
}


void uiHistogramDisplay::draw()
{
    uiFunctionDisplay::draw();
    drawOverlays();
    drawButton();
}


void uiHistogramDisplay::drawData()
{
    const int nrpts = xvals_.size();
    if ( nrpts < 2 )
	return;

    while ( baritems_.size() > nrpts )
	delete baritems_.pop();

    const uiAxisHandler* xax = xAxis();
    const uiAxisHandler* yax = yAxis( false );

    const float basepix = yax->getPix( yax->range().start_ );
    float xwidth = xvals_[1] - xvals_[0];
    for ( int idx=0; idx<nrpts; idx++ )
    {
	uiRectItem* baritem = baritems_.validIdx(idx) ? baritems_.get( idx )
						      : nullptr;
	const float xleft = idx ? (xvals_[idx] + xvals_[idx-1])/2
				: xvals_[idx] - xwidth/2;
	const float xright = idx==nrpts-1 ? xvals_[idx] + xwidth/2
					  : (xvals_[idx] + xvals_[idx+1])/2;
	const float origxpix = xax->getPix( xleft );
	const float barwidth = xax->getPix( xright ) - origxpix;
	const float barheight = yax->getPix( yvals_[idx] ) - basepix;
	if ( baritem )
	{
	    baritem->setRect( origxpix, basepix, barwidth, barheight );
	    continue;
	}

	baritem = scene().addRect( origxpix, basepix, barwidth, barheight );
	baritem->setZValue( 30 );
	baritem->setFillColor( OD::Color(200,160,140) );
	baritems_.add( baritem );
    }

    rePaint();
}


void uiHistogramDisplay::verticalLineAdded( const OD::LineStyle& linestyle )
{
    auto* items = new VerticalLineItems;
    items->line_ = scene().addItem( new uiLineItem );
    items->line_->setPenStyle( linestyle );
    items->line_->setZValue( cOverlayZValue+2 );
    items->line_->hide();
    if ( verticallines_.last()->draggable_ )
	items->line_->setCursor( MouseCursor(MouseCursor::SizeHor) );

    items->text_ = scene().addItem( new uiTextItem );
    items->text_->setZValue( cOverlayZValue+2 );
    items->text_->hide();
    verticallineitems_.add( items );
}


void uiHistogramDisplay::drawVerticalLine( int lineidx )
{
    const VerticalLine* line = verticallines_.get( lineidx );
    const VerticalLineItems* items = verticallineitems_.get( lineidx );
    if ( !line || !items )
	return;

    const bool isvisible = isLineVisible( *line );
    items->line_->setVisible( isvisible );
    items->text_->setVisible( isvisible );
    if ( !isvisible )
	return;

    const int linepix = xAxis()->getPix( line->value_ );
    const Interval<int> ypixrg = yAxis( false )->pixRange();
    items->line_->setLine( linepix, ypixrg.start_+2, linepix, ypixrg.stop_+1 );

    const bool isleft = line->textside_ == Alignment::Left;
    items->text_->setText( line->text_ );
    items->text_->setAlignment( isleft ? Alignment::Right : Alignment::Left );
    items->text_->setPos( uiPoint(isleft ? linepix-2 : linepix+2,height()/3) );
}


void uiHistogramDisplay::drawShadedRanges()
{
    while ( shadeitems_.size() > shadedrgs_.size() )
	delete shadeitems_.pop();

    while ( shadeitems_.size() < shadedrgs_.size() )
    {
	auto* shadeitem = scene().addItem( new uiRectItem );
	shadeitem->setFillColor( OD::Color(200,200,200,100), true );
	shadeitem->setPenStyle( OD::LineStyle(OD::LineStyle::None) );
	shadeitem->setZValue( setup_.curvzvaly_+1 );
	shadeitems_.add( shadeitem );
    }

    const Interval<int> ypixrg = yAxis( false )->pixRange();
    for ( int idx=0; idx<shadedrgs_.size(); idx++ )
    {
	const int startpix = xAxis()->getPix( shadedrgs_[idx].start_ );
	const int stoppix = xAxis()->getPix( shadedrgs_[idx].stop_ );
	uiRectItem* shadeitem = shadeitems_.get( idx );
	shadeitem->setRect( startpix, ypixrg.start_,
			    stoppix-startpix, ypixrg.width() );
	shadeitem->setVisible( stoppix-startpix > 2 );
    }
}


void uiHistogramDisplay::addColorBarItems()
{
    for ( int idx=0; idx<3; idx++ )
    {
	colorbaritems_.add( scene().addItem(new uiPixmapItem) );
	colorbaritems_.last()->setZValue( cOverlayZValue );
    }

    const OD::LineStyle linestyle( OD::LineStyle::Solid, 2,
				   OD::Color(0,255,0) );
    for ( int idx=0; idx<2; idx++ )
    {
	colorbarlines_.add( scene().addItem(new uiLineItem) );
	colorbarlines_.last()->setPenStyle( linestyle );
	colorbarlines_.last()->setZValue( cOverlayZValue+2 );
    }
}


void uiHistogramDisplay::drawColorBar()
{
    const bool isvisible = !colorbarrg_.isUdf();
    if ( isvisible && colorbaritems_.isEmpty() )
	addColorBarItems();

    for ( auto* item : colorbaritems_ )
	item->setVisible( isvisible );

    for ( auto* line : colorbarlines_ )
	line->setVisible( isvisible );

    if ( !isvisible )
	return;

    const uiAxisHandler* xax = xAxis();
    const int startpix = xax->getPix( colorbarrg_.start_ );
    const int stoppix = xax->getPix( colorbarrg_.stop_ );
    const int axisstartpix = xax->getPix( xax->range().start_ );
    const int axisstoppix = xax->getPix( xax->range().stop_ );
    const int toppix = viewHeight() - cColorBarHeight - 1;

    uiPixmap leftpixmap( startpix-axisstartpix, cColorBarHeight );
    leftpixmap.fill( colorbarseq_.color(0.f) );
    colorbaritems_.get( 0 )->setPixmap( leftpixmap );
    colorbaritems_.get( 0 )->setOffset( axisstartpix, toppix );

    uiPixmap centerpixmap( stoppix-startpix, cColorBarHeight );
    centerpixmap.fill( colorbarseq_, true );
    colorbaritems_.get( 1 )->setPixmap( centerpixmap );
    colorbaritems_.get( 1 )->setOffset( startpix, toppix );

    uiPixmap rightpixmap( axisstoppix-stoppix, cColorBarHeight );
    rightpixmap.fill( colorbarseq_.color(1.f) );
    colorbaritems_.get( 2 )->setPixmap( rightpixmap );
    colorbaritems_.get( 2 )->setOffset( stoppix, toppix );

    const int bottompix = toppix + cColorBarHeight - 1;
    colorbarlines_.get( 0 )->setLine( startpix, toppix+1, startpix, bottompix );
    colorbarlines_.get( 1 )->setLine( stoppix, toppix+1, stoppix, bottompix );
}


void uiHistogramDisplay::addButton( uiToolButton* button )
{
    buttonitem_ = scene().addItem( new uiObjectItem(button) );
    buttonitem_->setZValue( cOverlayZValue+2 );
    buttonitem_->setObjectSize( cButtonSize, cButtonSize );
    buttonitem_->setItemIgnoresTransformations( true );
    drawButton();
}


void uiHistogramDisplay::drawButton()
{
    if ( buttonitem_ )
	buttonitem_->setPos( cButtonMargin,
			     viewHeight()-cButtonSize-cButtonMargin );
}


void uiHistogramDisplay::setCornerText( const uiString& text )
{
    deleteAndNullPtr( corneritem_ );
    corneritem_ = scene().addItem(
			new uiTextItem(uiPoint(viewWidth()/10,0),text) );
    corneritem_->setPenColor( OD::Color::Black() );
    corneritem_->setZValue( 99999 );
}


void uiHistogramDisplay::mousePressedCB( CallBacker* )
{
    const MouseEvent& ev = getMouseEventHandler().event();
    if ( ev.leftButton() )
	mousePressed.trigger( Geom::PointF(ev.x(),ev.y()) );
}


void uiHistogramDisplay::mouseReleasedCB( CallBacker* )
{
    const MouseEvent& ev = getMouseEventHandler().event();
    if ( ev.leftButton() )
	mouseReleased.trigger( Geom::PointF(ev.x(),ev.y()) );
}


void uiHistogramDisplay::doubleClickedCB( CallBacker* )
{
    doubleClicked.trigger();
}
