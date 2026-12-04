/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "odplugin.h"

#include "iopar.h"
#include "moddepmgr.h"
#include "objectset.h"

#include "ui3dviewer.h"
#include "uiglinfo.h"
#include "uimain.h"
#include "uiprintscenedlg.h"
#include "uiosgfont.h"
#include "uiosgutil.h"
#include "uivisbackend.h"

#include "visbackend.h"
#include "visdata.h"


static ui3DViewerBase* createOSGViewer( uiParent* parent, const char* nm )
{
    return new ui3DViewer( parent, true, nm ? nm : "ui3DViewer" );
}


static void showOSGPrintScene( uiParent* parent,
			       ObjectSet<ui3DViewerBase>& bases )
{
    ObjectSet<ui3DViewer> viewers;
    for ( int idx=0; idx<bases.size(); idx++ )
    {
	mDynamicCastGet(ui3DViewer*,vwr,bases[idx])
	if ( vwr )
	    viewers += vwr;
    }

    if ( viewers.isEmpty() )
	return;

    uiPrintSceneDlg dlg( parent, viewers );
    dlg.go();
}


static bool grabOSGViewerImage( ui3DViewerBase& viewer, const char* fnm )
{
    mDynamicCastGet(ui3DViewer*,osgviewer,&viewer)
    if ( !osgviewer || !fnm )
	return false;

    ui3DViewer2Image image( *osgviewer, fnm );
    return image.create();
}


static void showOSGGLInfo( bool addwarnings, IOPar* graphicspar,
			   const char* dontshowagainkey )
{
    uiGLI().createAndShowMessage( addwarnings, graphicspar, dontshowagainkey );
}


void inituiOSGClasses()
{
    mIfNotFirstTime( return );

    OD::ModDeps().ensureLoaded( "visSurvey" );
    uiOsgFontCreator::initClass();
    visBase::DataObject::setDefaultPixelDensity( uiMain::getMinDPI() );
    uiVisBase::registerViewerCreator( visBase::sKeyOSGBackend(),
				      createOSGViewer );
    uiVisBase::registerPrintSceneDlg( showOSGPrintScene );
    uiVisBase::registerGLInfo( showOSGGLInfo );
    uiVisBase::registerGrabImage( grabOSGViewerImage );
    OD::setUseQOpenGLFn( OD::osgViewerUsesQOpenGL );
    OD::setOSGTimerCallbacksFn( OD::provideOSGTimerCallbacks );
}


mDefODPluginInfo(uiOSG)
{
    static PluginInfo retpi( "OpenSceneGraph viewer",
			     "3D viewer implementation (OSG)" );
    return &retpi;
}


mDefODInitPlugin(uiOSG)
{
    inituiOSGClasses();
    return nullptr;
}
