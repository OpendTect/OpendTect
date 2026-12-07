#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "visbackend.h"
#include "visscene.h"

namespace osg { class Group; }


namespace visBase
{

/*!\brief OSG scene-graph scene. Owns the root group that used to sit on
    visBase::Scene. */

mExpClass(visOSG) OSGScene : public virtual Scene
{
public:
			mDefaultFactoryInstantiation( Scene, OSGScene,
				sKeyOSGBackend(), ::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

    void		setCameraAmbientLight(float) override;
    float		getCameraAmbientLight() const override;
    void		setCameraLightIntensity(float) override;
    float		getCameraLightIntensity() const override;

    osg::Group*		sceneRoot()		{ return osgsceneroot_; }
    const osg::Group*	sceneRoot() const	{ return osgsceneroot_; }

protected:
			OSGScene();
			~OSGScene();

    osg::Group*		osgsceneroot_ = nullptr;
};

} // namespace visBase
