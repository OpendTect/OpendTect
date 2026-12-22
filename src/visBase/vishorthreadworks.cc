/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vishorthreadworks.h"
#include "vishorizonsection.h"

namespace visBase
{

HorizonTileTesselatorImpl::HorizonTileTesselatorImpl()
{}


HorizonTileTesselatorImpl::~HorizonTileTesselatorImpl()
{}


void HorizonTileTesselatorImpl::setTask( HorizonTileResolutionTesselator& task )
{
    task_ = &task;
}


bool HorizonTileTesselatorImpl::continueWork()
{
    return task_->continueWork();
}


void HorizonTileTesselatorImpl::addTileDone()
{
    task_->addTileDone();
}


HorizonTileResolutionTesselator::HorizonTileResolutionTesselator(
    const HorizonSection* section, char res )
    : impl_( section ? section->createTesselatorImpl(res) : nullptr )
{
    if ( impl_ )
	impl_->setTask( *this );

    setName( "Horizon resolution tessellation" );
}


HorizonTileResolutionTesselator::~HorizonTileResolutionTesselator()
{
    delete impl_;
}


uiString HorizonTileResolutionTesselator::uiNrDoneText() const
{
    return tr("Parts completed");
}


uiString HorizonTileResolutionTesselator::uiMessage() const
{
    return tr("Tessellating horizon");
}


bool HorizonTileResolutionTesselator::getTileCoordinates( int idx,
				TypeSet<Coord3>& coords ) const
{
    return impl_ ? impl_->getTileCoordinates( idx, coords ) : false;
}


bool HorizonTileResolutionTesselator::getTileNormals( int idx,
				TypeSet<Coord3>& normals ) const
{
    return impl_ ? impl_->getTileNormals( idx, normals ) : false;
}


bool HorizonTileResolutionTesselator::getTilePrimitiveSet( int idx,
				TypeSet<int>& ps, GeometryType type ) const
{
    return impl_ ? impl_->getTilePrimitiveSet( idx, ps, type ) : false;
}


od_int64 HorizonTileResolutionTesselator::nrIterations() const
{
    return impl_ ? impl_->nrIterations() : 0;
}


bool HorizonTileResolutionTesselator::doPrepare( int nrthreads )
{
    return impl_ ? impl_->doPrepare( nrthreads ) : false;
}


bool HorizonTileResolutionTesselator::doWork( od_int64 start, od_int64 stop,
					      int thread )
{
    return impl_ ? impl_->doWork( start, stop, thread ) : false;
}


bool HorizonTileResolutionTesselator::doFinish( bool success )
{
    return impl_ ? impl_->doFinish( success ) : false;
}

} // namespace visBase
