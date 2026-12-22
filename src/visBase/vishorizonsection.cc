/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vishorizonsection.h"

#include "binidsurface.h"
#include "datapointset.h"
#include "survinfo.h"
#include "threadwork.h"
#include "vishordatahandler.h"
#include "vishorizontexturehandler.h"
#include "vistransform.h"

mCreateBackendFactoryEntry( visBase::HorizonSection );

namespace visBase
{
HorizonSection::HorizonSection( const char* backendkey )
    : VisualObjectImpl( backendkey, false )
    , origin_(0,0)
    , displayrrg_(-1,-1,0)
    , displaycrg_(-1,-1,0)
    , texturerowrg_(0,mUdf(int),1)
    , texturecolrg_(0,mUdf(int),1)
    , desiredresolution_(cNoneResolution)
    , tesselationlock_(false)
{
    hordatahandler_ = new HorizonSectionDataHandler( this );
}


HorizonSection::~HorizonSection()
{}


void HorizonSection::setDisplayTransformation( const mVisTrans* nt )
{
    applyDisplayTransformation( nt );
}


void HorizonSection::setResolution( char res, TaskRunner* tr )
{
    applyResolution( res, tr );
}


void HorizonSection::setWireframeColor( OD::Color col )
{
    applyWireframeColor( col );
}


void HorizonSection::setLineWidth( int width )
{
    applyLineWidth( width );
}


void HorizonSection::enableGeometryTypeDisplay( GeometryType type, bool yn )
{
    applyGeometryTypeDisplay( type, yn );
}


void HorizonSection::forceRedraw( bool yn )
{
    applyForceRedraw( yn );
}


void HorizonSection::updatePrimitiveSets()
{
    applyPrimitiveSets();
}


void HorizonSection::setTextureHandler( HorizonTextureHandler& handler )
{
    applyTextureHandler( handler );
}


int HorizonSection::getNrTiles() const
{
    return nrTilesImpl();
}


const unsigned char* HorizonSection::getTextureData( int tileidx,
						      int& width, int& height ) const
{
    return textureDataImpl( tileidx, width, height );
}


bool HorizonSection::getTileTextureCoordinates( int tileidx,
						TypeSet<Coord>& coords ) const
{
    return tileTextureCoordinatesImpl( tileidx, coords );
}


int HorizonSection::getTexturePixelSizeInBits() const
{
    return texturePixelSizeInBitsImpl();
}


bool HorizonSection::executePendingUpdates()
{
    return Threads::WorkManager::twm().executeQueue( queueid_ );
}


void HorizonSection::setUpdateVar( bool& variable, bool yn )
{
    if ( yn )
	forceRedraw( true );

    variable = yn;
}

void HorizonSection::configSizeParameters()
{
    nrcoordspertileside_ = cNumberNodePerTileSide;
    nrhorsectnrres_ = cMaximumResolution;
    tilesidesize_ = nrcoordspertileside_ - 1;
    lowestresidx_ = nrhorsectnrres_-1;

    totalnormalsize_ = 0;
    for ( char res=0; res<nrhorsectnrres_; res++ )
    {
	spacing_ += !res ? 1 : 2 * spacing_[res-1];
	normalsidesize_ += tilesidesize_ / spacing_[res] + 1;
	nrcells_ += ( normalsidesize_[res] - (res ? 1 : 0) ) *
			( normalsidesize_[res] - (res ? 1 : 0) );
	normalstartidx_ += totalnormalsize_;
	totalnormalsize_ += normalsidesize_[res] * normalsidesize_[res];
    }
}


void HorizonSection::setSurface( Geometry::BinIDSurface* surf, bool connect,
				 TaskRunner* tr )
{
    if ( !surf )
	return;

    if ( connect )
    {
	geometry_ = surf;
	mAttachCB( geometry_->movementnotifier,
					    HorizonSection::surfaceChangeCB );
	mAttachCB( geometry_->nrpositionnotifier,
					    HorizonSection::surfaceChangeCB );
    }

    configSizeParameters();
    rowdistance_ = geometry_->rowRange().step_*SI().inlDistance();
    coldistance_ = geometry_->colRange().step_*SI().crlDistance();
    surfaceChange( 0, tr );
}

void HorizonSection::setDisplayRange( const StepInterval<int>& rrg,
				      const StepInterval<int>& crg )
{
    if ( rrg.isUdf() || crg.isUdf() || (displayrrg_==rrg && displaycrg_==crg) )
	return;

    removeAllTiles();

    userchangedisplayrg_ = true;
    displayrrg_ = rrg;
    displaycrg_ = crg;
    origin_ = RowCol( displayrrg_.start_, displaycrg_.start_ );
    rowdistance_ = displayrrg_.step_*SI().inlDistance();
    coldistance_ = displaycrg_.step_*SI().crlDistance();

    configSizeParameters();
    surfaceChange( 0, 0 );

    setResolution( desiredresolution_, 0 );
}


void HorizonSection::setTextureRange( const StepInterval<int>& rowrg,
				      const StepInterval<int>& colrg )
{
    texturerowrg_ = rowrg;
    texturecolrg_ = colrg;
}


StepInterval<int> HorizonSection::displayedRowRange() const
{
   if ( userchangedisplayrg_ )
       return displayrrg_;

   if ( geometry_ )
       return geometry_->rowRange();

   return StepInterval<int>(0, 0, 0);
}


StepInterval<int> HorizonSection::displayedColRange() const
{
   if ( userchangedisplayrg_ )
       return displaycrg_;

   if ( geometry_ )
       return geometry_->colRange();

   return StepInterval<int>(0, 0, 0);
}


void HorizonSection::surfaceChangeCB( CallBacker* cb )
{
    mCBCapsuleUnpack( const TypeSet<GeomPosID>*, gpids, cb );
    if ( !gpids )
	return;

    updatelock_.lock();
    surfaceChange( gpids, 0 );
    updatelock_.unLock();
}

char HorizonSection::currentResolution() const
{
    return desiredresolution_;
}


char  HorizonSection::nrResolutions() const
{
    return nrhorsectnrres_;
}


const mVisTrans* HorizonSection::getDisplayTransformation() const
{
    return transformation_.ptr();
}

void HorizonSection::turnOsgOn( bool yn )
{
    turnOn( yn );
}


void HorizonSection::surfaceChange( const TypeSet<GeomPosID>* gpids,
				    TaskRunner* tr )
{
    if ( !geometry_ || !geometry_->getArray() )
	return;

    if ( hordatahandler_->zaxistransform_ &&
	hordatahandler_->zaxistransformvoi_!=-1 )
    {
	updateZAxisVOI();
	if ( !hordatahandler_->zaxistransform_->loadDataIfMissing(
	      hordatahandler_->zaxistransformvoi_,tr) )
	    return;
    }

    applySurfaceChange( gpids, tr );
}


void HorizonSection::setZAxisTransform( ZAxisTransform* zt, TaskRunner* )
{
    if ( !hordatahandler_ )
	return;

    hordatahandler_->setZAxisTransform( zt );

    zaxistransform_ = zt;

    if ( geometry_ )
    {
	CBCapsule<const TypeSet<GeomPosID>*> caps( 0, geometry_ );
	surfaceChangeCB( &caps );
    }
}


const ZAxisTransform* HorizonSection::getZAxisTransform() const
{
    return zaxistransform_.ptr();
}


ZAxisTransform* HorizonSection::getZAxisTransform()
{
    return zaxistransform_.ptr();
}


void HorizonSection::updateZAxisVOI()
{
    hordatahandler_->updateZAxisVOI();
}


void HorizonSection::getDataPositions( DataPointSet& res, double zshift,
    int sid, TaskRunner* tr ) const
{
    hordatahandler_->generatePositionData( res, zshift, sid );
}


void HorizonSection::setColTabSequence(int channel, const ColTab::Sequence& se)
{
    hortexturehandler_->setColTabSequence( channel , se );
}


const ColTab::Sequence* HorizonSection::getColTabSequence( int channel ) const
{
    return hortexturehandler_->getColTabSequence( channel );
}


void HorizonSection::setColTabMapperSetup( int channel,
    const ColTab::MapperSetup& mapper, TaskRunner* tr )
{
    hortexturehandler_->setColTabMapperSetup( channel, mapper, tr );
}


const ColTab::MapperSetup* HorizonSection::getColTabMapperSetup( int ch ) const
{
    return hortexturehandler_->getColTabMapperSetup( ch );
}


const TypeSet<float>* HorizonSection::getHistogram( int ch ) const
{
    return hortexturehandler_->getHistogram( ch );
}


void HorizonSection::setTransparency( int ch, unsigned char yn )
{
    hortexturehandler_->setTransparency( ch, yn );
}


unsigned char HorizonSection::getTransparency( int ch ) const
{
    return hortexturehandler_->getTransparency( ch );
}


void HorizonSection::inValidateCache( int channel )
{
    hortexturehandler_->inValidateCache( channel );
}


const BinIDValueSet* HorizonSection::getCache( int channel ) const
{
    return hortexturehandler_->getCache( channel );
}


void HorizonSection::setTextureData( int channel, const DataPointSet* dpset,
    int sid, TaskRunner* tr )
{
    hortexturehandler_->setTextureData( channel, sid,  dpset );
}


const TextureChannels* HorizonSection::getChannels() const
{
    return hortexturehandler_->getChannels();
}


TextureChannels* HorizonSection::getChannels()
{
    return hortexturehandler_->getChannels();
}


void HorizonSection::setChannels2RGBA( TextureChannel2RGBA* t )
{
    hortexturehandler_->setChannels2RGBA( t );
}


TextureChannel2RGBA* HorizonSection::getChannels2RGBA()
{
    return hortexturehandler_->getChannels2RGBA();
}


const TextureChannel2RGBA* HorizonSection::getChannels2RGBA() const
{
    return hortexturehandler_->getChannels2RGBA();
}


void HorizonSection::useChannel( bool yn )
{
    hortexturehandler_->useChannel( yn );
}


int HorizonSection::nrChannels() const
{
    return hortexturehandler_->nrChannels();
}


void HorizonSection::addChannel()
{
    hortexturehandler_->addChannel();
}


void HorizonSection::removeChannel( int channelidx )
{
    hortexturehandler_->removeChannel( channelidx );
}


void HorizonSection::swapChannels( int channel0, int channel1 )
{
    hortexturehandler_->swapChannels( channel0, channel1 );
}


int HorizonSection::nrVersions( int channel ) const
{
    return hortexturehandler_->nrVersions( channel );
}


void HorizonSection::setNrVersions( int channel, int nrvers )
{
    hortexturehandler_->setNrVersions( channel, nrvers);
}


int HorizonSection::activeVersion( int channel ) const
{
    return hortexturehandler_->activeVersion( channel );
}


void HorizonSection::selectActiveVersion( int channel, int version )
{
    hortexturehandler_->selectActiveVersion( channel, version );
}

HorizonTextureHandler& HorizonSection::getTextureHandler()
{
    return *hortexturehandler_;
}


void HorizonSection::setUsingNeighborsInIsolatedLine( bool usingneigbors )
{
    useneighbors_ = usingneigbors;
}


bool HorizonSection::usingNeighborsInIsolatedLine() const
{
    return useneighbors_;
}

} // namespace visBase
