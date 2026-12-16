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
#include "visboxdragger.h"

namespace osg { class ShapeDrawable; }
namespace osgGeo { class TabBoxDragger; }

namespace visBase
{

class BoxDraggerCallbackHandler;

mExpClass(visOSG) OSGBoxDragger : public BoxDragger
{
public:
			mDefaultFactoryInstantiation( BoxDragger,
				OSGBoxDragger, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGBoxDragger();
			~OSGBoxDragger();

    void		setMatrix(const Coord3& worldscale,
				  const Coord3& worldtrans) override;
    Coord3		centerImpl() const override;
    Coord3		widthImpl() const override;
    void		applyBoxTransparency(float) override;
    void		applyScaleTabs(bool) override;
    void		applyDraggerBorder(bool) override;
    bool		draggerBorderShown() const override;
    void		applyPlaneTransDragKeys(bool depth,int keys) override;
    int			planeTransDragKeys(bool depth) const override;

private:

    friend class	BoxDraggerCallbackHandler;

    osgGeo::TabBoxDragger*		osgboxdragger_;
    osg::ShapeDrawable*			osgdraggerbox_;
    BoxDraggerCallbackHandler*		osgcallbackhandler_ = nullptr;
};

} // namespace visBase
