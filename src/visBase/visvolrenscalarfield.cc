/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visvolrenscalarfield.h"
#include "arraynd.h"
#include "draw.h"
#include "envvars.h"
#include "genc.h"
#include "iopar.h"
#include "od_ostream.h"
#include "valseriesimpl.h"
#include "visdataman.h"
#include "ostream"
#include <stdint.h>

namespace visBase
{

mCreateBackendFactoryEntry( visBase::VolumeRenderScalarField );

bool (*VolumeRenderScalarField::shadingquery_)() = nullptr;


#define mTransparencyBendPower (100.0/255.0)
/* By nature the cloud-like transparancy of volumes tends to be responsive
   for the highest transparancies only. This setting at least guarantees that
   all discrete values of the transparency byte will be adressed at the high
   side of the transparency range after mapping the 1-100 UI slider scale. */


VolumeRenderScalarField::AttribData::AttribData()
    : datatkzs_(false)
{}


VolumeRenderScalarField::AttribData::~AttribData()
{
    clearDataCache();
    clearResizeCache();
    clearIndexCache();
}


bool VolumeRenderScalarField::AttribData::isInVolumeCache() const
{
    return indexcachestep_==4;
}


void VolumeRenderScalarField::AttribData::clearDataCache()
{
    if ( ownsdatacache_ && datacache_ )
	delete datacache_;

    datacache_ = nullptr;
    ownsdatacache_ = false;
}


void VolumeRenderScalarField::AttribData::clearResizeCache()
{
    if ( ownsresizecache_ && resizecache_ )
	delete resizecache_;

    resizecache_ = nullptr;
    ownsresizecache_ = false;
}


void VolumeRenderScalarField::AttribData::clearIndexCache()
{
    if ( ownsindexcache_ && indexcache_ )
	delete [] indexcache_;

    indexcache_ = nullptr;
    indexcachestep_ = 0;
    ownsindexcache_ = false;
}


#define mCheckAttribStore( attr ) \
    if ( attr<0 || attr>3 ) \
	return; \
    while ( !attribs_.validIdx(attr) ) \
	attribs_ += new AttribData(); \


void VolumeRenderScalarField::setRightHandSystem( bool yn )
{ isrighthandsystem_ = yn; }


bool VolumeRenderScalarField::isRightHandSystem() const
{ return isrighthandsystem_; }


void VolumeRenderScalarField::setChannels2RGBA( TextureChannel2RGBA* tc2rgba )
{
    channels2rgba_ = tc2rgba;
    isrgba_ = dCast(RGBATextureChannel2RGBA*,channels2rgba_.ptr());
    updateFragShaderType();
}


TextureChannel2RGBA* VolumeRenderScalarField::getChannels2RGBA()
{
    return channels2rgba_.ptr();
}


const TextureChannel2RGBA* VolumeRenderScalarField::getChannels2RGBA() const
{
    return channels2rgba_.ptr();
}


bool VolumeRenderScalarField::usesShading() const
{
    return useshading_;
}


VolumeRenderScalarField::VolumeRenderScalarField( const char* backendkey )
    : DataObject( backendkey )
    , isrighthandsystem_( DataObject::isRightHandSystem() )
{
    attribs_ += new AttribData();	// Need at least one for dummy returns
}


VolumeRenderScalarField::~VolumeRenderScalarField()
{}


bool VolumeRenderScalarField::isShadingSupported()
{
    return shadingquery_ ? (*shadingquery_)() : false;
}


void VolumeRenderScalarField::updateTransparencyRescaling()
{
    if ( material_ )
    {
	const float bendpower = useshading_ ? 1.0 : mTransparencyBendPower;
	material_->rescaleTransparency( bendpower );
    }
}


void VolumeRenderScalarField::setScalarField( int attr,
					      const Array3D<float>* sc,
					      bool mine, TaskRunner* tr )
{
    // for API preservation only

    TrcKeyZSampling dummy( true );
    const int nrlinesdiff = sc->info().getSize(0) - dummy.nrLines();
    dummy.hsamp_.stop_.lineNr() += nrlinesdiff * dummy.hsamp_.step_.lineNr();
    const int nrtrcsdiff = sc->info().getSize(1) - dummy.nrTrcs();
    dummy.hsamp_.stop_.trcNr() += nrtrcsdiff * dummy.hsamp_.step_.trcNr();
    const int nrzdiff = sc->info().getSize(2) - dummy.nrZ();
    dummy.zsamp_.stop_ += nrzdiff * dummy.zsamp_.step_;

    setScalarField( attr, sc, mine, dummy, tr );
}


void VolumeRenderScalarField::setScalarField( int attr,
				const Array3D<float>* sc, bool mine,
				const TrcKeyZSampling& tkzs, TaskRunner* tr )
{
    mCheckAttribStore( attr );

    attribs_[attr]->clearDataCache();
    attribs_[attr]->clearResizeCache();

    if ( !sc )
	return;

    if ( sc->info().getSize(0)!=tkzs.nrLines() ||
	 sc->info().getSize(1)!=tkzs.nrTrcs() ||
	 sc->info().getSize(2)!=tkzs.nrZ() )
    {
	pErrMsg( "Unexpected volume data sampling mismatch" );
	return;
    }

    const TrcKeyZSampling oldmatkzs = getMultiAttribTrcKeyZSampling();

    attribs_[attr]->ownsdatacache_ = mine;
    attribs_[attr]->datacache_ = sc->getStorage();
    attribs_[attr]->datatkzs_ = tkzs;

    if ( !attribs_[attr]->datacache_ || !attribs_[attr]->datacache_->arr() )
    {
	MultiArrayValueSeries<float,float>* myvalser =
		    new MultiArrayValueSeries<float,float>( tkzs.totalNr() );

	if ( !myvalser || !myvalser->isOK() )
	    delete myvalser;
	else
	{
	    sc->getAll( *myvalser );

	    attribs_[attr]->datacache_ = myvalser;
	    attribs_[attr]->ownsdatacache_ = true;
	}
    }

    if ( oldmatkzs != getMultiAttribTrcKeyZSampling() )
    {
	for ( int attridx=0; attridx<attribs_.size(); attridx++ )
	{
	    // Reset datatkzs_ now. In case sc==0, the old datatkzs_ is kept
	    // until a multi-attrib resizecache_ update is needed anyway.
	    if ( !attribs_[attr]->datacache_ )
		attribs_[attr]->datatkzs_.setEmpty();
	}
    }

    if ( oldmatkzs == getMultiAttribTrcKeyZSampling() )
	updateResizeCache( attr, tr );
    else
    {
	for ( int attridx=0; attridx<attribs_.size(); attridx++ )
	    updateResizeCache( attridx, tr );

	updateVolumeSlicing();
    }
}

class VolumeDataResizer : public ParallelTask
{
public:
VolumeDataResizer(const ValueSeries<float>& in,const TrcKeyZSampling& intkzs,
		  ValueSeries<float>& out,const TrcKeyZSampling& outtkzs)
    : in_( in )
    , intkzs_( intkzs )
    , out_( out )
    , outtkzs_( outtkzs )
{
    out_.setAll( mUdf(float) );
    worktkzs_ = outtkzs;
    worktkzs_.limitTo( intkzs, true );
    totalnr_ = worktkzs_.hsamp_.totalNr();
}

od_int64 nrIterations() const override		{ return totalnr_; }

bool doWork( od_int64 start, od_int64 stop, int threadidx ) override
{
    // TODO: sysMemCopy if possible & trilinear interpolation if necessary

    for ( od_int64 idx=start; idx<=stop; idx++ )
    {
	const BinID bid = worktkzs_.hsamp_.atIndex( idx );
	const int outinlidx = outtkzs_.hsamp_.lineIdx( bid.inl() );
	const int outcrlidx = outtkzs_.hsamp_.trcIdx( bid.crl() );
	const int outoffset =
		    (outcrlidx + outinlidx*outtkzs_.nrTrcs()) * outtkzs_.nrZ();

	const int nearestinl = bid.lineNr() + intkzs_.hsamp_.step_.lineNr()/2;
	const int ininlidx = intkzs_.hsamp_.lineIdx( nearestinl );
	const int nearestcrl = bid.trcNr() + intkzs_.hsamp_.step_.trcNr()/2;
	const int incrlidx = intkzs_.trcIdx( nearestcrl );
	const int inoffset =
		    (incrlidx + ininlidx*intkzs_.nrTrcs()) * intkzs_.nrZ();

	for ( int idz=0; idz<worktkzs_.nrZ(); idz++ )
	{
	    const float zval = worktkzs_.zsamp_.atIndex( idz );
	    const int inzidx = intkzs_.zsamp_.nearestIndex( zval );
	    const int outzidx = outtkzs_.zsamp_.nearestIndex( zval );

	    const float datavalue = in_.value( inoffset + inzidx );
	    out_.setValue( outoffset + outzidx, datavalue );
	}
    }
    return true;
}

protected:
    const ValueSeries<float>&	in_;
    const TrcKeyZSampling&	intkzs_;
    ValueSeries<float>&		out_;
    const TrcKeyZSampling&	outtkzs_;
    TrcKeyZSampling		worktkzs_;
    od_int64			totalnr_;
};


void VolumeRenderScalarField::updateResizeCache( int attr, TaskRunner* tr )
{
    mCheckAttribStore( attr );

    attribs_[attr]->clearResizeCache();

    if ( !attribs_[attr]->datacache_ )
	return;

    const TrcKeyZSampling matkzs = getMultiAttribTrcKeyZSampling();
    if ( attribs_[attr]->datatkzs_ == matkzs )
	attribs_[attr]->resizecache_ = attribs_[attr]->datacache_;
    else
    {
	MultiArrayValueSeries<float,float>* myvalser =
		    new MultiArrayValueSeries<float,float>( matkzs.totalNr() );
	VolumeDataResizer resizer( *attribs_[attr]->datacache_,
				   attribs_[attr]->datatkzs_,
				   *myvalser, matkzs );
	resizer.execute();
	attribs_[attr]->resizecache_ = myvalser;
	attribs_[attr]->ownsresizecache_ = true;
    }


    //TODO: if 8-bit data & some flags, use data itself
    if ( attribs_[attr]->mapper_.setup_.type_!=ColTab::MapperSetup::Fixed )
	clipData( attr, tr );

    makeIndices( attr, false, tr );
}


TrcKeyZSampling VolumeRenderScalarField::getMultiAttribTrcKeyZSampling() const
{
    TrcKeyZSampling res( false );

    for ( int attr=0; attr<attribs_.size(); attr++ )
    {
	const TrcKeyZSampling& tkzs = attribs_[attr]->datatkzs_;
	if ( !tkzs.isDefined() || tkzs.isEmpty() )
	    continue;

	if ( res.isEmpty() )
	    res = tkzs;
	else
	    res.include( tkzs );
    }

    return res;
}


const ColTab::Mapper& VolumeRenderScalarField::getColTabMapper( int attr ) const
{
    return getNonConst(*this).getColTabMapper( attr );
}


ColTab::Mapper& VolumeRenderScalarField::getColTabMapper( int attr )
{
    return attribs_[attribs_.validIdx(attr) ? attr : 0]->mapper_;
}


void VolumeRenderScalarField::setColTabMapperSetup( int attr,
				const ColTab::MapperSetup& ms, TaskRunner* tr )
{
    mCheckAttribStore( attr );

    if ( attribs_[attr]->mapper_.setup_ == ms )
	return;

//    const bool autoscalechange =
//	attribs_[attr]->mapper_.setup_.type_ != ms.type_;

    attribs_[attr]->mapper_.setup_ = ms;

    /*if ( autoscalechange )
	attribs_[attr]->mapper_.setup_.triggerAutoscaleChange();
    else
	attribs_[attr]->mapper_.setup_.triggerRangeChange();*/

    if ( attribs_[attr]->mapper_.setup_.type_!=ColTab::MapperSetup::Fixed )
	clipData( attr, tr );

    makeIndices( attr, false, tr );
}


const TypeSet<float>& VolumeRenderScalarField::getHistogram( int attr ) const
{
    return attribs_[attribs_.validIdx(attr) ? attr : 0]->histogram_;
}


void VolumeRenderScalarField::clipData( int attr, TaskRunner* tr )
{
    mCheckAttribStore( attr );

    if ( !attribs_[attr]->resizecache_ )
	return;

    attribs_[attr]->mapper_.setData( *attribs_[attr]->resizecache_, tr );
    attribs_[attr]->mapper_.setup_.triggerRangeChange();
}


struct VolFileHeader
{
    uint32_t	magic_number;
    uint32_t	header_length;
    uint32_t	width;
    uint32_t	height;
    uint32_t	images;
    uint32_t	bits_per_voxel;
    uint32_t	index_bits;
    float	scaleX, scaleY, scaleZ;
    float	rotX, rotY, rotZ;
};

static uint32_t hton_uint32(uint32_t value)
{
#ifdef __islittle__
    SwapBytes( &value, 4 );
#endif
    return value;
}

static float hton_float(float value)
{
#ifdef __islittle__
    SwapBytes( &value, 4 );
#endif
    return value;
}


const char* VolumeRenderScalarField::writeVolumeFile( int attr,
						      od_ostream& strm ) const
{
    if ( !attribs_.validIdx(attr) || !attribs_[attr]->indexcache_ )
	return "Nothing to write";

    const char* writeerr = "Cannot write to stream";

    struct VolFileHeader vh = {
	hton_uint32(0x0b7e7759), // magic_number
	hton_uint32(sizeof(struct VolFileHeader)),
	0, 0, 0, // whatever -- these are replaced
	hton_uint32(8), hton_uint32(0),
	hton_float(1.0f), hton_float(1.0f), hton_float(1.0f),
	hton_float(0.0f), hton_float(0.0f), hton_float(0.0f)
      };

    const TrcKeyZSampling matkzs = getMultiAttribTrcKeyZSampling();

    vh.width = hton_uint32( matkzs.nrZ() );
    vh.height = hton_uint32( matkzs.nrTrcs() );
    vh.images = hton_uint32( matkzs.nrLines() );
    vh.bits_per_voxel = hton_uint32(8);

    if ( strm.addBin(vh).isBad() )
	return writeerr;

    const unsigned char* indexcacheptr = attribs_[attr]->indexcache_;
    const int indexcachestep = attribs_[attr]->indexcachestep_;

    if ( indexcachestep!=1 )
    {
	for ( int count=matkzs.totalNr(); count>0; count-- )
	{
	    if ( !strm.addBin(indexcacheptr,1) )
		return writeerr;

	    indexcacheptr += indexcachestep;
	}
    }
    else if ( !strm.addBin(indexcacheptr,matkzs.totalNr()) )
	return writeerr;

    return 0;
}


} // namespace visBase
