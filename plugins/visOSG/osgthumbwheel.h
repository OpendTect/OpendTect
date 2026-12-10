#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "refcount.h"
#include "uistring.h"
#include "visbackend.h"
#include "visthumbwheel.h"

#include <osg/NodeCallback>
#include <osg/ref_ptr>
#include <osgGeo/ThumbWheel>


namespace visBase
{

mExpClass(visOSG) ThumbWheelMessenger : public osg::NodeCallback
{
public:
				ThumbWheelMessenger(ThumbWheel*);
    void			operator()(osg::Node*,
					   osg::NodeVisitor*) override;
    void			detach() { visthumbwheel_ = nullptr; }

protected:
				~ThumbWheelMessenger()		{}

    WeakPtr<ThumbWheel>		visthumbwheel_;
};


mExpClass(visOSG) OSGThumbWheel : public ThumbWheel
{
public:
			mDefaultFactoryInstantiation( ThumbWheel,
				OSGThumbWheel, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

protected:
			OSGThumbWheel();
			~OSGThumbWheel();

    void		setAnnotationColor(const OD::Color&) override;
    void		enableFadeInOut(bool) override;
    bool		isFadeInOutEnabled() const override;
    float		getAngle() const override;
    void		setAngle(float,float) override;
    void		applyShape(int dim,const Coord& min,
				   const Coord& max,float z) override;

    osg::ref_ptr<osgGeo::ThumbWheel>	thumbwheel_;
    osg::ref_ptr<ThumbWheelMessenger>	messenger_;
};

} // namespace visBase
