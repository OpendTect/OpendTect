#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "geomelement.h"
#include "rowcol.h"
#include "vishorizonsectiondef.h"
#include "visobject.h"

class BinIDValueSet;
class DataPointSet;
class TaskRunner;
class ZAxisTransform;

namespace Geometry { class BinIDSurface; }
namespace ColTab { class Sequence; class MapperSetup; }

namespace visBase
{
    class TextureChannel2RGBA;
    class TextureChannels;
    class HorizonSectionDataHandler;
    class HorizonTextureHandler;
    class HorizonTileTesselatorImpl;
    class HorizonTileResolutionTesselator;

/*!Horizon geometry is divided into 64*64 pixel tiles. Each tile has it's own
  glue edge to merge into it's neighbors in case of different resolutions. Each
  tile has it's own coordinates and normals, but they all share the same texture
  coordinates since the have the same size. Each tile holds its wireframe. It
  would only turn on wireframe or lines and points depends if you use wireframe
  or not. */

mExpClass(visBase) HorizonSection : public VisualObjectImpl
{
public:
				mCreateBackendDataObj(HorizonSection);

    void			setDisplayTransformation(
						const mVisTrans*) override;
    const mVisTrans*		getDisplayTransformation() const override;
    void			setZAxisTransform(ZAxisTransform*,TaskRunner*);
    const ZAxisTransform*	getZAxisTransform() const;
    ZAxisTransform*		getZAxisTransform();

    //Texture information
    void			useChannel(bool);
    int				nrChannels() const;
    void			addChannel();
    void			removeChannel(int);
    void			swapChannels(int,int);

    int				nrVersions(int channel) const;
    void			setNrVersions(int channel,int);
    int				activeVersion(int channel) const;
    void			selectActiveVersion(int channel,int);

    void			setColTabSequence(int channel,
						  const ColTab::Sequence&);
    const ColTab::Sequence*	getColTabSequence(int channel) const;
    void			setColTabMapperSetup(int channel,
						const ColTab::MapperSetup&,
						TaskRunner*);
    const ColTab::MapperSetup*	getColTabMapperSetup(int channel) const;
    const TypeSet<float>*	getHistogram(int channel) const;

    void			setTransparency(int ch,unsigned char yn);
    unsigned char		getTransparency(int ch) const;

    void			getDataPositions(DataPointSet&,
						double zoff /*untransformed*/,
						int sid,TaskRunner*) const;
    void			setTextureData(int channel,const DataPointSet*,
					       int sid,TaskRunner*);
    const BinIDValueSet*	getCache(int channel) const;
    void			inValidateCache(int channel);

    void			setChannels2RGBA(TextureChannel2RGBA*);
				//!Don't share texture processes among sections
    TextureChannel2RGBA*	getChannels2RGBA();
    const TextureChannel2RGBA*	getChannels2RGBA() const;
    TextureChannels*		getChannels();
    const TextureChannels*	getChannels() const;

    void			setTextureHandler(HorizonTextureHandler&);
				//!Don't share texture handlers among sections
    HorizonTextureHandler&	getTextureHandler();

				//Geometry stuff
    void			setSurface(Geometry::BinIDSurface*,bool conn,
					   TaskRunner*);
    Geometry::BinIDSurface*	getSurface() const	{ return geometry_; }
    StepInterval<int>		displayedRowRange() const;
    StepInterval<int>		displayedColRange() const;
    void			setDisplayRange(const StepInterval<int>&,
						const StepInterval<int>&);
    void			setTextureRange(const StepInterval<int>&,
						const StepInterval<int>&);

    char			nrResolutions() const;
    char			currentResolution() const;
    void			setResolution(char,TaskRunner*);

    void			setWireframeColor(OD::Color col);
    void			updatePrimitiveSets();
    void			turnOsgOn(bool);
    void			enableGeometryTypeDisplay(GeometryType type,
							  bool yn);
				/*!<type 0 is triangle,1 is line,
				2 is point, 3 is wire frame */
    bool			isWireframeDisplayed() const
				{ return wireframedisplayed_ ; }

    void			forceRedraw(bool=true);
    bool			executePendingUpdates();

    int				getNrTiles() const;
    const unsigned char*	getTextureData(int titleidx,int& w,int& h) const;
    bool			getTileTextureCoordinates(int tileidx,
						TypeSet<Coord>&) const;
    int				getTexturePixelSizeInBits() const;
    void			setUsingNeighborsInIsolatedLine(bool);
    bool			usingNeighborsInIsolatedLine() const;

    void			setLineWidth(int);
    int				getLineWidth() const { return linewidths_; }

protected:
				~HorizonSection();

    friend class		HorizonSectionDataHandler;
    friend class		HorizonTextureHandler;
    friend class		DataPointSetFiller;
    friend class		HorizonTileResolutionTesselator;

    void			surfaceChangeCB(CallBacker*);
    void			surfaceChange(const TypeSet<GeomPosID>*,
					      TaskRunner*);
    void			removeZTransform();
    void			updateZAxisVOI();

    void			configSizeParameters();
    virtual void		applyDisplayTransformation(const mVisTrans*) = 0;
    virtual void		applyResolution(char,TaskRunner*)	= 0;
    virtual void		applyWireframeColor(OD::Color)		= 0;
    virtual void		applyLineWidth(int)			= 0;
    virtual void		applyGeometryTypeDisplay(GeometryType type,
							 bool yn)	= 0;
    virtual void		applyForceRedraw(bool)			= 0;
    virtual void		applyPrimitiveSets()			= 0;
    virtual void		applyTextureHandler(HorizonTextureHandler&) = 0;
    virtual int			nrTilesImpl() const			= 0;
    virtual const unsigned char* textureDataImpl(int tileidx,
					int& width,int& height) const	= 0;
    virtual bool		tileTextureCoordinatesImpl(int tileidx,
					TypeSet<Coord>&) const		= 0;
    virtual int			texturePixelSizeInBitsImpl() const	= 0;
    virtual HorizonTileTesselatorImpl* createTesselatorImpl(char res)
								const	= 0;
    virtual void		removeAllTiles()			= 0;
    virtual void		applySurfaceChange(
					const TypeSet<GeomPosID>*,
					TaskRunner*)			= 0;
    virtual void		updateTileTextureOrigin()		= 0;

    void			setUpdateVar(bool& var,bool yn);
				//! Will trigger redraw request if necessary

    bool			forceupdate_ = false;
				// Only set via setUpdateVar(.)

    Geometry::BinIDSurface*	geometry_ = nullptr;
    RowCol			origin_;

    bool			userchangedisplayrg_ = false;
    int				linewidths_ = 1;
    StepInterval<int>		displayrrg_;
    StepInterval<int>		displaycrg_;
    StepInterval<int>		texturerowrg_;
    StepInterval<int>		texturecolrg_;
    Threads::Mutex		updatelock_;
    Threads::SpinLock		spinlock_;

    RefMan<HorizonSectionDataHandler> hordatahandler_;
    RefMan<HorizonTextureHandler> hortexturehandler_;

    ConstRefMan<mVisTrans>	transformation_;

    char			lowestresidx_ = 0;
    char			desiredresolution_;
    char			nrhorsectnrres_ = 0;

    float			rowdistance_;
    float			coldistance_;
    bool			tesselationlock_;

    int				nrcoordspertileside_ = 0;
    int				tilesidesize_ = 0;
    int				totalnormalsize_ = 0;

    int				queueid_;

    TypeSet<int>		spacing_;
    TypeSet<int>		nrcells_;
    TypeSet<int>		normalstartidx_;
    TypeSet<int>		normalsidesize_;

    RefMan<ZAxisTransform>	zaxistransform_;

    bool			wireframedisplayed_ = false;
    bool			useneighbors_ = true;
};

} // namespace visBase
