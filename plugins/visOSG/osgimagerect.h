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
#include "visimagerect.h"

#include <osg/ref_ptr>

namespace osgGeo { class LayeredTexture; class TexturePlaneNode; }


namespace visBase
{

mExpClass(visOSG) OSGImageRect : public ImageRect
{
public:
			mDefaultFactoryInstantiation( ImageRect,
				OSGImageRect, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGImageRect();
			~OSGImageRect();

    void		setPlaneCenter(const Coord3&) override;
    void		setPlaneRotation(float) override;
    void		setPlaneWidth(const Coord3&) override;
    void		setImage(const OD::RGBImage&) override;

    int					layerid_;
    osg::ref_ptr<osgGeo::LayeredTexture>	laytex_;
    osg::ref_ptr<osgGeo::TexturePlaneNode>	texplane_;
};

} // namespace visBase
