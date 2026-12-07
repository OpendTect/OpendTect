#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "vsgdataobject.h"
#include "visbackend.h"
#include "viscamera.h"


namespace visBase
{

mExpClass(visVSG) VSGCamera : public Camera, public VSGDataObject
{
public:
			mDefaultFactoryInstantiation( Camera,
				VSGCamera, sKeyVSGBackend(),
				::toUiString("VSG") )

protected:
			VSGCamera();
			~VSGCamera();
};

} // namespace visBase
