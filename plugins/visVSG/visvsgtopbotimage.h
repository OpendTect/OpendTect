#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "visbackend.h"
#include "vistopbotimage.h"

#include "coord.h"

#include <vsg/core/Array2D.h>
#include <vsg/core/ref_ptr.h>

namespace OD { class RGBImage; }

namespace ODVsg
{

/*!\brief The VSG visBase::TopBotImage: an image at one Z, between two
  corners in UTM coordinates.
*/

mExpClass(visVSG) TopBotImage : public visBase::TopBotImage
{
public:
				mDefaultFactoryInstantiation(
					visBase::TopBotImage, TopBotImage,
					visBase::sKeyVSGBackend(),
					::toUiString("VSG") )

    bool			getImageInfo(int& w,int& h,int& pixsz)
							const override;
    const unsigned char*	getTextureData() const override;
				//!<RGBA, top row first
    bool			getTextureDataInfo(TypeSet<Coord3>& coords,
						   TypeSet<Coord>& texcoords,
						   TypeSet<int>& ps )
							const override;

protected:
				TopBotImage();
				~TopBotImage();

    void			applyPlane(const Coord3& width,
					   const Coord3& centre) override;
    void			applyImageFile(const char*) override;
    void			setRGBImage(const OD::RGBImage&) override;
    void			materialChangeCB(CallBacker*) override;

private:

    void			rebuild();
    Coord3			toDisplay(const Coord3&) const;

    Coord3			planewidth_;
    Coord3			planecentre_;
    bool			hasalpha_ = false;

    vsg::ref_ptr<vsg::ubvec4Array2D> image_;
};

} // namespace ODVsg
