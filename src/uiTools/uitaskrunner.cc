/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitaskrunner.h"

#include "mousecursor.h"

#include "uibutton.h"
#include "uimsg.h"
#include "uiprogressbar.h"
#include "uistatusbar.h"

#include "thread.h"
#include "threadlock.h"
#include "timefun.h"
#include "timer.h"

#include <math.h>

/*!If there is a main window up, we should always use that window as parent.
   Only if main window does not exist, use the provided parent. */

static uiParent* getTRParent( uiParent* p )
{
    uiParent* res = uiMainWin::activeWindow();
    if ( res )
        return res;

    return p;
}



uiTaskRunner::uiTaskRunner( uiParent* prnt, bool dispmsgonerr )
    : uiDialog(getTRParent(prnt),Setup(tr("Executing"),mNoHelpKey)
	.nrstatusflds( -1 )
	.oktext(uiStrings::sPause().appendPlainText("   "))
	.canceltext(uiStrings::sAbort()) )
    , task_(nullptr)
    , thread_(nullptr)
    , tim_(*new Timer("") )
    , execnm_("")
    , statelock_(true)
    , dispinfolock_(false)
    , uitaskrunnerthreadlock_(false)
    , dispmsgonerr_( dispmsgonerr )
{
    progbar_ = new uiProgressBar( this, "ProgressBar", 0, 0 );
    progbar_->setPrefWidthInChar( 50 );

    mAttachCB( tim_.tick, uiTaskRunner::timerTick );
    mAttachCB( postFinalize(), uiTaskRunner::onFinalize );

    statusBar()->addMsgFld( tr("Current activity"), Alignment::Left, 1 );
    statusBar()->addMsgFld( tr("Counted items"), Alignment::Right, 1 );
    statusBar()->addMsgFld( tr("Number done"), Alignment::Left, 1 );
    statusBar()->addMsgFld( tr("ETA"), Alignment::Right, 1 );

    setForceFinalize( true );
}


uiTaskRunner::~uiTaskRunner()
{
    detachAllNotifiers();

    if ( thread_ )
    {
	thread_->waitForFinish();
	deleteAndNullPtr( thread_ );
    }

    delete &tim_;
}


bool uiTaskRunner::execute( Task& t )
{
    if ( task_ )
	return (execres_ = t.execute());

    MouseCursorChanger mousecursor( MouseCursor::Arrow );

    task_ = &t;
    state_ = 1;
    prevtotalnr_ = prevnrdone_ = prevpercentage_ = -1;
    prevmessage_ = uiString::empty();
    resetETA( 0, Time::getMilliSeconds() );
    etapaused_ = false;
    if ( statusBar() )
	statusBar()->message( prevmessage_, 0 );
    prevnrdonetext_ = prevmessage_;
    execnm_ = task_->name();

    updateFields();
    return (execres_ = go());
}


void uiTaskRunner::onFinalize( CallBacker* )
{
    if ( uiButton::haveCommonPBIcons() )
    {
	button(OK)->setIcon( "pause" );
	button(CANCEL)->setIcon( "stop" );
    }

    tim_.start( 100, true );
    Threads::Locker lckr( uitaskrunnerthreadlock_ );
    BufferString nm( "Task: ", task_ ? task_->name() : "<none>" );
    thread_ = new Threads::Thread( mCB(this,uiTaskRunner,doWork), nm );
}


void uiTaskRunner::emitErrorMessage( const uiString& msg, bool wrn ) const
{
    if ( wrn )
	uiMSG().warning( msg );
    else
	uiMSG().error( msg );
}


void uiTaskRunner::doWork( CallBacker* )
{
    task_->enableWorkControl( true );
    bool res = task_->execute();

    Threads::Locker lckr( statelock_ );
    state_ = res ? 0 : -1;
}


void uiTaskRunner::updateFields()
{
    if ( !task_ )
	return;

    uiStatusBar& sb = *statusBar();

    Threads::Locker lckr( dispinfolock_ );
    const int totalnr = sCast( int, task_->totalNr()*task_->progressFactor() );
    const int nrdone = sCast( int, task_->nrDone()*task_->progressFactor() );
    const od_int64 newtime = Time::getMilliSeconds();
    const uiString nrdonetext = task_->uiNrDoneText();
    const uiString message = task_->uiMessage();

    if ( nrdone < 0 )
    {
	setCaption( toUiString(execnm_) );
	return;
    }

    if ( prevmessage_.getString() != message.getString() )
    {
	sb.message( message, 0 );
	prevmessage_ = message;
    }

    if ( prevnrdonetext_.getString() != nrdonetext.getString() )
    {
	sb.message( nrdonetext, 1 );
	prevnrdonetext_ = nrdonetext;
    }

    const bool nrdonechg = prevnrdone_ != nrdone;
    if ( nrdonechg )
    {
	prevnrdone_ = nrdone;
	uiString str = toUiString( nrdone );
	sb.message( str, 2 );
    }

    if ( totalnr > 0 )
    {
	if ( totalnr != prevtotalnr_ )
	{
	    progbar_->setTotalSteps( totalnr );
	    prevtotalnr_ = totalnr;
	}

	if ( nrdonechg )
	    progbar_->setProgress( nrdone );

	const float fpercentage = 100.f * ((float)nrdone) / totalnr;
	int percentage = (int)fpercentage;
	if ( percentage > 100 )
	    percentage = 100;

	if ( percentage!=prevpercentage_ )
	{
	    const uiString capt = tr("[%1%] %2").arg(percentage)
						.arg(toUiString(execnm_));
	    setCaption( capt );

	    prevpercentage_ = percentage;
	}

	if ( showeta_ )
	    updateETA( nrdone, totalnr, newtime );
    }
}


void uiTaskRunner::resetETA( int nrdone, od_int64 timestamp )
{
    lastetanrdone_ = nrdone>0 ? nrdone : 0;
    etarate_ = 0.;
    lastetasec_ = -1;
    prevtime_ = timestamp;
    if ( statusBar() )
	statusBar()->message( uiString::empty(), 3 );
}


void uiTaskRunner::updateETA( int nrdone, int totalnr, od_int64 timestamp )
{
    const Task::Control taskstate = task_->getState();
    if ( taskstate==Task::Pause )
    {
	etapaused_ = true;
	return;
    }

    if ( etapaused_ )
    {
	lastetanrdone_ = nrdone>0 ? nrdone : 0;
	prevtime_ = timestamp;
	etapaused_ = false;
    }

    if ( nrdone<lastetanrdone_ )
	resetETA( nrdone, timestamp );

    if ( nrdone<=lastetanrdone_ || nrdone<=0 || totalnr<=0 )
	return;

    const od_int64 tdiff = timestamp - prevtime_;
    if ( tdiff<1000 )
	return;

    const double inst = sCast(double,nrdone-lastetanrdone_) /
			sCast(double,tdiff);
    etarate_ = etarate_>0. ? 0.3*inst + 0.7*etarate_ : inst;
    lastetanrdone_ = nrdone;
    prevtime_ = timestamp;

    if ( etarate_<=0. )
	return;

    const int todo = totalnr>nrdone ? totalnr-nrdone : 0;
    const od_int64 etasec = mNINT64( sCast(double,todo) / etarate_ / 1000. );
    if ( etasec==lastetasec_ )
	return;

    const BufferString eta = Time::getTimeDiffString( etasec, 2 );
    statusBar()->message( toUiString(eta), 3 );
    lastetasec_ = etasec;
}


bool uiTaskRunner::acceptOK( CallBacker* )
{
    Threads::Locker lckr( uitaskrunnerthreadlock_ );
    if ( !task_ )
	return false;

    Task::Control state = task_->getState();
    lckr.unlockNow();

    if ( state==Task::Pause )
    {
	task_->controlWork( Task::Run );
	setOkText(uiStrings::sPause() );
	button(OK)->setIcon( "pause" );
    }
    else if ( state==Task::Run )
    {
	task_->controlWork( Task::Pause );
	setOkText(uiStrings::sResume() );
	button(OK)->setIcon( "resume" );
    }

    return false;
}


void uiTaskRunner::timerTick( CallBacker* )
{
    Threads::Locker stlckr( statelock_ );
    const int state = state_;
    stlckr.unlockNow();

    if ( state<1 )
    {
	uiString message;
	uiRetVal errdetails;

	Threads::Locker trlckr( uitaskrunnerthreadlock_,
				Threads::Locker::DontWaitForLock );
	if ( trlckr.isLocked() )
	{
	    if ( task_ )
		errdetails = task_->errorWithDetails();
	    message = finalizeTask();
	    trlckr.unlockNow();
	}

	if ( state<0 )
	{
	    errdetails_ = errdetails;
	    if ( dispmsgonerr_ )
		uiMSG().error( errdetails_ );
	}

	done( state<0 ? uiDialog::Rejected : uiDialog::Accepted );
	return;
    }

    updateFields();
    tim_.start( 250, true );
}


uiString uiTaskRunner::finalizeTask()
{
    uiString message;
    if ( thread_ )
    {
	thread_->waitForFinish();
	delete thread_;
	thread_ = 0;
    }

    if ( task_ )
	message = task_->uiMessage();
    task_ = 0;

    return message;
}


bool uiTaskRunner::rejectOK( CallBacker* )
{
    Threads::Locker lckr( uitaskrunnerthreadlock_ );
    if ( task_ )
	task_->controlWork( Task::Stop );
    finalizeTask();
    lckr.unlockNow();

    state_ = (int)Task::Stop;
    execres_ = false;
    return true;
}


void uiTaskRunner::showETA( bool yn )
{
    showeta_ = yn;
}
