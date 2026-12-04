#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"
#include "osgdatagroup.h"
#include "vissurvscene.h"


namespace visSurvey
{

/*!\brief visSurvey::Scene for the OSG backend. Created by
    Scene::create( sKeyOSGBackend() ). */

mExpClass(visOSG) OSGScene : public Scene
			   , public visBase::OSGScene
{
public:
			mDefaultFactoryInstantiation( Scene, OSGScene,
				visBase::sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGScene();
			~OSGScene();
};

} // namespace visSurvey
