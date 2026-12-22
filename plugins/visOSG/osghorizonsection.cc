/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osghorizonsection.h"

#include "mousecursor.h"
#include "thread.h"
#include "threadwork.h"
#include "vishordatahandler.h"
#include "vishorizontexturehandler.h"
#include "osghorizonsectiontile.h"
#include "osghorizonsectiontileglue.h"
#include "osghortilescreatorandupdator.h"
#include "osghorthreadworks.h"
#include "osgnodebundle.h"
#include "osgtexturechannels.h"
#include "visosg.h"
#include "vistransform.h"
#include <osgGeo/LayeredTexture>
#include <osg/Group>
#include <osg/Switch>
#include <osgUtil/CullVisitor>

namespace visBase
{
class TileCoordinatesUpdator: public ParallelTask
{
public:
    TileCoordinatesUpdator(OSGHorizonSection* hrsecion, const od_int64 size,
		         const Transformation* trans, bool transback= false);

    od_int64	totalNr() const override { return totaltiles_; }

protected:
    bool	doWork(od_int64 start,od_int64 stop,int) override;
    od_int64	nrIterations() const override { return totaltiles_; }

private:
    void	updateCoordinates(HorizonSectionTile*);
    OSGHorizonSection*		hrsection_;
    Threads::Atomic<od_int64>	totaltiles_;
    ConstRefMan<Transformation>	transform_;
    bool			transback_;
};


TileCoordinatesUpdator::TileCoordinatesUpdator( OSGHorizonSection* hrsecion,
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


void TileCoordinatesUpdator::updateCoordinates( HorizonSectionTile* tile )
{
    if ( !tile ) return;
    const int nrcoords = hrsection_->nrcoordspertileside_*
			 hrsection_->nrcoordspertileside_;

    osg::Vec3Array* vertices = mGetOsgVec3Arr( tile->getOsgVertexArray() );
    osg::Vec3Array* normals = mGetOsgVec3Arr( tile->getNormals() );

    for ( int idx=0; idx<nrcoords; idx++ )
    {
	if ( !mIsOsgVec3Def((*vertices)[idx]) )
	    continue;

	Coord3 pos = Conv::to<Coord3>( (*vertices)[idx] );
	if ( !transback_ )
	{
	    transform_->transform( pos );
	    tile->computeNormal( idx, (*normals)[idx] );
	}
	else
	    transform_->transformBack( pos );

	(*vertices)[idx] = Conv::to<osg::Vec3f>(pos);

	if ( !transback_ && mIsOsgVec3Def((*vertices)[idx]) )
	    tile->bbox_.expandBy( (*vertices)[idx] );
    }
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
{
    updater_.updateTiles( &gpids_, 0 );
    return true;
}

    TypeSet<GeomPosID> gpids_;
    HorTilesCreatorAndUpdator& updater_;
};


class OSGHorizonSection::TextureCallbackHandler :
				    public osgGeo::LayeredTexture::Callback
{
public:
    TextureCallbackHandler( OSGHorizonSection& section )
	: horsection_( section )
    {}

    void requestRedraw() const override	{ horsection_.forceRedraw(); }

protected:
    OSGHorizonSection&		horsection_;
};


class OSGHorizonSection::NodeCallbackHandler : public osg::NodeCallback
{
public:
    NodeCallbackHandler( OSGHorizonSection* section );
    void operator()(osg::Node* node, osg::NodeVisitor* nv) override;

protected:
    const osg::Vec3 getProjectionDirection( const osgUtil::CullVisitor* );
    bool eyeChanged( const osg::Vec3 );

    OSGHorizonSection* hrsection_;
    osg::Vec3 projectiondirection_;
    int initialtimes_;
};


OSGHorizonSection::NodeCallbackHandler::NodeCallbackHandler(
						OSGHorizonSection* hrsection )
    : hrsection_( hrsection )
    , projectiondirection_( osg::Vec3( 0,0,0 ) )
    , initialtimes_( 0 )
{
}


void OSGHorizonSection::NodeCallbackHandler::operator()( osg::Node* node,
						      osg::NodeVisitor* nv )
{
    hrsection_->executePendingUpdates();

    if( nv->getVisitorType()==osg::NodeVisitor::UPDATE_VISITOR )
    {
	hrsection_->forceRedraw( false );

	if ( hrsection_->getOsgTexture()->needsRetiling() )
	{
	    hrsection_->getOsgTexture()->reInitTiling();
	    hrsection_->hortexturehandler_->updateTileTextureOrigin();
	}
    }
    else if( nv->getVisitorType()==osg::NodeVisitor::CULL_VISITOR )
    {
	if ( hrsection_->tiles_.info().getTotalSz()==0 )
	    return;

	osgUtil::CullVisitor* cv = dynamic_cast<osgUtil::CullVisitor*>(nv);
	const osg::Vec3 projectiondirection = getProjectionDirection( cv );

	if ( hrsection_->getOsgTexture()->getSetupStateSet() )
	    cv->pushStateSet( hrsection_->getOsgTexture()->getSetupStateSet() );

	if( hrsection_->forceupdate_ || eyeChanged( projectiondirection ) ||
	    initialtimes_<cMinInitialTimes )
	 // during initialization, we update two times,first time is lowest
	 // resolution, second is current resolution
	{
	    const osg::CullStack* cs = dynamic_cast<osg::CullStack*>(nv);
	    hrsection_->updateAutoResolution( cs );
	    hrsection_->updatePrimitiveSets();
	    projectiondirection_ = projectiondirection;
	    if ( initialtimes_ < cMinInitialTimes )
	    {
		initialtimes_++;
		hrsection_->forceRedraw( true );
	    }

	}

	traverse( node,nv );
	if ( hrsection_->getOsgTexture()->getSetupStateSet() )
	    cv->popStateSet();
    }
}


const osg::Vec3 OSGHorizonSection::NodeCallbackHandler::getProjectionDirection(
					    const osgUtil::CullVisitor* cv )
{
     osg::Vec3 projectiondirection( 0, 0, 0 );
     if ( cv )
	projectiondirection = cv->getEyePoint();

     return projectiondirection;
}


bool OSGHorizonSection::NodeCallbackHandler::eyeChanged( const osg::Vec3 projdir )
{
    bool retval = projdir!=projectiondirection_ ? true : false;
    initialtimes_ = retval ? 0 : initialtimes_;
    return retval;
}


OSGHorizonSection::OSGHorizonSection()
    : HorizonSection(sKeyOSGBackend())
    , tiles_(0,0)
    , osghorizon_(new osg::Group)
{
    ref();
    hortexturehandler_ = new HorizonTextureHandler( this );
    getOsgTexture()->setTextureSizePolicy( osgGeo::LayeredTexture::AnySize );
    hortilescreatorandupdator_ = new HorTilesCreatorAndUpdator( this );
    setLockable();
    refOsgPtr( osghorizon_ );

    nodecallbackhandler_ = new NodeCallbackHandler( this );
    refOsgPtr( nodecallbackhandler_ );
    osghorizon_->setCullCallback( nodecallbackhandler_ );
    texturecallbackhandler_ = new TextureCallbackHandler( *this );
    refOsgPtr( texturecallbackhandler_ );
    getOsgTexture()->addCallback( texturecallbackhandler_ );

    OSGNodeBundleGroup::addChildNode( *this, osghorizon_ );
    OSGNodeBundleGroup::addChildNode( *this,
		OSGNodeBundle::node(*hortexturehandler_->getChannels()) );
    queueid_ = Threads::WorkManager::twm().addQueue(
	       Threads::WorkManager::Manual, "HorizonSection" );
    unRefNoDelete();
}


OSGHorizonSection::~OSGHorizonSection()
{
    detachAllNotifiers();

    getOsgTexture()->removeCallback( texturecallbackhandler_ );
    unRefOsgPtr( texturecallbackhandler_ );

    forceRedraw( false );
    osghorizon_->setCullCallback( nullptr );
    unRefOsgPtr( nodecallbackhandler_ );

    Threads::WorkManager::twm().removeQueue( queueid_, false );
    stopTileTesselation();

    unRefOsgPtr( osghorizon_ );
    HorizonSectionTile** tileptrs = tiles_.getData();
    for ( int idx=0; idx<tiles_.info().getTotalSz(); idx++ )
    {
	if ( !tileptrs[idx] )
	    continue;

	writeLock();
	OSGNodeBundleGroup::removeChildNode( *this, tileptrs[idx]->osgswitchnode_ );
	delete tileptrs[idx];
	writeUnLock();
    }
}


void OSGHorizonSection::stopTileTesselation()
{
    HorizonSectionTile** tileptrs = tiles_.getData();
    if ( !tileptrs )
	return;

    for ( int idx=0; idx<tiles_.info().getTotalSz(); idx++ )
    {
	if ( !tileptrs[idx] )
	    continue;

	Threads::WorkManager::twm().removeQueue(
				tileptrs[idx]->tesselationqueueid_, false );
    }
}


void OSGHorizonSection::applyForceRedraw( bool yn )
{
    Threads::Locker lckr( redrawlock_, Threads::Locker::WriteLock );
    if ( isredrawing_ != yn )
    {
	isredrawing_ = yn;
	osghorizon_->setUpdateCallback( yn ? nodecallbackhandler_ : 0 );
    }
}

void OSGHorizonSection::removeAllTiles()
{
    Threads::WorkManager::twm().emptyQueue( queueid_, true );
    stopTileTesselation();

    HorizonSectionTile** tileptrs = tiles_.getData();
    for ( int idx=0; idx<tiles_.info().getTotalSz(); idx++ )
    {
	if ( !tileptrs[idx] )
	    continue;

	writeLock();
	OSGNodeBundleGroup::removeChildNode( *this,
					    tileptrs[idx]->osgswitchnode_ );
	delete tileptrs[idx];
	tileptrs[idx] = nullptr;
	writeUnLock();
    }
}


void OSGHorizonSection::applyDisplayTransformation( const mVisTrans* nt )
{
    if ( transformation_.ptr() == nt )
	return;

    HorizonSectionTile** tileptrs = tiles_.getData();

    if ( transformation_ )
    {
	if ( tileptrs && tiles_.info().getTotalSz()>0 )
	{
	    spinlock_.lock();
	    TileCoordinatesUpdator backupdator(
		this, od_int64(tiles_.info().getTotalSz()),
		transformation_.ptr(), true );
	    backupdator.execute();
	    spinlock_.unLock();
	}
    }

    transformation_ = nt;
    if ( (transformation_ && tileptrs) || (tiles_.info().getTotalSz()>0) )
    {
	for ( int idx=0; idx<tiles_.info().getTotalSz(); idx++ )
	    if ( tileptrs[idx] ) tileptrs[idx]->bbox_.init();
	spinlock_.lock();
	TileCoordinatesUpdator forwardupdator( this,
					od_int64(tiles_.info().getTotalSz()),
					transformation_.ptr(),false );
	forwardupdator.execute();
	spinlock_.unLock();
    }

    for ( int idx=0; idx<tiles_.info().getTotalSz(); idx++ )
    {
	if ( tileptrs[idx] )
	{
	    tileptrs[idx]->righttileglue_->setDisplayTransformation(
		transformation_.ptr() );
	    tileptrs[idx]->bottomtileglue_->setDisplayTransformation(
		transformation_.ptr() );
	    tileptrs[idx]->dirtyGeometry();
	}
    }
}


HorizonSectionTile* OSGHorizonSection::getTile( int idx )
{
    HorizonSectionTile** tileptrs = tiles_.getData();
    if ( !tileptrs || (idx>=tiles_.info().getTotalSz()) )
	return nullptr;
    return tileptrs[idx];
}


void OSGHorizonSection::applyWireframeColor( OD::Color col )
{
    HorizonSectionTile** tileptrs = tiles_.getData();
    spinlock_.lock();
    for ( int idx=0; idx<tiles_.info().getTotalSz(); idx++ )
    {
	if ( tileptrs[idx] )
	    tileptrs[idx]->setWireframeColor( col );
    }
    spinlock_.unLock();
}


void OSGHorizonSection::applyGeometryTypeDisplay( GeometryType type, bool yn )
{
    HorizonSectionTile** tileptrs = tiles_.getData();
    const int tilesz = tiles_.info().getTotalSz();

    Threads::MutexLocker renderemutex( updatelock_ );
    for ( int idx=0; idx<tilesz; idx++ )
	if ( tileptrs[idx] ) tileptrs[idx]->enableGeometryTypeDisplay(
	    type, yn );

    wireframedisplayed_ = ( ( type == WireFrame ) && yn ) ?
			    true : false;

}


void OSGHorizonSection::applyLineWidth( int width )
{
    linewidths_ = width;
    HorizonSectionTile** tileptrs = tiles_.getData();
    spinlock_.lock();
    for ( od_uint64 idx=0; idx<tiles_.info().getTotalSz(); idx++ )
    {
	if ( tileptrs[idx] )
	    tileptrs[idx]->setLineWidth( width );
    }
    spinlock_.unLock();
}


void OSGHorizonSection::applySurfaceChange( const TypeSet<GeomPosID>* gpids,
					    TaskRunner* tr )
{
    if ( !gpids || !tiles_.info().getSize(0) || !tiles_.info().getSize(1) )
	hortilescreatorandupdator_->createAllTiles( tr );
    else
    {
	if ( isVisualizationThread() )
	    hortilescreatorandupdator_->updateTiles( gpids, tr );
	else
	{
	    HorizonSectionUpdater* updtask =
		new HorizonSectionUpdater(*hortilescreatorandupdator_,*gpids);
	    Threads::WorkManager::twm().addWork(
		Threads::Work(*updtask,true), 0, queueid_ );
	}
    }
}


void OSGHorizonSection::applyResolution( char res, TaskRunner* tr )
{
    desiredresolution_ = res;
    MouseCursorChanger cursorchanger( MouseCursor::Wait );

    hortilescreatorandupdator_->setFixedResolution( desiredresolution_, tr );
    updatePrimitiveSets();
    setUpdateVar( forceupdate_, true );
}


void OSGHorizonSection::updateAutoResolution( const osg::CullStack* cs )
{
    if ( desiredresolution_ == -1 )
	hortilescreatorandupdator_->updateTilesAutoResolution( cs );
}


void OSGHorizonSection::applyPrimitiveSets()
{
    hortilescreatorandupdator_->updateTilesPrimitiveSets();
}


void OSGHorizonSection::applyTextureHandler(
				HorizonTextureHandler& hortexhandler )
{
    getOsgTexture()->removeCallback( texturecallbackhandler_ );
    hortexturehandler_ = &hortexhandler;
    getOsgTexture()->addCallback( texturecallbackhandler_ );

    hortexturehandler_->setHorizonSection( *this );
}


int OSGHorizonSection::nrTilesImpl() const
{
    return tiles_.info().getTotalSz();
}


bool OSGHorizonSection::checkTileIndex( int tidx ) const
{
    const bool szok = tidx<tiles_.info().getTotalSz();
    const bool dataok = tiles_.getData();
    const bool tiledataok = tiles_.getData()[tidx];
    return szok && dataok && tiledataok;
}


const unsigned char* OSGHorizonSection::textureDataImpl(
				int tileidx, int& width, int& height ) const
{
    const osgGeo::LayeredTexture* texture = getOsgTexture();
    const osg::Image* entireimg =
			getNonConst( *texture ).getCompositeTextureImage();
    if ( !entireimg )
	return nullptr;

    width = entireimg->s();
    height = entireimg->t();

    return entireimg->data();
}


int OSGHorizonSection::texturePixelSizeInBitsImpl() const
{
    const osgGeo::LayeredTexture* texture = getOsgTexture();
    const osg::Image* entireimg =
			getNonConst( *texture ).getCompositeTextureImage();
    if ( !entireimg )
	return 0;

    return entireimg->getPixelSizeInBits();
}


bool OSGHorizonSection::tileTextureCoordinatesImpl(
	int tileidx, TypeSet<Coord>& coords ) const
{
    if ( !checkTileIndex(tileidx) )
	return false;

    return tiles_.getData()[tileidx]->getResolutionTextureCoordinates(coords);
}


void OSGHorizonSection::updateTileTextureOrigin()
{
    const float tilesize = nrcoordspertileside_ - 1;

    for ( int idx=0; idx<tiles_.info().getSize(0); idx++ )
    {
	for ( int idy=0; idy<tiles_.info().getSize(1); idy++ )
	{
	    HorizonSectionTile* tile = tiles_.get( idx, idy );
	    if ( !tile )
		continue;

	    Coord origin( tile->origin_.col(), tile->origin_.row() );
            origin.x_ -= texturecolrg_.start_;
            origin.y_ -= texturerowrg_.start_;

	    if ( texturecolrg_.step_ )
                origin.x_ /= texturecolrg_.step_;

	    if ( texturerowrg_.step_ )
                origin.y_ /= texturerowrg_.step_;

	    tile->setTexture( origin, origin+Coord(tilesize,tilesize) );
	}
    }
}


const osgGeo::LayeredTexture* OSGHorizonSection::getOsgTexture() const
{
    return dCast( const OSGTextureChannels*, hortexturehandler_->getChannels() )
		->getOsgTexture();
}


osgGeo::LayeredTexture* OSGHorizonSection::getOsgTexture()
{
    return dCast( OSGTextureChannels*, hortexturehandler_->getChannels() )
		->getOsgTexture();
}


HorizonTileTesselatorImpl* OSGHorizonSection::createTesselatorImpl(
							char res ) const
{
    return new OSGHorizonTileResolutionTesselator( *this, res );
}


} // namespace visBase
