/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiselsurvranges.h"

#include "math.h"
#include "survinfo.h"
#include "zdomain.h"

#include "uibutton.h"
#include "uilabel.h"
#include "uilineedit.h"
#include "uispinbox.h"
#include "uistrings.h"

static const int cUnLim = 1000000;
static const float cMaxUnsnappedZStep = 0.999f;


namespace
{
    // Guard against single or nested non user calls
    // that triggers value change events.
    struct PauseDivCalcGuard
    {
	explicit PauseDivCalcGuard( bool& flag )
	    : flag_( flag )
	    , prev_( flag )
	{
	    flag_ = true;
	}

	~PauseDivCalcGuard()
	{
	    flag_ = prev_;
	}

	bool& flag_;
	bool prev_;
    };
}


// uiSelZRange

uiSelZRange::uiSelZRange( uiParent* p, bool wstep, const ZDomain::Info& zinfo )
    : uiGroup(p,"Z range selection")
    , zinfo_(&zinfo)
    , prevrg_(StepInterval<float>::udf())
    , rangeChanged(this)
{
    makeInpFields( wstep );
}


uiSelZRange::uiSelZRange( uiParent* p, bool wstep, const char* domky,
			  const char* zunitstr )
    : uiSelZRange(p,wstep,ZDomain::Info::getFrom(domky,zunitstr))
{}


uiSelZRange::uiSelZRange( uiParent* p, bool wstep, bool isrel,
			  const char* lbltxt, const char* domky,
			  const char* zunitstr )
    : uiSelZRange(p,wstep,domky,zunitstr)
{
    if ( lbltxt && *lbltxt )
	setLabel( toUiString(lbltxt) );

    setIsRelative( isrel );
}


uiSelZRange::uiSelZRange( uiParent* p, const ZSampling& limitrg, bool wstep,
			  const char* lbltxt, const char* domky,
			  const char* zunitstr )
    : uiSelZRange(p,wstep,domky,zunitstr)
{
    if ( lbltxt && *lbltxt )
	setLabel( toUiString(lbltxt) );

    setRangeLimits( limitrg );
    setRange( limitrg );
}


uiSelZRange::~uiSelZRange()
{
    detachAllNotifiers();
}


void uiSelZRange::setLabel( const uiString& lbl )
{
    lblfld_->setText( lbl );
}


bool uiSelZRange::isSIDomain() const
{
    return zDomain().isCompatibleWith( SI().zDomainInfo() );
}


bool uiSelZRange::canSnap() const
{
    return isSIDomain() &&
	SI().zRange(false).step_ > cMaxUnsnappedZStep / zDomain().userFactor();
}


void uiSelZRange::displayStep( bool yn )
{
    if ( stepfld_ )
	stepfld_->display( yn );
}


void uiSelZRange::setIsRelative( bool yn )
{
    if ( yn == isrel_ )
	return;

    PauseDivCalcGuard guard( pausedivcalc_ );

    isrel_ = yn;
    if ( isrel_ )
    {
	const ZSampling limitrg( -sCast(float,cUnLim),
				 sCast(float,cUnLim), 1.f );
	startfld_->setInterval( limitrg );
	stopfld_->setInterval( limitrg );
	setRange( ZSampling(0.f,0.f,1.f) );
    }
    else if ( isSIDomain() )
	setRange( SI().zRange(true) );
}


void uiSelZRange::makeInpFields( bool wstep )
{
    lblfld_ = new uiLabel( this, zDomain().getRange() );

    const float zfac = sCast( float, zDomain().userFactor() );
    ZSampling limitrg;
    if ( isSIDomain() )
	limitrg = SI().zRange( false );
    else
    {
	limitrg.set( zDomain().getReasonableZRange(true), 1.f );
	if ( limitrg.isUdf() )
	    limitrg.set( -sCast(float,cUnLim), sCast(float,cUnLim), 1.f );
    }

    limitrg.scale( zfac );

    const bool cansnap = canSnap();
    const int nrdecimals = cansnap ? 0
			 : zDomain().nrDecimals( limitrg.step_, false );
    const StepInterval<int> izrg( mNINT32(limitrg.start_),
				  mNINT32(limitrg.stop_),
				  mNINT32(limitrg.step_) );

    startfld_ = new uiSpinBox( this, nrdecimals, "Z start" );
    startfld_->attach( rightOf, lblfld_ );

    stopfld_ = new uiSpinBox( this, nrdecimals, "Z stop" );
    stopfld_->attach( rightOf, startfld_ );
    if ( nrdecimals==0 )
    {
	startfld_->setInterval( izrg );
	stopfld_->setInterval( izrg );
    }
    else
    {
	startfld_->setInterval( limitrg );
	stopfld_->setInterval( limitrg );
    }

    startfld_->doSnap( cansnap );
    stopfld_->doSnap( cansnap );

    if ( wstep )
    {
	stepfld_ = new uiLabeledSpinBox( this, uiStrings::sStep(), nrdecimals,
					 "Z step" );
	if ( nrdecimals==0 )
	    stepfld_->box()->setInterval(
		StepInterval<int>(izrg.step_,izrg.width(),izrg.step_) );
	else
	    stepfld_->box()->setInterval(
	     StepInterval<float>(limitrg.step_,limitrg.width(),limitrg.step_));

	stepfld_->box()->doSnap( cansnap );
	stepfld_->attach( rightOf, stopfld_ );
    }

    if ( isSIDomain() )
    {
	ZSampling workzrg = SI().zRange( true );
	workzrg.scale( zfac );
        startfld_->setValue( workzrg.start_ );
        stopfld_->setValue( workzrg.stop_ );
	if ( wstep )
            stepfld_->box()->setValue( workzrg.step_ );
    }

    const CallBack cb( mCB(this,uiSelZRange,valChg) );
    startfld_->valueChanging.notify( cb );
    stopfld_->valueChanging.notify( cb );
    if ( stepfld_ )
	stepfld_->box()->valueChanging.notify( cb );

    setHAlignObj( startfld_ );
}


ZSampling uiSelZRange::getRange() const
{
    ZSampling zrg( startfld_->getFValue(), stopfld_->getFValue(),
		   stepfld_ ? stepfld_->box()->getFValue() : 1.f );
    zrg.scale( 1.f / zDomain().userFactor() );
    if ( !stepfld_ && isSIDomain() )
        zrg.step_ = SI().zRange(true).step_;

    return zrg;
}


template <class T>
static void adaptRangeToLimits( const StepInterval<T>& rg,
				StepInterval<T>& limit,
				StepInterval<T>& newrg )
{
    if ( mIsUdf(rg.start_) || mIsUdf(rg.stop_) )
    {
	newrg = rg;
	return;
    }

    const double eps = 1e-4;
    if ( mIsZero(limit.step_,eps) || mIsUdf(limit.step_) )
        limit.step_ = 1;

    const double realstartdif = double(rg.start_) - double(limit.start_);
    const double realstartidx = realstartdif / double(limit.step_);
    const double realstepfac = double(rg.step_) / double(limit.step_);
    const bool useoldstep = !mIsZero(realstartidx-mNINT32(realstartidx),eps) ||
			    !mIsZero(realstepfac-mNINT32(realstepfac),eps);
    int stepfac = useoldstep ? 1 : mNINT32(realstepfac);
    if ( stepfac == 0 )
	stepfac = 1;

    int startidx = mNINT32( ceil(realstartidx-eps) );
    if ( startidx < 0 )
	startidx = (startidx*(1-stepfac)) % stepfac;

    const double width = mMIN(rg.stop_,limit.stop_) - limit.atIndex(startidx);
    const double realnrsteps = width / (stepfac*limit.step_);
    const int stopidx = startidx
			+ stepfac * mNINT32( Math::Floor(realnrsteps+eps) );

    if ( startidx <= stopidx )
    {
        newrg.start_ = limit.atIndex( startidx );
        newrg.stop_ = limit.atIndex( stopidx );
        newrg.step_ = stepfac * limit.step_;
    }
    else
	newrg = limit;
}


void uiSelZRange::setRange( const ZSampling& inpzrg )
{
    PauseDivCalcGuard guard( pausedivcalc_ );

    ZSampling zrg( inpzrg );
    zrg.scale( sCast(float,zDomain().userFactor()) );

    ZSampling limitrg = startfld_->getFInterval();
    ZSampling newzrg;
    adaptRangeToLimits<float>( zrg, limitrg, newzrg );

    const int nrdecimals = canSnap()
			 ? 0 : zDomain().nrDecimals( limitrg.step_, false );
    if ( nrdecimals==0 )
    {
        startfld_->setValue( mNINT32(newzrg.start_) );
        stopfld_->setValue( mNINT32(newzrg.stop_) );
	if ( stepfld_ )
            stepfld_->box()->setValue( mNINT32(newzrg.step_) );
    }
    else
    {
        startfld_->setValue( newzrg.start_ );
        stopfld_->setValue( newzrg.stop_ );
	if ( stepfld_ )
            stepfld_->box()->setValue( newzrg.step_ );
    }

    if ( stepfld_ )
    {
	prevrg_.start_ = startfld_->getFValue();
	prevrg_.stop_ = stopfld_->getFValue();
	prevrg_.step_ = stepfld_->box()->getFValue();
    }
}


void uiSelZRange::setRangeLimits( const ZSampling& zlimits )
{
    PauseDivCalcGuard guard( pausedivcalc_ );

    ZSampling zrg( zlimits );
    zrg.scale( sCast(float,zDomain().userFactor()) );
    startfld_->setInterval( zrg );
    stopfld_->setInterval( zrg );

    bool cansnap = canSnap();
    startfld_->doSnap( cansnap );
    stopfld_->doSnap( cansnap );

    if ( stepfld_ )
    {
        stepfld_->box()->setMinValue( zrg.step_ );
        stepfld_->box()->setMaxValue( mMAX(zrg.step_, zrg.stop_-zrg.start_) );
	stepfld_->box()->setStep( zrg.step_, cansnap );
    }
}


void uiSelZRange::valChg( CallBacker* cb )
{
    if ( !isrel_ && startfld_->getFValue() > stopfld_->getFValue() )
    {
	const bool chgstart = cb == stopfld_;
	if ( chgstart )
	    startfld_->setValue( stopfld_->getFValue() );
	else
	    stopfld_->setValue( startfld_->getFValue() );
    }

    if ( !isrel_ && stepfld_ && !pausedivcalc_ )
    {
	const float start = startfld_->getFValue();
	const float stop = stopfld_->getFValue();
	const float step = stepfld_->box()->getFValue();
	const float residual = fmod( stop - start, step );
	if ( mIsUdf(intentdelta_) )
		intentdelta_ = prevrg_.isUdf() ?
			       stop - start :
			       prevrg_.stop_ - prevrg_.start_;

	if ( cb == stepfld_->box() )
	{
	    float targetstop = start + intentdelta_;
	    if ( targetstop > stopfld_->maxFValue() )
		targetstop = stopfld_->maxFValue();

	    if ( targetstop < start )
		targetstop = start;

	    const float myresidual = fmod( targetstop - start, step );
	    const float down = targetstop - myresidual;

	    float best = down;
	    const float up = down + step;
	    if ( up <= stopfld_->maxFValue() )
	    {
		const float distdown = targetstop - down;
		const float distup = up - targetstop;
		if ( distup <= distdown ) // tie -> prefer up
		    best = up;
	    }

	    isuserintentcall_ = false; // Secondary call, not user intent
	    stopfld_->setValue( best );
	    isuserintentcall_ = true; // Refresh state for next call
	}
	else if ( cb == stopfld_ && residual != 0 )
	{
	    isuserintentcall_ = true; // User intent call, not secondary call
	    bool forward = stop > prevrg_.stop_;
	    if ( forward )
		stopfld_->setValue( stop - residual + step <=
				    stopfld_->maxFValue() ?
					stop - residual + step :
					prevrg_.stop_ );
	    else
		stopfld_->setValue( stop - residual >= start ?
					stop - residual :
					start );
	}
	else if ( cb == startfld_ )
	{
	    isuserintentcall_ = true; // User intent call, not secondary call
	    float newstop = stop + start - prevrg_.start_;
	    if ( newstop <= stopfld_->maxFValue() )
		stopfld_->setValue( newstop );
	    else
		stopfld_->setValue( stopfld_->maxFValue() -
				      fmod(stopfld_->maxFValue()-start, step) );
	}

	prevrg_.start_ = startfld_->getFValue();
	prevrg_.stop_ = stopfld_->getFValue();
	prevrg_.step_ = stepfld_->box()->getFValue();
	if ( isuserintentcall_ && cb != stepfld_->box() )
	    intentdelta_ = prevrg_.stop_ - prevrg_.start_;
    }

    rangeChanged.trigger();
}



// uiSelNrRange

uiSelNrRange::uiSelNrRange( uiParent* p, uiSelNrRange::Type typ, bool wstep )
    : uiGroup(p,typ == Inl ? "In-line range selection"
	     : (typ == Crl ? "Cross-line range selection"
			   : "Number range selection"))
    , checked(this)
    , rangeChanged(this)
    , defstep_(1)
    , prevrg_(StepInterval<int>::udf())
{
    StepInterval<int> rg( 1, mUdf(int), 1 );
    StepInterval<int> wrg( rg );
    lbltxt_ = tr("Number");
    if ( typ != Gen )
    {
	const TrcKeySampling& hs( SI().sampling(false).hsamp_ );
	rg = typ == Inl ? hs.inlRange() : hs.crlRange();
	const TrcKeySampling& whs( SI().sampling(true).hsamp_ );
	wrg = typ == Inl ? whs.inlRange() : whs.crlRange();
	lbltxt_ = typ == Inl ? uiStrings::sInline() : uiStrings::sCrossline();
	defstep_ = typ == Inl ? SI().inlStep() : SI().crlStep();
    }

    makeInpFields( rg, wstep, typ==Gen );
    setRange( wrg );
    mAttachCB( preFinalize(), uiSelNrRange::doFinalize );
}


uiSelNrRange::uiSelNrRange( uiParent* p, bool wstep, const uiString& lbltxt,
			    const StepInterval<int>* limitrg )
    : uiGroup(p,BufferString(toString(lbltxt)," range selection"))
    , lbltxt_(lbltxt)
    , defstep_(limitrg ? limitrg->step_ : 1)
    , checked(this)
    , rangeChanged(this)
    , prevrg_(StepInterval<int>::udf())
{
    StepInterval<int> rg( 1, mUdf(int), 1 );
    if ( limitrg )
	rg = *limitrg;

    makeInpFields( rg, wstep, false );
    mAttachCB( preFinalize(), uiSelNrRange::doFinalize );
}


uiSelNrRange::uiSelNrRange( uiParent* p, const StepInterval<int>& limitrg,
			    bool wstep, const char* lbltxt )
    : uiSelNrRange(p,wstep,toUiString(lbltxt),&limitrg)
{
}


uiSelNrRange::~uiSelNrRange()
{
    detachAllNotifiers();
}


void uiSelNrRange::displayStep( bool yn )
{
    if ( stepfld_ )
	stepfld_->display( yn );
}


void uiSelNrRange::makeInpFields( StepInterval<int> limitrg, bool wstep,
				  bool isgen )
{
    const CallBack cb( mCB(this,uiSelNrRange,valChg) );
    const BufferString lbltxt = toString( lbltxt_ );
    startfld_ = new uiSpinBox( this, 0, BufferString(lbltxt," start") );
    startfld_->setInterval( limitrg );
    startfld_->doSnap( true );
    uiObject* stopfld;
    if ( isgen )
    {
	stopfld = nrstopfld_ = new uiLineEdit( this,
					       BufferString(lbltxt," stop") );
	nrstopfld_->setHSzPol( uiObject::Small );
	nrstopfld_->editingFinished.notify( cb );
    }
    else
    {
	stopfld = icstopfld_ = new uiSpinBox( this, 0,
					      BufferString(lbltxt," stop") );
	icstopfld_->setInterval( limitrg );
	icstopfld_->doSnap( true );
	icstopfld_->valueChanging.notify( cb );
    }

    stopfld->attach( rightOf, startfld_ );

    if ( wstep )
    {
	stepfld_ = new uiLabeledSpinBox( this, uiStrings::sStep(), 0,
					 BufferString(lbltxt," step") );
	stepfld_->box()->setInterval( StepInterval<int>(
			limitrg.step_,
			limitrg.width() ? limitrg.width() : limitrg.step_,
			limitrg.step_) );
	stepfld_->box()->doSnap( true );
	stepfld_->box()->valueChanging.notify( cb );
	if ( stopfld )
	    stepfld_->attach( rightOf, stopfld );
    }

    startfld_->valueChanging.notify( cb );
    setHAlignObj( startfld_ );
}


int uiSelNrRange::getStopVal() const
{
    if ( icstopfld_ )
	return icstopfld_->getIntValue();

    const char* txt = nrstopfld_->text();
    return txt && *txt ? toInt(txt) : mUdf(int);
}


void uiSelNrRange::setStopVal( int nr )
{
    PauseDivCalcGuard guard( pausedivcalc_ );

    if ( icstopfld_ )
	icstopfld_->setValue( nr );
    else
    {
	if ( mIsUdf(nr) )
	    nrstopfld_->setText( "" );
	else
	    nrstopfld_->setValue( nr );
    }
}


void uiSelNrRange::valChg( CallBacker* cb )
{
    if ( startfld_->getIntValue() > getStopVal() )
    {
	const bool chgstop = cb == startfld_;
	if ( chgstop )
	    setStopVal( startfld_->getIntValue() );
	else
	    startfld_->setValue( getStopVal() );
    }

    if ( stepfld_ && icstopfld_ && !pausedivcalc_ )
    {
	const int start = startfld_->getIntValue();
	const int stop = icstopfld_->getIntValue();
	const int step = stepfld_->box()->getIntValue();
	const int residual = ( stop - start ) % step;
	if ( mIsUdf(intentdelta_) )
		intentdelta_ = prevrg_.isUdf() ?
			       stop - start :
			       prevrg_.stop_ - prevrg_.start_;

	if ( cb == stepfld_->box() )
	{
	    int targetstop = start + intentdelta_;
	    if ( targetstop > icstopfld_->maxValue() )
		targetstop = icstopfld_->maxValue();

	    if ( targetstop < start )
		targetstop = start;

	    const int myresidual = ( targetstop - start ) % step;
	    const int down = targetstop - myresidual;

	    int best = down;
	    const int up = down + step;
	    if ( up <= icstopfld_->maxValue() )
	    {
		const int distdown = targetstop - down;
		const int distup = up - targetstop;
		if ( distup <= distdown ) // tie -> prefer up
		    best = up;
	    }

	    isuserintentcall_ = false; // Secondary call, not user intent
	    icstopfld_->setValue( best );
	    isuserintentcall_ = true; // Refresh the state for next call
	}
	else if ( cb == icstopfld_ && residual != 0 )
	{
	    isuserintentcall_ = true; // User intent call, not secondary call
	    bool forward = stop > prevrg_.stop_;
	    if ( forward )
		icstopfld_->setValue( stop - residual + step <=
				      icstopfld_->maxValue() ?
				      stop - residual + step :
				      prevrg_.stop_ );
	    else
		icstopfld_->setValue( stop - residual >= start ?
				      stop - residual : start );
	}
	else if ( cb == startfld_ )
	{
	    isuserintentcall_ = true; // User intent call, not secondary call
	    int newstop = stop + start - prevrg_.start_;
	    if ( newstop <= icstopfld_->maxValue() )
		icstopfld_->setValue( newstop );
	    else
		icstopfld_->setValue( icstopfld_->maxValue() -
				      (icstopfld_->maxValue()-start) % step );
	}

	prevrg_.start_ = startfld_->getIntValue();
	prevrg_.stop_ = icstopfld_->getIntValue();
	prevrg_.step_ = stepfld_->box()->getIntValue();
	if ( isuserintentcall_ && cb != stepfld_->box() )
	    intentdelta_ = prevrg_.stop_ - prevrg_.start_;
    }

    rangeChanged.trigger();
}


void uiSelNrRange::doFinalize( CallBacker* )
{
    if ( finalized_ )
	return;

    const uiString lbl = uiStrings::phrJoinStrings( lbltxt_,
				uiStrings::sRange().toLower() );
    if ( withchk_ )
    {
	cbox_ = new uiCheckBox( this, lbl );
	cbox_->attach( leftTo, startfld_ );
	mAttachCB( cbox_->activated, uiSelNrRange::checkBoxSel );
	setChecked( checked_ );
	checkBoxSel( nullptr );
    }
    else
	new uiLabel( this, lbl, startfld_ );

    finalized_ = true;
}


StepInterval<int> uiSelNrRange::getRange() const
{
    return StepInterval<int>( startfld_->getIntValue(), getStopVal(),
			stepfld_ ? stepfld_->box()->getIntValue() : defstep_ );
}


void uiSelNrRange::setRange( const StepInterval<int>& rg )
{
    PauseDivCalcGuard guard( pausedivcalc_ );

    StepInterval<int> limitrg = startfld_->getInterval();
    StepInterval<int> newrg;
    adaptRangeToLimits<int>( rg, limitrg, newrg );

    startfld_->setValue( newrg.start_ );
    setStopVal( newrg.stop_ );
    if ( stepfld_ )
    {
        stepfld_->box()->setValue( newrg.step_ );
	stepfld_->box()->setMinValue( newrg.step_ );
    }

    startfld_->setStep( newrg.step_, true );
    if ( icstopfld_ )
	icstopfld_->setStep( newrg.step_, true );

    if ( stepfld_ && icstopfld_ )
    {
	prevrg_.start_ = startfld_->getIntValue();
	prevrg_.stop_ = icstopfld_->getIntValue();
	prevrg_.step_ = stepfld_->box()->getIntValue();
    }
}


void uiSelNrRange::setLimitRange( const StepInterval<int>& limitrg )
{
    PauseDivCalcGuard guard( pausedivcalc_ );

    startfld_->setInterval( limitrg );
    startfld_->setStep( limitrg.step_, true );
    if ( icstopfld_ )
    {
	icstopfld_->setInterval( limitrg );
	icstopfld_->setStep( limitrg.step_, true );
    }

    if ( stepfld_ )
    {
        stepfld_->box()->setMinValue( limitrg.step_ );
        stepfld_->box()->setMaxValue( mMAX(limitrg.step_,
                                           limitrg.stop_-limitrg.start_) );
    }
}


bool uiSelNrRange::isChecked()
{ return checked_; }


void uiSelNrRange::setChecked( bool yn )
{
    checked_ = yn;
    if ( cbox_ ) cbox_->setChecked( yn );
}


void uiSelNrRange::checkBoxSel( CallBacker* cb )
{
    if ( !cbox_ ) return;

    checked_ = cbox_->isChecked();
    const bool elemsens = cbox_->sensitive() && cbox_->isChecked();

    if ( startfld_ )
	startfld_->setSensitive( elemsens );
    if ( icstopfld_ )
	icstopfld_->setSensitive( elemsens );
    if ( stepfld_ )
	stepfld_->setSensitive( elemsens );
    if ( nrstopfld_ )
	nrstopfld_->setSensitive( elemsens );

    checked.trigger(this);
}



// uiSelSteps

uiSelSteps::uiSelSteps( uiParent* p, bool is2d )
    : uiGroup(p,"Step selection")
{
    BinID stp( 0, 1 );
    uiString lbl = mJoinUiStrs( sTraceNumber(), sStep() );
    uiSpinBox* firstbox = nullptr;
    if ( !is2d )
    {
	stp = SI().sampling(true).hsamp_.step_;
	firstbox = inlfld_ = new uiSpinBox( this, 0, "inline step" );
	inlfld_->setInterval( StepInterval<int>(stp.inl(),cUnLim,stp.inl()) );
	inlfld_->doSnap( true );
	lbl = toUiString("%1/%2 %3")
	      .arg(uiStrings::sInline()).arg(uiStrings::sCrossline())
	      .arg(uiStrings::sSteps());
    }
    crlfld_ = new uiSpinBox( this, 0, "crossline step" );
    crlfld_->setInterval( StepInterval<int>(stp.crl(),cUnLim,stp.crl()) );
    crlfld_->doSnap( true );
    if ( inlfld_ )
	crlfld_->attach( rightOf, inlfld_ );
    else
	firstbox = crlfld_;

    new uiLabel( this, lbl, firstbox );
    setHAlignObj( firstbox );
}


uiSelSteps::~uiSelSteps()
{}


BinID uiSelSteps::getSteps() const
{
    return BinID( inlfld_ ? inlfld_->getIntValue() : 0,
		  crlfld_->getIntValue() );
}


void uiSelSteps::setSteps( const BinID& bid )
{
    crlfld_->setValue( bid.crl() );
    if ( inlfld_ )
	inlfld_->setValue( bid.inl() );
}



// uiSelHRange

uiSelHRange::uiSelHRange( uiParent* p, bool wstep,
			  const TrcKeySampling* hslimit )
    : uiGroup(p,"Hor range selection")
{
    inlfld_ = new uiSelNrRange( this, uiSelNrRange::Inl, wstep );
    crlfld_ = new uiSelNrRange( this, uiSelNrRange::Crl, wstep );
    crlfld_->attach( alignedBelow, inlfld_ );
    if ( hslimit )
    {
	const StepInterval<int> inlrg = hslimit->inlRange();
	const StepInterval<int> crlrg = hslimit->crlRange();
	inlfld_->setLimitRange( inlrg );
	crlfld_->setLimitRange( crlrg );
    }

    setHAlignObj( inlfld_ );
}


uiSelHRange::~uiSelHRange()
{
}


void uiSelHRange::displayStep( bool yn )
{
    inlfld_->displayStep( yn );
    crlfld_->displayStep( yn );
}


TrcKeySampling uiSelHRange::getSampling() const
{
    TrcKeySampling hs( true );
    hs.set( inlfld_->getRange(), crlfld_->getRange() );
    return hs;
}


void uiSelHRange::setSampling( const TrcKeySampling& hs )
{
    inlfld_->setRange( hs.inlRange() );
    crlfld_->setRange( hs.crlRange() );
}


void uiSelHRange::setLimits( const TrcKeySampling& hs )
{
    inlfld_->setLimitRange( hs.inlRange() );
    crlfld_->setLimitRange( hs.crlRange() );
}



// uiSelSubvol

uiSelSubvol::uiSelSubvol( uiParent* p, bool wstep, const ZDomain::Info& zinfo )
    : uiGroup(p,"Sub vol selection")
    , hfld_(new uiSelHRange(this,wstep))
    , zfld_(new uiSelZRange(this,wstep,zinfo))
{
    zfld_->attach( alignedBelow, hfld_ );
    setHAlignObj( hfld_ );
}


uiSelSubvol::uiSelSubvol( uiParent* p, bool wstep, const char* zdomkey,
			  const char* zunitstr )
    : uiSelSubvol(p,wstep,ZDomain::Info::getFrom(zdomkey,zunitstr))
{}


uiSelSubvol::~uiSelSubvol()
{}


TrcKeyZSampling uiSelSubvol::getSampling() const
{
    TrcKeyZSampling tkzs( false );
    tkzs.hsamp_ = hfld_->getSampling();
    tkzs.zsamp_ = zfld_->getRange();
    return tkzs;
}


void uiSelSubvol::setSampling( const TrcKeyZSampling& tkzs )
{
    hfld_->setSampling( tkzs.hsamp_ );
    zfld_->setRange( tkzs.zsamp_ );
}


void uiSelSubvol::setLimits( const TrcKeyZSampling& tkzs )
{
    hfld_->setLimits( tkzs.hsamp_ );
    zfld_->setRangeLimits( tkzs.zsamp_ );
}
