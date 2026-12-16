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
#include "visrandomtrackdragger.h"

namespace osg { class Switch; }

namespace visBase
{

class PlaneDragCBHandler;

mExpClass(visOSG) OSGRandomTrackDragger : public RandomTrackDragger
{
public:
			mDefaultFactoryInstantiation( RandomTrackDragger,
				OSGRandomTrackDragger, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGRandomTrackDragger();
			~OSGRandomTrackDragger();

    void		turnPanelOn(int planeidx,bool yn) override;
    void		updatePanels() override;
    void		updatePlaneDraggers() override;
    void		showRotationAxis(bool yn,int planeidx=0,
				Coord normpickedpos=Coord::udf()) override;
    void		setPanelsPolygonOffset(bool) override;
    bool		isPlaneDraggerMoving(int planeidx) const override;
    void		handlePlaneDraggerEvents(bool yn) override;
    void		applyTransDragKeys(bool trans1d,int keys,
					   int groupidx) override;
    int			transDragKeys(bool trans1d,int groupidx) const override;

private:

    friend class	PlaneDragCBHandler;

    void		addPlaneDragger();
    void		removePlaneDragger(int idx);

    struct DragControl
    {
				DragControl(bool trans1d,int groupidx);
				~DragControl()				{}

	bool			trans1d_;
	int			groupidx_;
	int			mousebutmask_;
	int			modkeymask_;
    };

    int			getDragControlIdx(bool trans1d,int groupidx,
					  bool docreate);
    int			getDragControlIdx(bool trans1d,int groupidx) const;

    ObjectSet<PlaneDragCBHandler> planedraghandlers_;
    ObjectSet<DragControl>	dragcontrols_;

    osg::Switch*	panels_;
    osg::Switch*	planedraggers_;
    osg::Switch*	rotationaxis_;
};

} // namespace visBase
