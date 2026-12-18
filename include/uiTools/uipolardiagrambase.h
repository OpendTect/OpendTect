#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitoolsmod.h"

class NotifierAccess;
class uiObject;

/*!\brief Base class for polar diagrams setting an azimuth and a dip */

mExpClass(uiTools) uiPolarDiagramBase
{
public:
    virtual			~uiPolarDiagramBase();

    virtual void		setValues(float azimuth,float dip) = 0;
				//<! Angles in user degrees
    virtual void		getValues(float* azimuth,float* dip) const = 0;
    virtual uiObject*		uiobj() = 0;
    virtual const NotifierAccess& valueChangedNotifier() = 0;

protected:
				uiPolarDiagramBase();
};
