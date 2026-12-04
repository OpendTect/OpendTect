#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiosgmod.h"

#include "uivisbaseutil.h"

class NotifierAccess;

namespace OD
{
    mGlobal(uiOSG) bool osgViewerUsesQOpenGL();
    mGlobal(uiOSG) void provideOSGTimerCallbacks(const NotifierAccess&,
						 const NotifierAccess&);
} // namespace OD
