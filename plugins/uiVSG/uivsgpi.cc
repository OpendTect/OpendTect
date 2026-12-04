/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivsgmod.h"
#include "odplugin.h"

#include "keyenum.h"
#include "thread.h"

#include "uivisbackend.h"
#include "visbackend.h"
#include "vsgdataobject.h"
#include "visvsgevent.h"
#include "visvsgdata.h"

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


extern "C" ui3DViewerBase* createVSGViewer( uiParent*, const char* );

static ui3DViewerBase* createVSGViewerObj( uiParent* parent, const char* nm )
{
    return createVSGViewer( parent, nm );
}


void inituiVSGClasses()
{
    mIfNotFirstTime( return );

    visBase::VSGDataObject::setVisualizationThread( Threads::currentThread() );
    ODVsg::DataObject::setVisualizationThread( Threads::currentThread() );
    ODVsg::EventCatcher::setModifierQuery( keyboardModifiers );
    uiVisBase::registerViewerCreator( visBase::sKeyVSGBackend(),
				      createVSGViewerObj );
}


mDefODPluginInfo(uiVSG)
{
    static PluginInfo retpi( "VulkanSceneGraph viewer",
			     "3D viewer implementation (VSG)" );
    return &retpi;
}


mDefODInitPlugin(uiVSG)
{
    inituiVSGClasses();
    return nullptr;
}
