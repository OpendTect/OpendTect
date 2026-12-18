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
#include "vistexturepanelstrip.h"

#include <osg/ref_ptr>

namespace osgGeo { class TexturePanelStripNode; }

namespace visBase
{

mExpClass(visOSG) OSGTexturePanelStrip : public TexturePanelStrip
{
public:
			mDefaultFactoryInstantiation( TexturePanelStrip,
				OSGTexturePanelStrip, sKeyOSGBackend(),
				::toUiString("OSG") )

    void		freezeDisplay(bool yn=true) override;
    bool		isDisplayFrozen() const override;
    void		setPathTextureShift(float shift,
					    int startidx=0) override;
    float		getPathTextureShift() const override;
    float		getPathTextureShiftStartIdx() const override;
    void		setZRange(const Interval<float>&) override;
    Interval<float>	getZRange() const override;
    void		unsetZRange2TextureMapping() override;
    void		setZRange2TextureMapping(
				    const Interval<float>&) override;
    bool		isZRange2TextureMappingSet() const override;
    Interval<float>	getZRange2TextureMapping() const override;
    void		setZTextureShift(float) override;
    float		getZTextureShift() const override;
    void		swapTextureAxes(bool yn=true) override;
    bool		areTextureAxesSwapped() const override;
    void		smoothNormals(bool yn=true) override;
    bool		areNormalsSmoothed() const override;
    int			getNrTextures() const override;
    const unsigned char* getTextureData() const override;
    bool		getTextureDataInfo(int,TextureDataInfo&) const override;
    bool		getTextureInfo(int& width,int& height,
				       int& pixsize) const override;

protected:
			OSGTexturePanelStrip();
			~OSGTexturePanelStrip();

    void		attachTexture() override;
    void		updatePath() override;
    void		updatePath2TextureMapping() override;

private:
    bool		calcTextureCoordinates(int,TypeSet<Coord>&) const;

    osg::ref_ptr<osgGeo::TexturePanelStripNode>	osgpanelstrip_;
};

} // namespace visBase
