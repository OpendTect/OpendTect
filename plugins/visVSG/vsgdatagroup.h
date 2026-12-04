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
#include "visdatagroup.h"
#include "visscene.h"

#include <vsg/nodes/Group.h>


namespace visBase
{

/*!\brief VSG half of a group. Shared by the Scene and Transformation
    implementations. Not a factory product of its own. */

mExpClass(visVSG) VSGDataObjectGroup : public virtual DataObjectGroup
				     , public VSGDataObject
{
public:

    void		setPixelDensity(float) override;

protected:
			VSGDataObjectGroup(const char* backendkey);
			~VSGDataObjectGroup();

    void		setGroup(vsg::Group*);
    void		attachNode(DataObject*) override;
    void		insertNode(int,DataObject*) override;
    void		detachNode(DataObject*) override;

    vsg::Group*		vsggroup_ = nullptr;
};


/*!\brief VSG scene-graph scene. The root is this object's group.
    Survey annotation, the UTM chain and Z stretch stay on visSurvey::Scene. */

mExpClass(visVSG) VSGScene : public virtual Scene
			   , public VSGDataObjectGroup
{
public:
			mDefaultFactoryInstantiation( Scene, VSGScene,
				sKeyVSGBackend(), ::toUiString("VSG") )

    void		setName(const char*) override;

    vsg::Group*		sceneRoot()		{ return vsggroup_; }
    const vsg::Group*	sceneRoot() const	{ return vsggroup_; }

protected:
			VSGScene();
			~VSGScene();
};

} // namespace visBase
