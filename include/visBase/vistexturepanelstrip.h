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

/*!\brief
    A TexturePanelStrip is geometrically invariant in the z-direction. Its
    serially connected panels are painted with a layered texture.
*/

mExpClass(visBase) TexturePanelStrip : public VisualObjectImpl
{
public:
				mCreateBackendDataObj(TexturePanelStrip);

    void			setTextureChannels(visBase::TextureChannels*);
    visBase::TextureChannels*	getTextureChannels();

    virtual void		freezeDisplay(bool yn=true)		= 0;
    virtual bool		isDisplayFrozen() const			= 0;
				/*!<As long as texture panel strip is frozen,
				    the display of (lengthy) changes to its
				    geometry and/or texture is postponed.
				    Avoids showing half-finished updates. */

    void			setPath(const TypeSet<Coord>&);
    const TypeSet<Coord>&	getPath() const;

    void			setPath2TextureMapping(
						const TypeSet<float>& offsets);
				/*!<Monotonously non-decreasing list of column
				    offsets into the texture. There should be
				    one offset per path coordinate. */
    const TypeSet<float>&	getPath2TextureMapping() const;

    virtual void		setPathTextureShift(float shift,int startidx=0)
									= 0;
				/*!<Extra horizontal shift of (part of) the
				    specified texture mapping (in pixel units).
				    Shifting starts at path coord "startidx" */
    virtual float		getPathTextureShift() const		= 0;
    virtual float		getPathTextureShiftStartIdx() const	= 0;

    virtual void		setZRange(const Interval<float>&)	= 0;
    virtual Interval<float>	getZRange() const			= 0;

    virtual void		unsetZRange2TextureMapping()		= 0;
    virtual void		setZRange2TextureMapping(
						const Interval<float>& offsets)
									= 0;
				//!<Mapped on full texture row range if not set.
    virtual bool		isZRange2TextureMappingSet() const	= 0;
    virtual Interval<float>	getZRange2TextureMapping() const	= 0;

    virtual void		setZTextureShift(float)			= 0;
				/*!<Extra vertical shift of the specified
				    texture mapping (in pixel units). */
    virtual float		getZTextureShift() const		= 0;

    virtual void		swapTextureAxes(bool yn=true)		= 0;
    virtual bool		areTextureAxesSwapped() const		= 0;

    virtual void		smoothNormals(bool yn=true)		= 0;
    virtual bool		areNormalsSmoothed() const		= 0;

    void			setDisplayTransformation(
						const mVisTrans*) override;
    const mVisTrans*		getDisplayTransformation() const override;
    virtual int			getNrTextures() const			= 0;
    virtual const unsigned char* getTextureData() const			= 0;

    mStruct(visBase) TextureDataInfo
    {
			TextureDataInfo()		{}
			~TextureDataInfo()		{}

	TypeSet<Coord3> coords_;
	TypeSet<Coord>	texcoords_;
	TypeSet<int>	ps_;
	void		setEmpty() { coords_.erase(); texcoords_.erase();
				     ps_.erase(); }
    };

    virtual bool		getTextureDataInfo(int tidx,
						   TextureDataInfo&) const = 0;
    virtual bool		getTextureInfo(int& width,int& height,
					       int& pixsize) const	= 0;
protected:
					~TexturePanelStrip();

    virtual void			attachTexture()			= 0;
    virtual void			updatePath()			= 0;
    virtual void			updatePath2TextureMapping()	= 0;

    ConstRefMan<mVisTrans>		displaytrans_;
    RefMan<TextureChannels>		channels_;
    PtrMan<TypeSet<Coord> >		pathcoords_;
    PtrMan<TypeSet<float> >		pathtexoffsets_;
};

} // namespace visBase
