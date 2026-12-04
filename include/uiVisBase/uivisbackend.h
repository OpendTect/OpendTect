#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivisbasemod.h"

#include "objectset.h"

class IOPar;
class uiParent;
class ui3DViewerBase;

namespace uiVisBase
{

using ViewerCreator = ui3DViewerBase* (*)(uiParent*,const char* nm);
mGlobal(uiVisBase) void registerViewerCreator(const char* backendkey,
					      ViewerCreator);
mGlobal(uiVisBase) bool hasViewer(const char* backendkey);
mGlobal(uiVisBase) ui3DViewerBase* createViewer(uiParent*,
						const char* backendkey,
						const char* nm);

using PrintSceneFn = void (*)(uiParent*,ObjectSet<ui3DViewerBase>&);
mGlobal(uiVisBase) void registerPrintSceneDlg(PrintSceneFn);
mGlobal(uiVisBase) void showPrintSceneDlg(uiParent*,
					  ObjectSet<ui3DViewerBase>&);

using GLInfoFn = void (*)(bool,IOPar*,const char*);
mGlobal(uiVisBase) void registerGLInfo(GLInfoFn);
mGlobal(uiVisBase) void showGLInfo(bool addwarnings,IOPar*,
				   const char* dontshowagainkey);

using GrabImageFn = bool (*)(ui3DViewerBase&,const char* fnm);
mGlobal(uiVisBase) void registerGrabImage(GrabImageFn);
mGlobal(uiVisBase) bool grabViewerImage(ui3DViewerBase&,const char* fnm);

} // namespace uiVisBase
