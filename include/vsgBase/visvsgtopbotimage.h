#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgbasemod.h"

#include "visvsgobject.h"
#include "vistopbotimage.h"

#include "coord.h"
#include "imagedeftr.h"
#include "multiid.h"

#include <vsg/core/Array2D.h>
#include <vsg/core/ref_ptr.h>

namespace OD { class RGBImage; }
namespace vsg { class Node; }

namespace ODVsg
{

/*!\brief Counterpart of visBase::TopBotImage: an image at one Z, placed from
  four (or two) corners in UTM coordinates.
*/

mExpClass(vsgBase) TopBotImage : public VisualObjectImpl
			       , public visBase::TopBotImageBase
{
public:
    static RefMan<TopBotImage>	create();
				mCreateDGBVisObj(TopBotImage);

    void			setDisplayTransformation(
					const mDGBVisTrans*) override;
    const mDGBVisTrans*		getDisplayTransformation() const override
				{ return displaytrans_.ptr(); }

    void			setImageID(const MultiID&) override;
    MultiID			getImageID() const override
				{ return odimageid_; }

    void			setPos(const Coord3& tl,const Coord3& br)
								override;
    void			setPos(const Coord3& tl,const Coord3& tr,
				       const Coord3& br,const Coord3& bl)
								override;
    const Coord3&		topLeft() const override    { return pos0_; }
    const Coord3&		topRight() const override   { return pos2_; }
    const Coord3&		bottomRight() const override { return pos1_; }
    const Coord3&		bottomLeft() const override { return pos3_; }

    void			setImageFilename(const char*) override;
    const char*			getImageFilename() const override;

    void			setTransparency(float) override; // 0-1
    float			getTransparency() const override
				{ return transparency_; }

    bool			turnOn(bool) override;
    bool			isOn() const override;

    bool			getImageInfo(int& w,int& h,int& pixsz)
							const override;
    const unsigned char*	getTextureData() const override;
				//!<RGBA, top row first
    bool			getTextureDataInfo(TypeSet<Coord3>& coords,
						   TypeSet<Coord>& texcoords,
						   TypeSet<int>& ps )
							const override;

    void			fillPar(IOPar&) const override;
    bool			usePar(const IOPar&) override;

private:
				~TopBotImage();

    void			setRGBImageFromFile(const char*);
    void			setRGBImage(const OD::RGBImage&);
    void			rebuild();
    Coord3			toDisplay(const Coord3&) const;

    ConstRefMan<mDGBVisTrans>	displaytrans_;
    Coord3			pos0_		= Coord3::udf(); // TL
    Coord3			pos1_		= Coord3::udf(); // BR
    Coord3			pos2_		= Coord3::udf(); // TR
    Coord3			pos3_		= Coord3::udf(); // BL
    float			transparency_ = 0.f;
    bool			hasalpha_ = false;
    ImageDef			imagedef_;
    MultiID			odimageid_;

    vsg::ref_ptr<vsg::ubvec4Array2D> image_;
    vsg::ref_ptr<vsg::Node>	quad_;

    static const char*		sKeyTopLeftCoord();
    static const char*		sKeyBottomRightCoord();
};

} // namespace ODVsg
