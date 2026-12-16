#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "uistring.h"
#include "visbackend.h"
#include "visdepthtabplanedragger.h"

namespace osg { class Switch; }
namespace osgGeo { class TabPlaneDragger; }

namespace visBase
{

class PlaneDraggerCallbackHandler;

mExpClass(visOSG) OSGDepthTabPlaneDragger : public DepthTabPlaneDragger
{
public:
			mDefaultFactoryInstantiation( DepthTabPlaneDragger,
				OSGDepthTabPlaneDragger, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGDepthTabPlaneDragger();
			~OSGDepthTabPlaneDragger();

    void		setMatrix(const Coord3& worldscale,
				  const Coord3& worldtrans) override;
    Coord3		centerImpl() const override;
    Coord3		sizeImpl() const override;
    void		clearScaleTabs() override;
    void		applyDraggerBorder(bool) override;
    bool		draggerBorderShown() const override;
    void		applyPlane(bool) override;
    bool		planeShown() const override;
    void		applyTransDragKeys(bool depth,int keys) override;
    int			transDragKeys(bool depth) const override;

private:

    friend class	PlaneDraggerCallbackHandler;

    void		initOsgDragger();

    osgGeo::TabPlaneDragger*		osgdragger_ = nullptr;
    osg::Switch*			osgdraggerplane_ = nullptr;
    PlaneDraggerCallbackHandler*	osgcallbackhandler_ = nullptr;
};

} // namespace visBase
