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
#include "vistexturechannels.h"

#include <osg/ref_ptr>

namespace osgGeo { class LayeredTexture; }

namespace visBase
{

mExpClass(visOSG) OSGTextureChannels : public TextureChannels
{
public:
			mDefaultFactoryInstantiation( TextureChannels,
				OSGTextureChannels, sKeyOSGBackend(),
				::toUiString("OSG") )

    osgGeo::LayeredTexture*	getOsgTexture();
    const osgGeo::LayeredTexture* getOsgTexture() const;
    const TypeSet<int>*		getOsgIDs(int channel) const;

    bool		turnOn(bool yn) override;
    bool		isOn() const override;
    void		setNonShaderResolution(int) override;
    int			getNonShaderResolution() const override;
    StepInterval<float> getEnvelopeRange(unsigned char dim) const override;

protected:
			OSGTextureChannels();
			~OSGTextureChannels();

    ChannelInfo*	createChannelInfo() override;
    void		applyTextureInterpolation() override;

private:

    class			TextureCallbackHandler;

    osg::ref_ptr<osgGeo::LayeredTexture>	osgtexture_;
    osg::ref_ptr<TextureCallbackHandler>	texturecallbackhandler_;
};

} // namespace visBase
