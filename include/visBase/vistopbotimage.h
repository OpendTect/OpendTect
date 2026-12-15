#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "coord.h"
#include "imagedeftr.h"
#include "multiid.h"
#include "visobject.h"
#include "vistransform.h"

namespace OD{ class RGBImage; }


namespace visBase
{

/*!\brief An image at one Z, placed from four (or two) corners in UTM
  coordinates. Made per backend. */

mExpClass(visBase) TopBotImage : public VisualObjectImpl
{
public:
				mCreateBackendDataObj(TopBotImage);

    void			setDisplayTransformation(
						const mVisTrans*) override;
    const mVisTrans*		getDisplayTransformation() const override;

    void			setImageID(const MultiID&);
    MultiID			getImageID() const	{ return odimageid_; }

    void			setPos(const Coord3& tl,const Coord3& br);
    void			setPos(const Coord3& tl,const Coord3& tr,
				       const Coord3& br,const Coord3& bl);
    const Coord3&		topLeft() const	    { return pos0_; }
    const Coord3&		topRight() const    { return pos2_; }
    const Coord3&		bottomRight() const { return pos1_; }
    const Coord3&		bottomLeft() const  { return pos3_; }

    void			setImageFilename(const char*);
    const char*			getImageFilename() const;

    void			setTransparency(float); // 0-1
    float			getTransparency() const; // returns value 0-1

    virtual bool		getImageInfo(int& w,int& h,int& pixsz)
								const	= 0;
    virtual const unsigned char* getTextureData() const			= 0;
    virtual bool		getTextureDataInfo(TypeSet<Coord3>& coords,
						   TypeSet<Coord>& texcoords,
						   TypeSet<int>& ps) const = 0;

    void			fillPar(IOPar&) const override;
    bool			usePar(const IOPar&) override;

protected:
				~TopBotImage();

    // Hooks: implemented by the backend class
    virtual void		applyCorners(const Coord3& tl,const Coord3& tr,
					     const Coord3& br,
					     const Coord3& bl)		= 0;
				//!<The corners, in display coordinates
    virtual void		applyImageFile(const char*)		= 0;
    virtual void		setRGBImage(const OD::RGBImage&)	= 0;

private:

    void			setRGBImageFromFile(const char*);
    void			updateCoords();

    ConstRefMan<mVisTrans>	trans_;
    Coord3			pos0_		= Coord3::udf(); // TL
    Coord3			pos1_		= Coord3::udf(); // BR
    Coord3			pos2_		= Coord3::udf(); // TR
    Coord3			pos3_		= Coord3::udf(); // BL
    ImageDef			imagedef_;
    MultiID			odimageid_;

    static const char*		sKeyTopLeftCoord();
    static const char*		sKeyBottomRightCoord();

};

} // namespace visBase
