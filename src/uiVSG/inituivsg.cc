/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________


-*/

#include "uivsgmod.h"

#include "keyenum.h"
#include "moddepmgr.h"
#include "thread.h"
#include "visvsgdata.h"
#include "visvsgevent.h"

#include <QGuiApplication>


static OD::ButtonState keyboardModifiers()
{
    const Qt::KeyboardModifiers mods =
				QGuiApplication::queryKeyboardModifiers();
    int state = 0;
    if ( mods & Qt::ShiftModifier )
	state |= int(OD::ShiftButton);
    if ( mods & Qt::ControlModifier )
	state |= int(OD::ControlButton);
    if ( mods & Qt::AltModifier )
	state |= int(OD::AltButton);

    return OD::ButtonState( state );
}


mDefModInitFn(uiVSG)
{
    mIfNotFirstTime( return );
    ODVsg::DataObject::setVisualizationThread( Threads::currentThread() );
    ODVsg::EventCatcher::setModifierQuery( keyboardModifiers );
}
