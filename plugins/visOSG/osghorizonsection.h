#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "arrayndimpl.h"
#include "uistring.h"
#include "visbackend.h"
#include "vishorizonsection.h"

namespace osg { class Group; class CullStack; }
namespace osgGeo { class LayeredTexture; }

namespace visBase
{

class HorizonSectionTile;
class HorTilesCreatorAndUpdator;


mExpClass(visOSG) OSGHorizonSection : public HorizonSection
{
public:
				mDefaultFactoryInstantiation( HorizonSection,
					OSGHorizonSection, sKeyOSGBackend(),
					::toUiString("OSG") )

    osgGeo::LayeredTexture*	getOsgTexture();
    const osgGeo::LayeredTexture* getOsgTexture() const;

protected:
				OSGHorizonSection();
				~OSGHorizonSection();

    void			applyDisplayTransformation(
						const mVisTrans*) override;
    void			applyResolution(char,TaskRunner*) override;
    void			applyWireframeColor(OD::Color) override;
    void			applyLineWidth(int) override;
    void			applyGeometryTypeDisplay(GeometryType type,
							 bool yn) override;
    void			applyForceRedraw(bool) override;
    void			applyPrimitiveSets() override;
    void			applyTextureHandler(HorizonTextureHandler&) override;
    int				nrTilesImpl() const override;
    const unsigned char*	textureDataImpl(int tileidx,int& width,
						int& height) const override;
    bool			tileTextureCoordinatesImpl(int tileidx,
					TypeSet<Coord>&) const override;
    int				texturePixelSizeInBitsImpl() const override;
    HorizonTileTesselatorImpl*	createTesselatorImpl(char res) const override;

    void			removeAllTiles() override;
    void			applySurfaceChange(const TypeSet<GeomPosID>*,
						   TaskRunner*) override;
    void			updateTileTextureOrigin() override;

    friend class		HorizonSectionTile;
    friend class		HorizonTileRenderPreparer;
    friend class		TileResolutionData;
    friend class		HorTilesCreatorAndUpdator;
    friend class		HorizonSectionTileGlue;
    friend class		HorizonSectionTilePosSetup;
    friend class		TileCoordinatesUpdator;
    friend class		OSGHorizonTileResolutionTesselator;

    HorizonSectionTile*		getTile(int idx);
    bool			checkTileIndex(int) const;
    void			stopTileTesselation();
    void			updateAutoResolution(const osg::CullStack*);

private:

    class			TextureCallbackHandler;
    class			NodeCallbackHandler;

    Array2DImpl<HorizonSectionTile*> tiles_;
    osg::Group*			osghorizon_;
    NodeCallbackHandler*	nodecallbackhandler_ = nullptr;
    TextureCallbackHandler*	texturecallbackhandler_ = nullptr;
    RefMan<HorTilesCreatorAndUpdator> hortilescreatorandupdator_;
    Threads::Lock		redrawlock_;
    bool			isredrawing_ = false;
};

} // namespace visBase
