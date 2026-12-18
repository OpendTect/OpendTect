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
#include "vistexturerect.h"

#include <osg/ref_ptr>

namespace osgGeo { class TexturePlaneNode; }

namespace visBase
{

mExpClass(visOSG) OSGTextureRectangle : public TextureRectangle
{
public:
			mDefaultFactoryInstantiation( TextureRectangle,
				OSGTextureRectangle, sKeyOSGBackend(),
				::toUiString("OSG") )

    void		freezeDisplay(bool yn=true) override;
    bool		isDisplayFrozen() const override;
    void		setTextureShift(const Coord&) override;
    Coord		getTextureShift() const override;
    void		setTextureGrowth(const Coord&) override;
    Coord		getTextureGrowth() const override;
    void		setCenter(const Coord3&) override;
    void		setWidth(const Coord3&) override;
    Coord3		getWidth() const override;
    Coord3		getCenter() const override;
    void		setRotation(const Coord3&,const Coord3&) override;
    void		setRotationAndWidth(const Coord3&,
					    const Coord3&) override;
    void		swapTextureAxes(bool yn=true) override;
    bool		areTextureAxesSwapped() const override;
    void		getTextureCoordinates(TypeSet<Coord3>&) const override;
    int			getNrTextures() const override;
    const unsigned char* getTextureData() const override;
    bool		getTextureDataInfo(int,TextureDataInfo&) const override;
    bool		getTextureInfo(int& width,int& height,
				       int& pixsize) const override;

protected:
			OSGTextureRectangle();
			~OSGTextureRectangle();

    void		attachTexture() override;

    osg::ref_ptr<osgGeo::TexturePlaneNode>	textureplane_;
};

} // namespace visBase
