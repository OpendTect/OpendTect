/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivisbasemod.h"

#include "moddepmgr.h"

#include "visbackend.h"


mDefModInitFn(uiVisBase)
{
    mIfNotFirstTime( return );

    visBase::loadPresentPlugin( "uiOSG" );
    visBase::loadPresentPlugin( "uiVSG" );
}
