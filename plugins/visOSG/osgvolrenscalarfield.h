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
#include "visvolrenscalarfield.h"

namespace osgVolume { class Volume; class VolumeTile; class ImageLayer;
		      class TransparencyProperty; }
namespace osg { class Switch; class Image; class TransferFunction1D; }
namespace osgGeo { class RayTracedTechnique; }

namespace visBase
{

mExpClass(visOSG) OSGVolumeRenderScalarField : public VolumeRenderScalarField
{
public:
			mDefaultFactoryInstantiation( VolumeRenderScalarField,
				OSGVolumeRenderScalarField, sKeyOSGBackend(),
				::toUiString("OSG") )

    void		allowShading(bool yn) override;
    bool		turnOn(bool) override;
    bool		isOn() const override;
    void		setTexVolumeTransform(const Coord3& trans,
				const Coord3& rotvec,double rotangle,
				const Coord3& scale) override;
    void		setROIVolumeTransform(const Coord3& trans,
				const Coord3& rotvec,double rotangle,
				const Coord3& scale) override;
    bool		textureInterpolationEnabled() const override;
    void		enableTextureInterpolation(bool) override;
    void		setMaterial(Material*) override;
    void		makeColorTables(int attr) override;
    void		enableAttrib(int attr,bool yn) override;
    void		swapAttribs(int attr0,int attr1) override;
    void		setAttribTransparency(int attr,unsigned char) override;

    static void		registerShadingQuery();

protected:
			OSGVolumeRenderScalarField();
			~OSGVolumeRenderScalarField();

    void		makeIndices(int attr,bool doset,TaskRunner*) override;
    void		updateFragShaderType() override;
    void		updateVolumeSlicing() override;

private:

    void		setDefaultRGBAValue(int channel);

    osgVolume::VolumeTile*		osgvoltile_;
    osg::Switch*			osgvolroot_;
    osgVolume::Volume*			osgvolume_;
    osgVolume::ImageLayer*		osgimagelayer_;
    osg::Image*				osgvoldata_;
    osg::TransferFunction1D*		osgtransfunc_;
    osgVolume::TransparencyProperty*	osgtransprop_;
    osgGeo::RayTracedTechnique*		raytt_ = nullptr;
};

} // namespace visBase
