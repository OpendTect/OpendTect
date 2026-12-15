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
#include "vismarkerset.h"

#include <osg/Array>
#include <osg/ref_ptr>

namespace osgGeo { class MarkerSet; }


namespace visBase
{

mExpClass(visOSG) OSGMarkerSet : public MarkerSet
{
public:
			mDefaultFactoryInstantiation( MarkerSet,
				OSGMarkerSet, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGMarkerSet();
			~OSGMarkerSet();

    void		attachNormals(Normals&) override;
    void		resizeOnOff(int) override;
    void		shiftOnOff(int) override;
    void		eraseOnOff(int) override;
    void		clearOnOff() override;
    void		setMarkerOn(int,bool) override;
    void		setAllMarkersOn(bool) override;
    bool		isMarkerOn(int) const override;
    void		redrawMarkers(bool) override;
    void		setColorArray(const TypeSet<OD::Color>*) override;
    void		useSingleColor(bool) override;
    void		setSingleColor(const OD::Color&) override;
    OD::Color		getSingleColor() const override;
    bool		usesSingleColorImpl() const override;
    void		getColors(TypeSet<OD::Color>&) const override;
    void		setShape(MarkerStyle3D::Type) override;
    void		setMarkerSize(float,float) override;
    float		getMarkerSize() const override;
    void		applyMarkerResolution(float) override;
    void		applyHeightRatio(float) override;
    float		getHeightRatio() const override;
    void		applyMinScale(float) override;
    float		getMinScale() const override;
    void		applyMaxScale(float) override;
    float		getMaxScale() const override;
    void		setRotateMode(AutoRotateMode) override;
    AutoRotateMode	getRotateMode() const override;
    void		setAllRotation(const Coord3&,float) override;
    void		applyAllRotation(bool) override;
    void		setSingleRotation(const Quaternion&,int) override;

    osg::ref_ptr<osgGeo::MarkerSet>	markerset_;
    osg::ref_ptr<osg::ByteArray>	onoffarr_;
};

} // namespace visBase
