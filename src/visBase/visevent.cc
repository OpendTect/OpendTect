/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visevent.h"
#include "iopar.h"
#include "mouseevent.h"
#include "stringview.h"
#include "timer.h"
#include "visdataman.h"

mImplFactory( visBase::EventCatcher, visBase::EventCatcher::factory )

namespace visBase
{

RefMan<EventCatcher> EventCatcher::create( const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<EventCatcher>( dynamic_cast<EventCatcher*>(created) );
}


DataObject* EventCatcher::createInternal( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<EventCatcher> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* EventCatcher::getStaticClassName()
{
    return "visBase::EventCatcher";
}


const char* EventCatcher::getClassName() const
{
    return getStaticClassName();
}


const char* EventCatcher::sFactoryKeyword()
{
    return getStaticClassName();
}


void EventCatcher::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


EventCatcher::EventCatcher( const char* backendkey )
    : DataObject( backendkey )
    , eventhappened( this )
    , nothandled( this )
    , eventreleasetimer_( new Timer() )
{
    mAttachVisCB( eventreleasetimer_->tick, EventCatcher::releaseEventsCB );
}


EventCatcher::~EventCatcher()
{
    delete eventreleasetimer_;
}


const char* EventCatcher::eventtypestr()  { return "EventType"; }
//const char EventInfo::leftMouseButton() { return 0; }
//const char EventInfo::middleMouseButton() { return 1; }
//const char EventInfo::rightMouseButton() { return 2; }


EventInfo::EventInfo()
{}


EventInfo::EventInfo( const EventInfo& oth )
{
    *this = oth;
}


EventInfo::~EventInfo()
{
    delete tabletinfo_;
}


EventInfo& EventInfo::operator=( const EventInfo& oth )
{
    if ( &oth == this )
	return *this;

    type = oth.type;
    buttonstate_ = oth.buttonstate_;
    mouseline = oth.mouseline;
    pressed = oth.pressed;
    dragging = oth.dragging;
    pickedobjids = oth.pickedobjids;
    displaypickedpos = oth.displaypickedpos;
    localpickedpos = oth.localpickedpos;
    worldpickedpos = oth.worldpickedpos;
    pickdepth = oth.pickdepth;
    key_ = oth.key_;
    mousepos = oth.mousepos;

    setTabletInfo( oth.tabletinfo_ );
    return *this;
}


void EventInfo::setTabletInfo( const TabletInfo* newtabinf )
{
    if ( newtabinf == tabletinfo_ )
	return;

    deleteAndNullPtr( tabletinfo_ );
    if ( newtabinf )
	tabletinfo_ = new TabletInfo( *newtabinf );
}


// solution for osg: Ctrl + a-z

void EventCatcher::setEventType( EventType type )
{
    type_ = type;
}

void EventCatcher::releaseEventsPostOsg( bool yn )
{
    eventreleasepostosg_ = yn;
}


void EventCatcher::setUtm2Display( ObjectSet<Transformation>& nt )
{
    utm2display_ = nt;
}


bool EventCatcher::isHandled() const
{
    if ( rehandling_ ) return rehandled_;

    return ishandled_;
}


void EventCatcher::setHandled()
{
    if ( rehandling_ ) { rehandled_ = true; return; }

    ishandled_ = true;
}


void EventCatcher::reHandle( const EventInfo& eventinfo )
{
    rehandling_ = true;
    rehandled_ = false;
    eventhappened.trigger( eventinfo, this );
    rehandled_ = true;
    rehandling_ = false;
}


void EventCatcher::releaseEventsCB( CallBacker* )
{
    if ( isreleasing_ )
	return;

    isreleasing_ = true;
    while ( true )
    {
	Threads::Locker locker( eventqueuelock_ );
	if ( eventqueue_.isEmpty() )
	    break;

	const EventInfo* curevent = eventqueue_.removeSingle( 0 );
	locker.unlockNow();

	ishandled_ = false;

	if ( type_==Any || type_==curevent->type )
	    eventhappened.trigger( *curevent, this );

	if ( !ishandled_ )
	    nothandled.trigger( *curevent, this );

	delete curevent;
    }
    isreleasing_ = false;
}

} // namespace visBase
