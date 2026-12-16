#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"
#include "visobject.h"
#include "position.h"
#include "ranges.h"


namespace visBase
{

mExpClass(visBase) BoxDragger : public VisualObjectImpl
{
public:
				mCreateBackendDataObj(BoxDragger);

    void			setCenter(const Coord3&);
    Coord3			center() const;

    void			setWidth(const Coord3&);
    Coord3			width() const;

    void			setBoxTransparency(float);
				//!<Between 0 and 1
    void			showScaleTabs(bool);

    void			setSpaceLimits(const Interval<float>&,
					       const Interval<float>&,
					       const Interval<float>&);

    void			setWidthLimits(const Interval<float>& x,
					       const Interval<float>& y,
					       const Interval<float>& z );

    void			showDraggerBorder(bool yn=true);
    bool			isDraggerBorderShown() const;

    bool			selectable() const override
				{ return selectable_; }
    void			setSelectable(bool yn) { selectable_ = yn; }

    void			setDisplayTransformation(
						const mVisTrans*) override;
    const mVisTrans*		getDisplayTransformation() const override;

    void			setPlaneTransDragKeys(bool depth,int keys);
				/*!<\param depth tells whether the setting
				    for in-depth or in-plane translation
				    of the box planes should be changed.
				    \param keys combination of OD::ButtonState
				    \note only shift/ctrl/alt are used. */


    int				getPlaneTransDragKeys(bool depth) const;
				/*!<\param depth tells whether the setting
				    for in-depth or in-plane translation
				    of the box should be returned.
				    \returns combination of OD::ButtonState */

    void			useInDepthTranslationForResize(bool);
    bool			isInDepthTranslationUsedForResize() const;
    void			setDragCtrlSpacing(const StepInterval<float>&,
						   const StepInterval<float>&,
						   const StepInterval<float>&);


    Notifier<BoxDragger>	started;
    Notifier<BoxDragger>	motion;
    Notifier<BoxDragger>	changed;
    Notifier<BoxDragger>	finished;

protected:
				~BoxDragger();

    // Hooks: implemented by the backend class
    virtual void		setMatrix(const Coord3& worldscale,
					  const Coord3& worldtrans)	= 0;
    virtual Coord3		centerImpl() const			= 0;
    virtual Coord3		widthImpl() const			= 0;
    virtual void		applyBoxTransparency(float)		= 0;
    virtual void		applyScaleTabs(bool)			= 0;
    virtual void		applyDraggerBorder(bool)		= 0;
    virtual bool		draggerBorderShown() const		= 0;
    virtual void		applyPlaneTransDragKeys(bool depth,
							int keys)	= 0;
    virtual int			planeTransDragKeys(bool depth) const	= 0;

    ConstRefMan<mVisTrans>	transform_;

    Interval<float>		widthranges_[3];
    Interval<float>		spaceranges_[3];
    StepInterval<float>		dragctrlspacing_[3];

    bool			selectable_	= false;
    bool			useindepthtransforresize_ = false;
};

} // namespace visBase
