/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivsgwindowhandler.h"

#include "uivsgwindow.h"

#include "vsggeotrackball.h"

#include <QGuiApplication>

#include <vsg/ui/KeyEvent.h>
#include <vsg/ui/PointerEvent.h>

uiVSGWindowHandler::uiVSGWindowHandler( dGBVSGWindow* window )
    : viewModeToggled(this)
    , pageUpDown(this)
    , window_(window)
{}


uiVSGWindowHandler::~uiVSGWindowHandler()
{
    detachAllNotifiers();
}


void uiVSGWindowHandler::setTrackball( vsgGeo::Trackball* trackball )
{
    trackball_ = trackball;
}


void uiVSGWindowHandler::setScene( visBase::Scene* scene )
{
    scene_ = scene;
}


void uiVSGWindowHandler::setViewMode( bool yn )
{
    viewmode_ = yn;
    syncCursor();
    syncPointerPolicy();
}


void uiVSGWindowHandler::syncCursor()
{
    const bool ctrl = QGuiApplication::queryKeyboardModifiers() &
		      Qt::ControlModifier;
    MouseCursor::Shape shape = MouseCursor::Arrow;
    if ( viewmode_ )
	shape = MouseCursor::PointingHand;
    else if ( ctrl )
	shape = MouseCursor::Cross;

    if ( window_ )
	window_->setCursor( shape );
}


void uiVSGWindowHandler::syncPointerPolicy()
{
    const bool ctrl = QGuiApplication::queryKeyboardModifiers() &
		      Qt::ControlModifier;
    int mask = int(vsg::BUTTON_MASK_2) | int(vsg::BUTTON_MASK_3);
    if ( viewmode_ )
	mask |= int(vsg::BUTTON_MASK_1);

    if ( trackball_ )
    {
	trackball_->enableDragging( vsg::ButtonMask(mask) );
	trackball_->setLeftButtonPans( viewmode_ && ctrl );
    }
}


void uiVSGWindowHandler::refresh()
{
    syncCursor();
    syncPointerPolicy();
}


void uiVSGWindowHandler::apply( vsg::ButtonPressEvent& )
{
    refresh();
}


void uiVSGWindowHandler::apply( vsg::ButtonReleaseEvent& )
{
    refresh();
}


void uiVSGWindowHandler::apply( vsg::MoveEvent& )
{
    refresh();
}


void uiVSGWindowHandler::apply( vsg::KeyPressEvent& ev )
{
    refresh();
    if ( ev.keyBase==vsg::KEY_Escape && ev.repeatCount==0 )
    {
	setViewMode( !viewmode_ );
	viewModeToggled.trigger();
	ev.handled = true;
    }
    else if ( ev.keyBase==vsg::KEY_Page_Up ||
	      ev.keyBase==vsg::KEY_Page_Down )
    {
	pageUpDown.trigger( ev.keyBase==vsg::KEY_Page_Up );
	ev.handled = true;
    }
}


void uiVSGWindowHandler::apply( vsg::KeyReleaseEvent& )
{
    refresh();
}
