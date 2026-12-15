/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "odplugin.h"
#include "legal.h"
#include "vsgcamera.h"
#include "vsgscene.h"
#include "vsgsurvscene.h"
#include "vsgmaterial.h"
#include "vsgnodebundle.h"
#include "visvsgscenecoltab.h"
#include "visvsgtopbotimage.h"
#include "vsgtransformation.h"

static uiString* vsgLegalText()
{
    auto* res = new uiString;
    return res;
}


mDefODPluginEarlyLoad(visVSG)
mDefODPluginInfo(visVSG)
{
    static PluginInfo retpi( "VulkanSceneGraph visuals",
			     "Scene-graph implementation (VSG)" );
    return &retpi;
}


mDefODInitPlugin(visVSG)
{
    visBase::registerBackend( visBase::sKeyVSGBackend() );
    visBase::VSGNodeBundle::initClass();
    visBase::VSGScene::initClass();
    visSurvey::VSGScene::initClass();
    visBase::VSGCamera::initClass();
    visBase::VSGTransformation::initClass();
    visBase::VSGMaterial::initClass();
    ODVsg::SceneColTab::initClass();
    ODVsg::TopBotImage::initClass();

    //ODVsg::initStdClasses();
    legalInformation().addCreator( vsgLegalText, "VulkanSceneGraph" );
    return nullptr;
}
