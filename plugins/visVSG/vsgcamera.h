#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "vsgnodebundle.h"
#include "visbackend.h"
#include "viscamera.h"


namespace visBase
{

mExpClass(visVSG) VSGCamera : public Camera
{
public:
			mDefaultFactoryInstantiation( Camera,
				VSGCamera, sKeyVSGBackend(),
				::toUiString("VSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

protected:
			VSGCamera();
			~VSGCamera();
};

} // namespace visBase
