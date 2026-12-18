#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

// this header file only be used in the classes related to Horzonsection .
// don't include it in somewhere else !!!

#include "visbasemod.h"

#include "paralleltask.h"
#include "position.h"
#include "vishorizonsectiondef.h"

namespace visBase
{
class HorizonSection;
class HorizonTileResolutionTesselator;


/* The OSG side fills this in. HorizonTileResolutionTesselator forwards to it. */

mExpClass(visBase) HorizonTileTesselatorImpl
{
public:
    virtual		~HorizonTileTesselatorImpl();

    virtual od_int64	nrIterations() const				= 0;
    virtual bool	doPrepare(int)					= 0;
    virtual bool	doWork(od_int64,od_int64,int)			= 0;
    virtual bool	doFinish(bool)					= 0;
    virtual bool	getTileCoordinates(int,TypeSet<Coord3>&) const	= 0;
    virtual bool	getTileNormals(int,TypeSet<Coord3>&) const	= 0;
    virtual bool	getTilePrimitiveSet(int,TypeSet<int>&,
					    GeometryType) const		= 0;

protected:
			HorizonTileTesselatorImpl();

    void		setTask(HorizonTileResolutionTesselator&);
    bool		continueWork();
    void		addTileDone();

private:

    HorizonTileResolutionTesselator* task_	= nullptr;

    friend class	HorizonTileResolutionTesselator;
};


/*!
\brief HorizonTileResolutionTesselator class is an independent usage for
tesselating coordinates, normals and primitive set of horizon tiles. it is
specifically for exporting horizon to Pdf3D in which the exported horizon has
no relation with the existing displayed horizon in coordinates, normals and
primitive set. thus we can export horizon into different resolution without
influence current displayed horizon in the secne.
note: the class doesn't do anything with texture.
*/

mExpClass(visBase) HorizonTileResolutionTesselator : public ParallelTask
{ mODTextTranslationClass(HorizonTileResolutionTesselator);
public:
			HorizonTileResolutionTesselator(const HorizonSection*,
							char res);
			~HorizonTileResolutionTesselator();

    uiString		uiMessage() const override;
    uiString		uiNrDoneText() const override;

    bool		getTileCoordinates(int,TypeSet<Coord3>&) const;
    bool		getTileNormals(int,TypeSet<Coord3>&) const;
    bool		getTilePrimitiveSet(int,TypeSet<int>&,
					    GeometryType) const;

protected:

			HorizonTileResolutionTesselator();

    od_int64		nrIterations() const override;
    bool		doPrepare(int) override;
    bool		doWork(od_int64,od_int64,int) override;
    bool		doFinish(bool) override;
    bool		continueWork()	{ return shouldContinue(); }
    void		addTileDone()	{ addToNrDone( 1 ); }

private:

    HorizonTileTesselatorImpl* impl_	= nullptr;

    friend class	HorizonTileTesselatorImpl;
};

} // namespace visBase
