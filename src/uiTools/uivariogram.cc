/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivariogram.h"

#include "arrayndimpl.h"
#include "bufstringset.h"
#include "survinfo.h"
#include "variogrammodels.h"

#include "uiaxishandlerbase.h"
#include "uifuncdispbase.h"
#include "uifunctiondisplayserver.h"
#include "uigeninput.h"
#include "uislider.h"
#include "uispinbox.h"
#include "od_helpids.h"

static const int cNrModelPts = 101;
static const int cNrSliderSteps = 100;

uiVariogramDlg::uiVariogramDlg( uiParent* p, bool isvert )
    : uiDialog(p,Setup(tr("Semi-variogram parameters"),
		       tr("Specify semi-variogram parameters"),
		       mODHelpKey(mVariogramDlgHelpID)))
{
    const int dxmin = SI().inlDistance() <= SI().crlDistance() ?
		(int)SI().inlDistance() : (int)SI().crlDistance();
    const int minrgval = isvert ? 30 : SI().xyInFeet() ?
	dxmin*mNINT32((float)300/dxmin) : dxmin*mNINT32((float) 100/dxmin);
    const int maxrgval = isvert ? 300 : SI().xyInFeet() ?
	dxmin*mNINT32((float) 10000/dxmin) : dxmin*mNINT32((float) 5000/dxmin);
    const int defrgval = isvert ? 50 : SI().xyInFeet() ?
	dxmin*mNINT32((float) 5000/dxmin) : dxmin*mNINT32((float) 2000/dxmin);
    const int minstepval = isvert ? 1 : dxmin;
    const int maxstepval = isvert ? 10 : 10*dxmin;
    const int defstep = isvert ? 1 : dxmin;
    const int minfldval = isvert ? 1 : 1000;
    const int maxfldval = isvert ? 100 : 100000;
    const int deffldval = isvert ? 10 : 1000;
    const int deffldstep = isvert ? 1 : 1000;

    uiString unitstr =
		isvert ? SI().getUiZUnitString() : SI().getUiXYUnitString();
    uiString lbl( tr("Maximum range %1").arg(unitstr) );
    auto* lblmaxrgfld = new uiLabeledSpinBox( this, lbl, 0 );
    maxrgfld_ = lblmaxrgfld->box();
    maxrgfld_->doSnap( true );
    maxrgfld_->setInterval( minrgval, maxrgval, defstep );
    maxrgfld_->setValue( defrgval );

    uiString lbl2(
	uiStrings::phrJoinStrings(uiStrings::sStep(),tr("%1").arg(unitstr)) );
    auto* lblstepfld = new uiLabeledSpinBox( this, lbl2, 0 );
    stepfld_ = lblstepfld->box();
    stepfld_->setInterval( minstepval, maxstepval, defstep );
    stepfld_->setValue( defstep );
    stepfld_->valueChanged.notify(mCB(this,uiVariogramDlg,stepChgCB));
    lblstepfld->attach( alignedBelow, lblmaxrgfld );
    lblstepfld->display( isvert );

    uiString lbl3 = tr("%1 number of pairs per lag distance")
		    .arg(isvert ? tr("Min") : tr("Max"));
    auto* lblfoldfld = new uiLabeledSpinBox( this, lbl3, 0 );
    foldfld_ = lblfoldfld->box();
    foldfld_->setInterval( minfldval, maxfldval, deffldstep );
    foldfld_->setValue( deffldval );
    lblfoldfld->attach( alignedBelow, lblstepfld );

    stepChgCB(0);
}


uiVariogramDlg::~uiVariogramDlg()
{}


void uiVariogramDlg::stepChgCB( CallBacker* )
{
    const int val = stepfld_->getIntValue();
    maxrgfld_->setStep( val, true );
}


int uiVariogramDlg::getMaxRg() const
{
    return maxrgfld_->getIntValue();
}


int uiVariogramDlg::getStep() const
{
    return stepfld_->getIntValue();
}


int uiVariogramDlg::getFold() const
{
    return foldfld_->getIntValue();
}

//------------------------------------------------------------------------

static const char* typestrs[] =
{
    "exponential",
    "spherical",
    "gaussian",
    0
};

uiVariogramDisplay::uiVariogramDisplay( uiParent* p, const Array2D<float>& data,
					const Array2D<float>& axes,
					const BufferStringSet& labels,
					int maxrg, bool ishor )
    : uiDialog(p,Setup(tr("Variogram analysis"),mNoDlgTitle,
		       mODHelpKey(mVariogramDisplayHelpID)).modal(false))
    , data_(*new Array2DImpl<float>(data))
    , axes_(*new Array2DImpl<float>(axes))
    , maxrg_(sCast(float,maxrg))
{
    setCtrlStyle( CloseOnly );

    float maxval = 0.f;
    for ( int icomp=0; icomp<labels.size(); icomp++ )
	maxval = mMAX( maxval, getMaxValue(icomp) );

    const Interval<float> xrg( 0.f, maxrg_ );
    const Interval<float> yrg( 0.f, 1.1f*maxval );
    uiSlider::Setup sillsu( tr("Sill") );
    sillsu.withedit( true ).nrdec( 3 ).isvertical( true ).sldrsize( 290 );
    sillfld_ = new uiSlider( this, sillsu, "Sill" );
    sillfld_->setInterval( 0.f, yrg.stop_, yrg.stop_/cNrSliderSteps );
    sillfld_->setValue( getMaxValue(0) );

    uiFuncDispBase::Setup fdsu;
    fdsu.xrg( xrg ).yrg( yrg ).canvaswidth( 600 ).canvasheight( 350 )
	.noy2axis( true ).noy2gridline( true ).useyscalefory2( true )
	.drawscattery1( true );
    disp_ = GetFunctionDisplayServer().createFunctionDisplay( this, fdsu );
    const uiString unitstr =
		ishor ? SI().getUiXYUnitString() : SI().getUiZUnitString();
    disp_->xAxis()->setCaption( tr("Lag distance %1").arg(unitstr) );
    disp_->yAxis( false )->setCaption( tr("Normalized variance") );
    disp_->uiobj()->attach( rightOf, sillfld_ );

    labelfld_ = new uiGenInput( this, ishor ? tr("Direction") : tr("Source"),
				StringListInpSpec(labels) );
    labelfld_->attach( rightAlignedAbove, disp_->uiobj() );

    const float rangestep = maxrg_ / cNrSliderSteps;
    uiSlider::Setup rangesu( tr("Range %1").arg(unitstr) );
    rangesu.withedit( true ).nrdec( 1 ).sldrsize( 450 );
    rangefld_ = new uiSlider( this, rangesu, "Range" );
    rangefld_->setInterval( rangestep, maxrg_, rangestep );
    rangefld_->setValue( maxrg_/4 );
    rangefld_->attach( centeredBelow, disp_->uiobj() );

    typefld_ = new uiGenInput( this, tr("Variogram model"),
			       StringListInpSpec(typestrs) );
    typefld_->attach( alignedBelow, rangefld_ );

    mAttachCB( labelfld_->valueChanged, uiVariogramDisplay::labelChangedCB );
    mAttachCB( typefld_->valueChanged, uiVariogramDisplay::modelChangedCB );
    mAttachCB( rangefld_->valueChanged, uiVariogramDisplay::modelChangedCB );
    mAttachCB( sillfld_->valueChanged, uiVariogramDisplay::modelChangedCB );

    labelChangedCB( nullptr );
    modelChangedCB( nullptr );
}


uiVariogramDisplay::~uiVariogramDisplay()
{
    detachAllNotifiers();
    delete &data_;
    delete &axes_;
}


float uiVariogramDisplay::getMaxValue( int icomp ) const
{
    float maxval = 0.f;
    for ( int ilag=0; ilag<data_.info().getSize(1); ilag++ )
    {
	const float val = data_.get( icomp, ilag );
	if ( !mIsUdf(val) )
	    maxval = mMAX( maxval, val );
    }

    return maxval;
}


void uiVariogramDisplay::labelChangedCB( CallBacker* )
{
    const int icomp = labelfld_->getIntValue();
    TypeSet<float> lags, vals;
    for ( int ilag=0; ilag<data_.info().getSize(1); ilag++ )
    {
	const float val = data_.get( icomp, ilag );
	if ( mIsUdf(val) )
	    continue;

	lags.add( axes_.get(icomp,ilag) );
	vals.add( val );
    }

    disp_->setVals( lags.arr(), vals.arr(), lags.size() );
}


void uiVariogramDisplay::modelChangedCB( CallBacker* )
{
    const float nugget = 0.f;
    const float range = rangefld_->getFValue();
    const float sill = sillfld_->getFValue();
    TypeSet<float> lags;
    for ( int idx=0; idx<cNrModelPts; idx++ )
	lags.add( maxrg_*idx/(cNrModelPts-1) );

    TypeSet<float> vals( cNrModelPts, 0.f );
    getVariogramModel( typefld_->text(), nugget, sill, range, cNrModelPts,
		       lags.arr(), vals.arr() );

    disp_->setY2Vals( lags.arr(), vals.arr(), cNrModelPts );
}
