#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "color.h"
#include "coltabmapper.h"
#include "coltabsequence.h"
#include "ranges.h"
#include "trckeyzsampling.h"
#include "visdata.h"
#include "vismaterial.h"
#include "visrgbatexturechannel2rgba.h"

class TaskRunner;
template <class T> class Array3D;
template <class T> class ValueSeries;

namespace visBase
{

mExpClass(visBase) VolumeRenderScalarField : public DataObject
{
public:
				mCreateBackendDataObj(VolumeRenderScalarField);

    void			setScalarField(int attr,const Array3D<float>*,
					       bool mine,const TrcKeyZSampling&,
					       TaskRunner*);

    void			setChannels2RGBA(visBase::TextureChannel2RGBA*);
    TextureChannel2RGBA*	getChannels2RGBA();
    const TextureChannel2RGBA*	getChannels2RGBA() const;

    void			setColTabMapperSetup(int attr,
						     const ColTab::MapperSetup&,
						     TaskRunner* tr );
    const ColTab::Mapper&	getColTabMapper(int attr) const;
    ColTab::Mapper&		getColTabMapper(int attr);

    const TypeSet<float>&	getHistogram(int attr) const;

    const char*			writeVolumeFile(int attr,od_ostream&) const;
				//!<\returns 0 on success, otherwise errmsg

    static bool			isShadingSupported();
    virtual void		allowShading(bool yn)			= 0;
    bool			usesShading() const;

    bool			turnOn(bool) override			= 0;
    bool			isOn() const override			= 0;

    virtual void		setTexVolumeTransform(const Coord3& trans,
				    const Coord3& rotvec,double rotangle,
				    const Coord3& scale)		= 0;
    virtual void		setROIVolumeTransform(const Coord3& trans,
				    const Coord3& rotvec,double rotangle,
				    const Coord3& scale)		= 0;
				/*!< Use these instead of parent transformation
				    node, because of normal rescaling issue at
				    fixed function technique! */

    virtual bool		textureInterpolationEnabled() const	= 0;
    virtual void		enableTextureInterpolation(bool)	= 0;

    virtual void		setMaterial(Material*)			= 0;

				/*!< Auxiliary functions to be called to force
				processing of TextureChannel2RGBA changes */
    virtual void		makeColorTables(int attr)		= 0;
    virtual void		enableAttrib(int attr,bool yn)		= 0;
    virtual void		swapAttribs(int attr0,int attr1)	= 0;
    virtual void		setAttribTransparency(int attr,
						      unsigned char)	= 0;

    TrcKeyZSampling		getMultiAttribTrcKeyZSampling() const;

    void			setRightHandSystem(bool) override;
    bool			isRightHandSystem() const override;

protected:
				~VolumeRenderScalarField();

    virtual void		makeIndices(int attr,bool doset,
					    TaskRunner*)		= 0;
				// doset argument obsolete now
    void			clipData(int attr,TaskRunner*);

    virtual void		updateFragShaderType()			= 0;
    virtual void		updateVolumeSlicing()			= 0;
    void			updateTransparencyRescaling();

    mExpClass(visBase) AttribData
    {
    public:
					AttribData();
					~AttribData();

	bool				isInVolumeCache() const;

	ColTab::Mapper			mapper_;
	unsigned char*			indexcache_	= nullptr;
	int				indexcachestep_ = 0;
	bool				ownsindexcache_ = false;
	const ValueSeries<float>*	datacache_	= nullptr;
	bool				ownsdatacache_	= false;
	TypeSet<float>			histogram_;

	void				clearDataCache();
	void				clearIndexCache();
	void				clearResizeCache();

	TrcKeyZSampling			datatkzs_;
	const ValueSeries<float>*	resizecache_	= nullptr;
	bool				ownsresizecache_ = false;
    };

    ObjectSet<AttribData>		attribs_;

    RefMan<TextureChannel2RGBA>		channels2rgba_;
    bool				isrgba_ = false;

    RefMan<Material>			material_;
    bool				useshading_	= true;

    bool				isrighthandsystem_;

    void			updateResizeCache(int attr,TaskRunner*);

    static bool			(*shadingquery_)();

public:

    mDeprecated("Use other setScalarField")
    void			setScalarField(int attr,const Array3D<float>*,
					   bool mine,TaskRunner*);

};

} // namespace visBase
