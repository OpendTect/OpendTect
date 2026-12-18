#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "visobject.h"
#include "vistransform.h"

namespace visBase
{

class TextureChannels;

/*!\brief A TextureRectangle is a Rectangle with a datatexture.  The data is
    set via setData.
*/

mExpClass(visBase) TextureRectangle : public VisualObjectImpl
{
public:
				mCreateBackendDataObj(TextureRectangle);

    void			setTextureChannels(visBase::TextureChannels*);
    visBase::TextureChannels*	getTextureChannels();

    virtual void		freezeDisplay(bool yn=true)		= 0;
    virtual bool		isDisplayFrozen() const			= 0;
				/*!<As long as texture rectangle is frozen,
				    the display of (lengthy) changes to its
				    geometry and/or texture is postponed.
				    Avoids showing half-finished updates. */

    virtual void		setTextureShift(const Coord&)		= 0;
				/*!<Shift of the texture envelope center
				    (in pixel units) with regard to the
				    center of the plane geometry. */
    virtual Coord		getTextureShift() const			= 0;

    virtual void		setTextureGrowth(const Coord&)		= 0;
				/*!<Size increase/decrease of the texture
				    envelope (in pixel units). Its default
				    size is one pixel shorter than the image
				    envelope (half-a-pixel at every border). */
    virtual Coord		getTextureGrowth() const		= 0;

    virtual void		setCenter(const Coord3& center)		= 0;
    virtual void		setWidth(const Coord3& width)		= 0;
				//!<One dim must be set zero
    virtual Coord3		getWidth() const			= 0;
    virtual Coord3		getCenter() const			= 0;

    virtual void		setRotation(const Coord3& spanvec0,
					    const Coord3& spanvec1)	= 0;
				//!<Aligns rectangle to both spanning vectors
    virtual void		setRotationAndWidth(const Coord3& spanvec0,
						    const Coord3& spanvec1)= 0;
				/*!<Aligns rectangle to both spanning vectors,
				  and calls setWidth(.) using their lengths. */
    const Coord3&		getSpanningVector(int idx) const;

    virtual void		swapTextureAxes(bool yn=true)		= 0;
    virtual bool		areTextureAxesSwapped() const		= 0;

    void			setDisplayTransformation(
						const mVisTrans*) override;
    const mVisTrans*		getDisplayTransformation() const override;

    // deprecated
    virtual void		getTextureCoordinates(TypeSet<Coord3>&) const
									= 0;

    virtual int			getNrTextures() const			= 0;
    virtual const unsigned char* getTextureData() const			= 0;

    mStruct(visBase) TextureDataInfo
    {
			TextureDataInfo()		{}
			~TextureDataInfo()		{}

	TypeSet<Coord3> coords_;
	TypeSet<Coord>	texcoords_;
	TypeSet<int>	ps_;
	void		setEmpty()	{ coords_.erase(); texcoords_.erase();
					  ps_.erase(); }
    };

    virtual bool		getTextureDataInfo(int tidx,
					    TextureDataInfo& texinfo) const = 0;
    virtual bool		getTextureInfo(int& width,int& height,
					       int& pixsize) const	= 0;

protected:
				~TextureRectangle();

    virtual void		attachTexture()				= 0;

    ConstRefMan<mVisTrans>	displaytrans_;
    RefMan<TextureChannels>	channels_;

    Coord3			spanvec0_;
    Coord3			spanvec1_;
};

} // namespace visBase
