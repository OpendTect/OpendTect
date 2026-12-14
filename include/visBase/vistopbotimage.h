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

mExpClass(visBase) TopBotImageBase
{
public:
    virtual			~TopBotImageBase()			{}

    virtual void		setImageID(const MultiID&)		= 0;
    virtual MultiID		getImageID() const			= 0;

    virtual void		setPos(const Coord3& tl,const Coord3& br) = 0;
    virtual const Coord3&	topLeft() const				= 0;
    virtual const Coord3&	bottomRight() const			= 0;

    virtual void		setImageFilename(const char*)		= 0;
    virtual const char*		getImageFilename() const		= 0;

    virtual void		setTransparency(float)			= 0;
				//!<0-1
    virtual float		getTransparency() const			= 0;
				//!<0-1

    virtual bool		turnOn(bool)				= 0;
    virtual bool		isOn() const				= 0;

    virtual bool		getImageInfo(int& w,int& h,int& pixsz)
								const	= 0;
    virtual const unsigned char* getTextureData() const			= 0;
    virtual bool		getTextureDataInfo(TypeSet<Coord3>& coords,
						   TypeSet<Coord>& texcoords,
						   TypeSet<int>& ps) const = 0;

    virtual void		fillPar(IOPar&) const			= 0;
    virtual bool		usePar(const IOPar&)			= 0;
};


mExpClass(visBase) TopBotImage : public VisualObjectImpl
			       , public TopBotImageBase
{
public:
				mCreateBackendDataObj(TopBotImage);

    void			setDisplayTransformation(
						const mVisTrans*) override;
    const mVisTrans*		getDisplayTransformation() const override;

    void			setImageID(const MultiID&) override;
    MultiID			getImageID() const override
				{ return odimageid_; }

    void			setPos(const Coord3& tl,const Coord3& br)
								override;
    const Coord3&		topLeft() const override    { return pos0_; }
    const Coord3&		bottomRight() const override { return pos1_; }

    void			setImageFilename(const char*) override;
    const char*			getImageFilename() const override;

    void			setTransparency(float) override; // 0-1
    float			getTransparency() const override; // 0-1

    bool			turnOn(bool) override;
    bool			isOn() const override;

    void			fillPar(IOPar&) const override;
    bool			usePar(const IOPar&) override;

protected:
				~TopBotImage();

    // Hooks: implemented by the backend class
    virtual void		applyPlane(const Coord3& width,
					   const Coord3& centre)	= 0;
				//!<The size and the centre of the image plane
    virtual void		applyImageFile(const char*)		= 0;
    virtual void		setRGBImage(const OD::RGBImage&)	= 0;

private:

    void			setRGBImageFromFile(const char*);
    void			updateCoords();

    ConstRefMan<mVisTrans>	trans_;
    Coord3			pos0_;
    Coord3			pos1_;
    ImageDef			imagedef_;
    MultiID			odimageid_;

    static const char*		sKeyTopLeftCoord();
    static const char*		sKeyBottomRightCoord();

};

} // namespace visBase
