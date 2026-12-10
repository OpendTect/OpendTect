/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "moddepmgr.h"
#include "uivismod.h"

//#include "uivisemobj.h"	// Horizon

mDefModInitFn(uiVis)
{
    mIfNotFirstTime( return );

    // uiHorizonSettings::initClass();	// Horizon
}
