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
#include "vistopbotimage.h"

#include <osg/ref_ptr>

namespace osgGeo { class LayeredTexture; class TexturePlaneNode; }


namespace visBase
{

mExpClass(visOSG) OSGTopBotImage : public TopBotImage
{
public:
			mDefaultFactoryInstantiation( TopBotImage,
				OSGTopBotImage, sKeyOSGBackend(),
				::toUiString("OSG") )

    bool		getImageInfo(int& w,int& h,int& pixsz) const override;
    const unsigned char* getTextureData() const override;
    bool		getTextureDataInfo(TypeSet<Coord3>& coords,
					   TypeSet<Coord>& texcoords,
					   TypeSet<int>& ps) const override;

protected:
			OSGTopBotImage();
			~OSGTopBotImage();

    void		applyCorners(const Coord3& tl,const Coord3& tr,
				     const Coord3& br,
				     const Coord3& bl) override;
    void		applyImageFile(const char*) override;
    void		setRGBImage(const OD::RGBImage&) override;

    int					layerid_;
    osg::ref_ptr<osgGeo::LayeredTexture>	laytex_;
    osg::ref_ptr<osgGeo::TexturePlaneNode>	texplane_;
};

} // namespace visBase
