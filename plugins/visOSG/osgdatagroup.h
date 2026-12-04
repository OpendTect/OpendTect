#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"
#include "osgdataobject.h"
#include "visbackend.h"
#include "visdatagroup.h"
#include "visscene.h"

#include <osg/Group>


namespace visBase
{

/*!\brief OSG half of a group. Shared by the Scene and Transformation
    implementations. Not a factory product of its own. */

mExpClass(visOSG) OSGDataObjectGroup : public virtual DataObjectGroup
				     , public OSGDataObject
{
public:

    void		setPixelDensity(float) override;

protected:
			OSGDataObjectGroup(const char* backendkey);
			~OSGDataObjectGroup();

    void		setGroup(osg::Group*);
    void		attachNode(DataObject*) override;
    void		insertNode(int,DataObject*) override;
    void		detachNode(DataObject*) override;

    osg::Group*		osggroup_ = nullptr;
};


/*!rief Plain OSG group, made by DataObjectGroup::create("OSG"). */

mExpClass(visOSG) OSGGroup : public OSGDataObjectGroup
{
public:
			mDefaultFactoryInstantiation( DataObjectGroup, OSGGroup,
				sKeyOSGBackend(), ::toUiString("OSG") )

protected:
			OSGGroup();
			~OSGGroup();
};


/*!\brief OSG scene-graph scene. Owns the root group that used to sit on
    visBase::Scene. */

mExpClass(visOSG) OSGScene : public virtual Scene
			   , public OSGDataObjectGroup
{
public:
			mDefaultFactoryInstantiation( Scene, OSGScene,
				sKeyOSGBackend(), ::toUiString("OSG") )

    void		setName(const char*) override;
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
