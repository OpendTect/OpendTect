/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vishorizonsection.h"
#include "binidsurface.h"
#include "mousecursor.h"
#include "survinfo.h"
#include "threadwork.h"
#include "vishordatahandler.h"
#include "vishorizonsectiontileglue.h"
#include "vishorizontexturehandler.h"
#include "vishortilescreatorandupdator.h"
#include "vishorthreadworks.h"
#include "vistransform.h"

namespace visBase
{
class TileCoordinatesUpdator: public ParallelTask
{
public:
    TileCoordinatesUpdator(HorizonSection* hrsecion, const od_int64 size,
		         const Transformation* trans, bool transback= false);

    od_int64	totalNr() const override { return totaltiles_; }

protected:
    bool	doWork(od_int64 start,od_int64 stop,int) override;
    od_int64	nrIterations() const override { return totaltiles_; }

private:
    void	updateCoordinates(HorizonSectionTile*);
    HorizonSection*		hrsection_;
    Threads::Atomic<od_int64>	totaltiles_;
    ConstRefMan<Transformation>	transform_;
    bool			transback_;
};


TileCoordinatesUpdator::TileCoordinatesUpdator( HorizonSection* hrsecion,
    const od_int64 size, const Transformation* trans, bool transback)
    : hrsection_( hrsecion )
    , totaltiles_( size )
    , transform_( trans )
    , transback_( transback )
{}


bool TileCoordinatesUpdator::doWork( od_int64 start, od_int64 stop, int )
{
    if ( !transform_ || !hrsection_ )
	return false;

    for ( int idx=sCast(int,start); idx<=sCast(int,stop); idx++ )
    {
	HorizonSectionTile* tile = hrsection_->getTile( idx );
	updateCoordinates( tile );
    }

    return true;
}


class HorizonSectionUpdater : public Task
{
public:
HorizonSectionUpdater( HorTilesCreatorAndUpdator& upd,
		       const TypeSet<GeomPosID>& gpids )
    : gpids_(gpids)
    , updater_(upd)
{}

bool execute() override
{ updater_.updateTiles( &gpids_, 0 ); return true; }

    TypeSet<GeomPosID> gpids_;
    HorTilesCreatorAndUpdator& updater_;
};


} // namespace visBase
