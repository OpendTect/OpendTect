#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"
#include "vsgdatagroup.h"
#include "vissurvscene.h"


namespace visSurvey
{

/*!\brief visSurvey::Scene for the VSG backend. Created by
    Scene::create( sKeyVSGBackend() ). */

mExpClass(visVSG) VSGScene : public Scene
			   , public visBase::VSGScene
{
public:
			mDefaultFactoryInstantiation( Scene, VSGScene,
				visBase::sKeyVSGBackend(),
				::toUiString("VSG") )

    void		createTopBotImage(bool istop) override;
    bool		serialize(const char* filename,
				  bool binary=false) override;
    const char*		serializeExtension() const override { return "vsgt"; }

protected:
			VSGScene();
			~VSGScene();
};

} // namespace visSurvey
