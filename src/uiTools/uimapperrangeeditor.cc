/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uimapperrangeeditor.h"

#include "uiaxishandlerbase.h"
#include "uihistogramdisplay.h"

#include "coltabmapper.h"
#include "coltabsequence.h"


uiMapperRangeEditor::uiMapperRangeEditor( uiParent* p, int id, bool fixdrawrg )
    : uiHistogramSel( p, uiHistogramDisplay::Setup()
			.border( uiBorder(20,20,20,40)).fixdrawrg(fixdrawrg),id)
    , ctmapper_(new ColTab::MapperSetup)
    , ctseq_(new ColTab::Sequence)
    , sequenceChanged(this)
{
}


uiMapperRangeEditor::~uiMapperRangeEditor()
{
    detachAllNotifiers();
    delete ctseq_;
    delete ctmapper_;
}


void uiMapperRangeEditor::setEmpty()
{
    uiHistogramSel::setEmpty();
    histogramdisp_->setColorBar( *ctseq_, Interval<float>::udf() );
}


void uiMapperRangeEditor::setColTabMapperSetup( const ColTab::MapperSetup& ms )
{
    uiFuncDispBase& plot = histogramdisp_->plot();
    uiAxisHandlerBase* axhndler = plot.xAxis();
    if ( !axhndler ) return;

    StepInterval<float> axrange = axhndler->range();

    if ( !ms.range_.includes(axrange.start_,true) ||
	 !ms.range_.includes(axrange.stop_,true) )
    {
	axrange.include( ms.range_ );
	plot.setup().xrg( axrange );
	plot.gatherInfo();
	plot.draw();
    }

    *ctmapper_ = ms;
    ctmapper_->type_ = ColTab::MapperSetup::Fixed;
    const Interval<float> rg = ctmapper_->range_;
    cliprg_.start_ = rg.isRev() ? rg.stop_ : rg.start_;
    cliprg_.stop_ = rg.isRev() ? rg.start_ : rg.stop_;
    setDefaultSelRange( cliprg_ );
    drawAgain();
}


void uiMapperRangeEditor::setColTabSeq( const ColTab::Sequence& cseq )
{
    *ctseq_ = cseq;
    drawAgain();
}


void uiMapperRangeEditor::drawColorBar()
{
    ColTab::Sequence ctseq( *ctseq_ );
    if ( ctmapper_->flipseq_ || ctmapper_->range_.width() < 0 )
	ctseq.flipColor();

    histogramdisp_->setColorBar( ctseq, cliprg_ );
}


void uiMapperRangeEditor::makeSymmetricalIfNeeded( bool isstartfixed )
{
    if ( ctmapper_->type_==ColTab::MapperSetup::Fixed &&
	     !mIsUdf(ctmapper_->symmidval_) )
    {
	if ( isstartfixed )
	    cliprg_.stop_ = 2*ctmapper_->symmidval_ - cliprg_.start_;
	else
	    cliprg_.start_ = 2*ctmapper_->symmidval_ - cliprg_.stop_;
    }
}


void uiMapperRangeEditor::useClipRange()
{
    ctmapper_->range_.start_ =
	    ctmapper_->range_.isRev() ? cliprg_.stop_ : cliprg_.start_;
    ctmapper_->range_.stop_ =
	    ctmapper_->range_.isRev() ? cliprg_.start_ : cliprg_.stop_;
}
