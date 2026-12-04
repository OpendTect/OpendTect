#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "commondefs.h"

namespace visBase
{

/* Backend keyword for a scene-graph implementation. "OSG" and "VSG" are the
   keys. An empty key at scene creation selects the process default. Every
   object created for that scene is then given the scene's key. */

mGlobal(visBase) const char*	sKeyOSGBackend();
mGlobal(visBase) const char*	sKeyVSGBackend();
mGlobal(visBase) const char*	defaultBackendKey();
mGlobal(visBase) void		setDefaultBackendKey(const char*);
mGlobal(visBase) const char*	backendKeyOrDefault(const char*);
mGlobal(visBase) bool		isOSGBackend(const char*);
mGlobal(visBase) bool		isVSGBackend(const char*);

/* A backend is known once its implementation plugin has registered it. */
mGlobal(visBase) void		registerBackend(const char*);
mGlobal(visBase) bool		hasBackend(const char*);

/* Load modnm from GetLibPlfDir() when that library exists. No ALO file. */
mGlobal(visBase) bool		loadPresentPlugin(const char* modnm);

} // namespace visBase
