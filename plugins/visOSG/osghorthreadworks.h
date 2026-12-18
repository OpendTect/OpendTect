#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

// this header file only be used in the classes related to Horzonsection .
// don't include it in somewhere else !!!

#include "visosgmod.h"

#include "objectset.h"
#include "paralleltask.h"
#include "vishorthreadworks.h"
#include "ranges.h"
#include "rowcol.h"
#include "thread.h"
#include "vishorizonsectiondef.h"
#include "zaxistransform.h"

namespace osg { class CullStack; }
namespace Geometry { class BinIDSurface; }

class BinIDSurface;


namespace visBase
{
    class HorizonSection;
    class OSGHorizonSection;
    class HorizonSectionTile;
    class HorTileSampleCache;

mExpClass(visOSG) OSGHorizonTileResolutionTesselator
				: public HorizonTileTesselatorImpl
{
public:
			OSGHorizonTileResolutionTesselator(
				const OSGHorizonSection&,char res);
			~OSGHorizonTileResolutionTesselator();

    od_int64		nrIterations() const override { return nrtiles_; }
    bool		doPrepare(int) override;
    bool		doWork(od_int64,od_int64,int) override;
    bool		doFinish(bool) override;
    bool		getTileCoordinates(int,TypeSet<Coord3>&) const override;
    bool		getTileNormals(int,TypeSet<Coord3>&) const override;
    bool		getTilePrimitiveSet(int,TypeSet<int>&,
					    GeometryType) const override;

private:

    bool		createTiles();

    ObjectSet<HorizonSectionTile> hrtiles_;
    const OSGHorizonSection*	horsection_;
    int				nrtiles_	= 0;
    char			resolution_;
    HorTileSampleCache*		cache_		= nullptr;
};


class HorizonTileRenderPreparer: public ParallelTask
{ mODTextTranslationClass(HorizonTileRenderPreparer);
public:
			HorizonTileRenderPreparer(OSGHorizonSection&,
				const osg::CullStack*,char res);
			~HorizonTileRenderPreparer();

    uiString		uiMessage() const override;
    uiString		uiNrDoneText() const override;

private:

    od_int64		nrIterations() const override { return nrtiles_; }
    od_int64		totalNr() const override { return nrtiles_ * 2; }

    bool		doPrepare(int) override;
    bool		doWork(od_int64,od_int64,int) override;
    bool		doFinish(bool) override;

    od_int64*			permutation_	= nullptr;
    HorizonSectionTile**	hrsectiontiles_;
    OSGHorizonSection&		hrsection_;
    int				nrtiles_;
    int				nrcoltiles_;
    char			resolution_;
    int				nrthreads_;
    int				nrthreadsfinishedwithres_;
    Threads::Barrier		barrier_;
    const osg::CullStack*	tkzs_;
};


class TileTesselator final : public SequentialTask
{
public:
				TileTesselator(HorizonSectionTile*,char res);

    HorizonSectionTile*		tile_;
    char			res_;
    bool			doglue_;

private:
    od_int64			totalNr() const override;
    int				nextStep() override;
};


class HorizonSectionTilePosSetup: public ParallelTask
{ mODTextTranslationClass(HorizonSectionTilePosSetup);
public:
			HorizonSectionTilePosSetup(TypeSet<RowCol>& tiles,
						   TypeSet<RowCol>& indexes,
						   OSGHorizonSection*,
						   StepInterval<int>rrg,
						   StepInterval<int>crg);
			~HorizonSectionTilePosSetup();

    uiString		uiMessage() const override;
    uiString		uiNrDoneText() const override;

    void		setTesselationResolution(char res);

private:
    od_int64		nrIterations() const override;

    bool		doPrepare(int) override;
    bool		doWork(od_int64,od_int64,int) override;
    bool		doFinish(bool) override;

    int					nrcrdspertileside_;
    char				resolution_;
    const Geometry::BinIDSurface*	geo_		= nullptr;
    StepInterval<int>			rrg_, crg_;
    RefMan<ZAxisTransform>		zaxistransform_;
    OSGHorizonSection*			horsection_;
    TypeSet<RowCol>&			hortiles_;
    TypeSet<RowCol>&			indexes_;
    HorTileSampleCache*			cache_		= nullptr;
};


class TileGlueTesselator : public SequentialTask
{
public:
				TileGlueTesselator(HorizonSectionTile*);

private:

    int				nextStep() override;
    HorizonSectionTile*		tile_;
};

} // namespace visBase
