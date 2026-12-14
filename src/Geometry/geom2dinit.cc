/*+
________________________________________________________________________

 Copyright:	(C) 1995-2024 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "geom2dinit.h"

#include "genc.h"
#include "geom2dintersections.h"
#include "odruncontext.h"
#include "survgeom.h"
#include "survinfo.h"
#include "thread.h"
#include "threadwork.h"


namespace
{

struct Geom2DLoadState
{
    Threads::ConditionVar	cond_;
    Geom2DLoadStatus		status_ = Geom2DLoadStatus::NotStarted;
    BufferString			errmsg_;
};

Geom2DLoadState& geom2DLoadState()
{
    static Geom2DLoadState state;
    return state;
}

void beginGeom2DLoad()
{
    auto& state = geom2DLoadState();
    state.cond_.lock();
    state.status_ = Geom2DLoadStatus::Loading;
    state.errmsg_.setEmpty();
    state.cond_.unLock();
}

void finishGeom2DLoad( Geom2DLoadStatus status, const char* msg="" )
{
    auto& state = geom2DLoadState();
    state.cond_.lock();
    if ( state.status_ == Geom2DLoadStatus::Loading )
    {
	state.status_ = status;
	state.errmsg_ = msg;
    }
    state.cond_.signal( true );
    state.cond_.unLock();
}

bool geom2DLoadInProgress()
{
    auto& state = geom2DLoadState();
    state.cond_.lock();
    const bool inprogress = state.status_ == Geom2DLoadStatus::Loading;
    state.cond_.unLock();
    return inprogress;
}

} // anonymous namespace


mGlobal(Geometry) Geom2DLoadStatus geom2DLoadStatus()
{
    auto& state = geom2DLoadState();
    state.cond_.lock();
    const Geom2DLoadStatus status = state.status_;
    state.cond_.unLock();
    return status;
}


mGlobal(Geometry) bool waitForGeom2DLoadReady()
{
    auto& state = geom2DLoadState();
    state.cond_.lock();
    if ( state.status_ == Geom2DLoadStatus::NotStarted && !IsExiting() )
    {
	state.cond_.unLock();
	Geom2DInit::Start();
	state.cond_.lock();
    }

    while ( state.status_ == Geom2DLoadStatus::Loading && !IsExiting() )
	state.cond_.wait( 500 );

    const bool ready = state.status_ == Geom2DLoadStatus::Ready;
    state.cond_.unLock();
    return ready;
}


mGlobal(Geometry) BufferString geom2DLoadErrMsg()
{
    auto& state = geom2DLoadState();
    state.cond_.lock();
    const Geom2DLoadStatus status = state.status_;
    const BufferString errmsg = state.errmsg_;
    state.cond_.unLock();

    switch ( status )
    {
    case Geom2DLoadStatus::Ready :
	return BufferString::empty();

    case Geom2DLoadStatus::NotStarted :
	return "2D geometry loading has not been started.";

    case Geom2DLoadStatus::Loading :
	return "2D geometry loading is in progress.";

    case Geom2DLoadStatus::Failed :
	break;
    }

    return errmsg.isEmpty() ? BufferString( "2D geometry data could not be "
					    "loaded." )
			    : errmsg;
}


Geom2DInit::Geom2DInit()
    : queueid_(Threads::WorkManager::twm().addQueue(
			Threads::WorkManager::SingleThread,"Geom2DInit"))
    , lock_(false)
{
    mAttachCB( SurveyInfo::rootDirChanged(), Geom2DInit::rootDirChangedCB );
    mAttachCB( Survey::GM().closing, Geom2DInit::closeQueueCB );
}


void Geom2DInit::start()
{
    continue_ = true;
    Survey::GMAdmin().ensureSIPresent();
    Threads::Locker locker( lock_ );
    auto& twm = Threads::WorkManager::twm();
    if ( queueid_ >= 0 )
	twm.emptyQueue( queueid_, true );

    beginGeom2DLoad();
    if ( queueid_ < 0 )
    {
	finishGeom2DLoad( Geom2DLoadStatus::Failed,
			  "Cannot start the 2D geometry loader." );
	return;
    }

    const CallBack cb = mCB(this,Geom2DInit,readGeomCB);
    CallBack cbdone = mCB(this,Geom2DInit,geomReadyCB);
    twm.addWork( Threads::Work(cb), &cbdone, queueid_, false, false, true );
}


Geom2DInit::~Geom2DInit()
{
    detachAllNotifiers();
    finishGeom2DLoad( Geom2DLoadStatus::Failed,
		      "2D geometry loading was aborted." );
}


Geom2DInit& Geom2DInit::instance()
{
    geom2DLoadState();
    static PtrMan<Geom2DInit> mgr = new Geom2DInit;
    return *mgr;
}


void Geom2DInit::readGeomCB( CallBacker* )
{
    if ( !Survey::GMAdmin().fillGeometries( nullptr ) )
	finishGeom2DLoad( Geom2DLoadStatus::Failed,
			  "Cannot read the 2D geometries from the survey." );
}


void Geom2DInit::geomReadyCB( CallBacker* retcb )
{
    auto& twm = Threads::WorkManager::twm();
    const bool res = twm.getWorkExitStatus( retcb );
    if ( !res || queueid_ < 0 || !continue_ ||
	 !twm.isQueuePresent(queueid_) ||
	  twm.isQueueClosing(queueid_) ||
	  !geom2DLoadInProgress() )
    {
	finishGeom2DLoad( Geom2DLoadStatus::Failed,
			  "2D geometry loading was aborted." );
	return;
    }

    const CallBack cb = mCB(this,Geom2DInit,computeBendpointsCB);
    CallBack cbdone = mCB(this,Geom2DInit,bendPointsReadyCB);
    twm.addWork( Threads::Work(cb), &cbdone, queueid_, false, false, true );
}


void Geom2DInit::bendPointsReadyCB( CallBacker* retcb )
{
    auto& twm = Threads::WorkManager::twm();
    const bool res = twm.getWorkExitStatus( retcb );
    if ( !res || queueid_ < 0 || !continue_ ||
	 !twm.isQueuePresent(queueid_) ||
	  twm.isQueueClosing(queueid_) ||
	  !geom2DLoadInProgress() )
    {
	finishGeom2DLoad( Geom2DLoadStatus::Failed,
			  "2D geometry loading was aborted." );
	return;
    }

    const CallBack cb = mCB(this,Geom2DInit,computeIntersectionsCB);
    twm.addWork( Threads::Work(cb), nullptr, queueid_, false, false, true );
}


void Geom2DInit::computeBendpointsCB( CallBacker* )
{
    auto& l2dim = Line2DIntersectionManager::instanceAdmin();
    l2dim.computeBendpoints();
}


void Geom2DInit::computeIntersectionsCB( CallBacker* )
{
    auto& l2dim = Line2DIntersectionManager::instanceAdmin();
    l2dim.compute();
    finishGeom2DLoad( Geom2DLoadStatus::Ready );
}


void Geom2DInit::rootDirChangedCB( CallBacker* )
{
    Threads::Locker locker( lock_ );
    continue_ = false;
}


void Geom2DInit::closeQueueCB( CallBacker* )
{
    Threads::Locker locker( lock_ );
    const int queueid = queueid_;
    queueid_ = -1;
    if ( queueid >= 0 )
	Threads::WorkManager::twm().removeQueue( queueid, true );

    finishGeom2DLoad( Geom2DLoadStatus::Failed,
		      "2D geometry loading was aborted." );
}


void Geom2DInit::Start()
{
    instance().start();
}
