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
#include "visrgbatexturechannel2rgba.h"
#include "osgtexturechannel2rgba.h"

#include <osg/ref_ptr>

namespace osgGeo { class RGBALayerProcess; }

namespace visBase
{

mExpClass(visOSG) OSGRGBATextureChannel2RGBA : public RGBATextureChannel2RGBA
{
public:
			mDefaultFactoryInstantiation( RGBATextureChannel2RGBA,
				OSGRGBATextureChannel2RGBA, sKeyOSGBackend(),
				::toUiString("OSG") )

    void		setChannels(TextureChannels*) override;
    void		allowShading(bool) override;
    bool		canUseShading() const override;
    bool		usesShading() const override;
    int			getTexturePixelSizeInBits() const override;
    const unsigned char* getTextureData() const override;
    int			getTextureWidth() const override;
    int			getTextureHeight() const override;

    void		applyUndefPerChannel(bool) override;
    bool		isUndefPerChannel() const override;

protected:
			OSGRGBATextureChannel2RGBA();
			~OSGRGBATextureChannel2RGBA();

    void		notifyChannelInsert(int channel) override;
    void		turnChannelOn(int channel,bool yn) override;
    void		applyProcessOpacity(unsigned char) override;
    void		swapProcessLayers(int ch0,int ch1) override;

    LayeredTextureOps			ops_;
    osg::ref_ptr<osgGeo::RGBALayerProcess> proc_;
};

} // namespace visBase
