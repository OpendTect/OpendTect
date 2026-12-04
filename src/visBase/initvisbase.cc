/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "moddepmgr.h"

#include "visbackend.h"
#include "viscamera.h"
#include "visevent.h"
#include "visscene.h"
#include "vistransform.h"


mDefModInitFn(visBase)
{
    mIfNotFirstTime( return );

    visBase::Camera::initClass();
    visBase::DataObjectGroup::initClass();
    visBase::EventCatcher::initClass();
    visBase::Scene::initClass();
    visBase::Transformation::initClass();

    //Keep below the factory initializations
    visBase::loadPresentPlugin( "visOSG" );
    visBase::loadPresentPlugin( "visVSG" );
}
