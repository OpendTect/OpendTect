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
#include "manobjectset.h"
#include "vistexturechannel2rgba.h"

#include <osg/ref_ptr>

namespace osg { class Image; }
namespace osgGeo { class ColorSequence; class LayeredTexture; }

namespace visBase
{

/* Both OSG TextureChannel2RGBA subclasses hand their shading and the
   composite image through this. It is not a DataObject. */

mExpClass(visOSG) LayeredTextureOps
{
public:
    osgGeo::LayeredTexture*	laytex()		{ return laytex_; }
    const osgGeo::LayeredTexture* laytex() const	{ return laytex_; }

    void			bind(WeakPtr<TextureChannels>&,
				     TextureChannels*);

    void			allowShading(bool);
    bool			canUseShading() const;
    bool			usesShading() const;
    const osg::Image*		createRGBA() const;

    int				getTexturePixelSizeInBits() const;
    const unsigned char*	getTextureData() const;
    int				getTextureWidth() const;
    int				getTextureHeight() const;

private:
    osgGeo::LayeredTexture*	laytex_ = nullptr;
};


mExpClass(visOSG) OSGColTabTextureChannel2RGBA
					: public ColTabTextureChannel2RGBA
{
public:
			mDefaultFactoryInstantiation(
				ColTabTextureChannel2RGBA,
				OSGColTabTextureChannel2RGBA, sKeyOSGBackend(),
				::toUiString("OSG") )

    void		allowShading(bool) override;
    bool		canUseShading() const override;
    bool		usesShading() const override;
    int			maxNrChannels() const override;
    int			getTexturePixelSizeInBits() const override;
    const unsigned char* getTextureData() const override;
    int			getTextureWidth() const override;
    int			getTextureHeight() const override;

protected:
			OSGColTabTextureChannel2RGBA();
			~OSGColTabTextureChannel2RGBA();

    void		attachChannels(TextureChannels*) override;
    void		update() override;
    void		applySequence(int channel) override;
    void		applyOpacity(int channel) override;

    LayeredTextureOps	ops_;
    TypeSet<osg::ref_ptr<osgGeo::ColorSequence> >	osgcolsequences_;
    ManagedObjectSet<TypeSet<unsigned char> >		osgcolseqarrays_;
};

} // namespace visBase
