/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiosgmod.h"
#include "moddepmgr.h"

void inituiOSGClasses();

mDefModInitFn(uiOSG)
{
    inituiOSGClasses();
}
