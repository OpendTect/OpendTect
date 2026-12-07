#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "visbackend.h"
#include "visscene.h"

namespace vsg { class Group; }


namespace visBase
{

/*!\brief VSG scene-graph scene. The root is this object's group.
    Survey annotation, the UTM chain and Z stretch stay on visSurvey::Scene. */

mExpClass(visVSG) VSGScene : public virtual Scene
{
public:
			mDefaultFactoryInstantiation( Scene, VSGScene,
				sKeyVSGBackend(), ::toUiString("VSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

    vsg::Group*		sceneRoot()		{ return root_; }
    const vsg::Group*	sceneRoot() const	{ return root_; }

protected:
			VSGScene();
			~VSGScene();

    vsg::Group*		root_ = nullptr;
};

} // namespace visBase
