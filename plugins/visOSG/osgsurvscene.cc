/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgsurvscene.h"


namespace visSurvey
{

OSGScene::OSGScene()
    : visBase::Scene(visBase::sKeyOSGBackend())
    , Scene(visBase::sKeyOSGBackend())
    , visBase::OSGScene()
{
}


OSGScene::~OSGScene()
{
}

} // namespace visSurvey
