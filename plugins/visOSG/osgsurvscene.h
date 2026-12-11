#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"
#include "osgscene.h"
#include "vissurvscene.h"


namespace visSurvey
{

/*!\brief visSurvey::Scene for the OSG backend. Created by
    Scene::create( sKeyOSGBackend() ). */

// Composition: visBase::OSGScene comes first, so its OSG nodes exist before
// Scene's constructor runs setup() and attaches its objects.
mExpClass(visOSG) OSGScene : public visBase::OSGScene
			   , public Scene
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
