#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 View-mode half of the VSG window. Counterpart of the view-mode part
 of OD3DViewer: Esc, the cursor, which mouse buttons may move the
 camera, and whether the scene is actively pickable. In view mode,
 Ctrl+left pans like the middle button and does not pick.

-*/

#include "uivsgmod.h"
#include "callback.h"

#include <vsg/core/Inherit.h>

class dGBVSGWindow;
namespace visBase { class Scene; }
namespace vsgGeo { class Trackball; }

mExpClass(uiVSG) uiVSGWindowHandler
			: public vsg::Inherit<vsg::Visitor,uiVSGWindowHandler>
			, public CallBacker
{
public:
				uiVSGWindowHandler(dGBVSGWindow*);
				~uiVSGWindowHandler();

    void			setTrackball(vsgGeo::Trackball*);
    void			setScene(visBase::Scene*);

    void			setViewMode(bool yn);
				/*!<True: left button orbits, Ctrl+left pans.
				    False: left button picks and drags. */
    bool			isViewMode() const	{ return viewmode_; }
    void			syncCursor();
    void			syncPointerPolicy();

    void			apply(vsg::ButtonPressEvent&) override;
    void			apply(vsg::ButtonReleaseEvent&) override;
    void			apply(vsg::MoveEvent&) override;
    void			apply(vsg::KeyPressEvent&) override;
    void			apply(vsg::KeyReleaseEvent&) override;

    Notifier<uiVSGWindowHandler>	viewModeToggled;
				//!< Triggered after Esc toggled the view mode
    CNotifier<uiVSGWindowHandler,bool> pageUpDown;
				//!< Passes true for Page Up

private:

    void			refresh();

    bool				viewmode_ = true;
    dGBVSGWindow*			window_ = nullptr;
    vsg::ref_ptr<vsgGeo::Trackball>	trackball_;
    visBase::Scene*		scene_ = nullptr;
};
