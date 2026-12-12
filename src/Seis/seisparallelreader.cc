/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "seisparallelreader.h"

#include "arrayndalgo.h"
#include "binidvalset.h"
#include "convmemvalseries.h"
#include "datapackbase.h"
#include "ioobj.h"
#include "nrbytes2string.h"
#include "od_ostream.h"
#include "odsysmem.h"
#include "posinfo.h"
#include "seisdatapack.h"
#include "seisioobjinfo.h"
#include "seisread.h"
#include "seistrctr.h"
#include "seisselectionimpl.h"
#include "seistrc.h"
#include "threadwork.h"
#include "trckeyzsampling.h"
#include "uistrings.h"
#include "zdomain.h"

namespace Seis
{

static bool addComponents( RegularSeisDataPack& dp, const IOObj& ioobj,
			   TypeSet<int>& selcomponents, uiString& msg )
{
    BufferStringSet cnames;
    SeisIOObjInfo::getCompNames( ioobj.key(), cnames );
    const int nrcomp = selcomponents.size();
    od_int64 totmem, freemem;
    OD::getSystemMemory( totmem, freemem );
    NrBytesToStringCreator nbstr( totmem );
    const od_uint64 reqsz = nrcomp * dp.sampling().totalNr() *
			    dp.getDataDesc().nrBytes();
			    // dp.nrKBytes() cannot be used before allocation

    BufferString memszstr( nbstr.getString( reqsz ) );
    if ( reqsz >= sCast(od_uint64,freemem) )
    {
	msg = od_static_tr("Seis::addComponents",
		"Insufficient memory for allocating %1").arg( memszstr );
	return false;
    }

    msg = od_static_tr("Seis::addComponents","Allocating %1").arg( memszstr );
    for ( int idx=0; idx<nrcomp; idx++ )
    {
	const int cidx = selcomponents[idx];
	const char* cnm = cnames.size()>1 && cnames.validIdx(cidx) ?
			  cnames.get(cidx).buf() : BufferString::empty().buf();

	// LineKey assembles composite "<attribute>|<component>" name
	if ( !dp.addComponentNoInit(StringPair(ioobj.name().str(),cnm).buf()) )
	    return false;
    }

    return true;
}


class Array3DUdfTrcRestorer : public ParallelTask
{ mODTextTranslationClass(Array3DUdfTrcRestorer)
public:
Array3DUdfTrcRestorer( const PosInfo::CubeData& trcssampling,
		const TrcKeySampling& tks, Array3D<float>& outp )
    : ParallelTask("Udf traces retriever")
    , trcssampling_(trcssampling)
    , tks_(tks)
    , outp_(outp)
    , totalnr_(trcssampling.totalSizeInside(tks)==mCast(int,tks.totalNr())
			? 0 : outp.info().getTotalSz()/outp.info().getSize(2))
{}

uiString uiMessage() const override
{ return tr("Restoring undefined values"); }

uiString uiNrDoneText() const override
{ return ParallelTask::sTrcFinished(); }

void setParentTask( Task* parenttask )
{ parenttask_ = parenttask; }

protected:

od_int64 nrIterations() const override
{ return totalnr_; }

bool shouldContinue() override
{
    if ( parenttask_ )
	return parenttask_->shouldContinue_();

    return Task::shouldContinue();
}

private:

bool	doWork( od_int64 start, od_int64 stop, int ) override
{
    const Array3DInfo& info = outp_.info();
    const int nrtrcsp = info.getSize( outp_.get1DDim() );
    float* outpptr = outp_.getData();
    ValueSeries<float>* outstor = outp_.getStorage();
    const bool hasarrayptr = outpptr;
    const bool hasstorage = outstor;
    const od_int64 offset = start * nrtrcsp;
    outpptr += offset;
    od_uint64 validx = offset;
    const Array2DInfoImpl hinfo( info.getSize(0), info.getSize(1) );
    ArrayNDIter* hiter = !hasarrayptr && !hasstorage ? new ArrayNDIter( hinfo )
						     : nullptr;
    if ( hiter )
	hiter->setGlobalPos( start );

    for ( od_int64 idx=start; idx<=stop; idx++ )
    {
	if ( (idx-start)%1024 == 0 && !shouldContinue() )
	{
	    delete hiter;
	    return false;
	}

	if ( trcssampling_.isValid(idx,tks_) )
	{
	    if ( hasarrayptr ) outpptr+=nrtrcsp;
	    else if ( hasstorage ) validx+=nrtrcsp;
	    else hiter->next();

	    continue;
	}

	if ( hasarrayptr )
	{
	    outpptr = OD::sysMemValueSet( outpptr, mUdf(float), nrtrcsp );
	}
	else if ( hasstorage )
	{
	    for ( int idz=0; idz<nrtrcsp; idz++ )
		outstor->setValue( validx++, mUdf(float) );
	}
	else
	{
	    const int inlidx = (*hiter)[0];
	    const int crlidx = (*hiter)[1];
	    for ( int idz=0; idz<nrtrcsp; idz++ )
		outp_.set( inlidx, crlidx, idz, mUdf(float) );
	}
    }

    delete hiter;
    return true;
}

    const PosInfo::CubeData&	trcssampling_;
    const TrcKeySampling&	tks_;
    Array3D<float>&		outp_;
    Task*			parenttask_ = nullptr;

    const od_int64		totalnr_;

};


class ArrayFiller : public Task
{
public:
ArrayFiller( const RawTrcsSequence& databuf, const StepInterval<float>& zsamp,
	     bool samedatachar, bool needresampling,
	     const TypeSet<int>& components,
	     const ObjectSet<Scaler>& compscalers,
	     const TypeSet<int>& outcomponents,
	     RegularSeisDataPack& dp, bool is2d,
	     Task* parenttask = nullptr )
    : databuf_(databuf)
    , zsamp_(zsamp)
    , components_(components)
    , compscalers_(compscalers)
    , outcomponents_(outcomponents)
    , dp_(dp)
    , is2d_(is2d)
    , samedatachar_(samedatachar)
    , needresampling_(needresampling)
    , parenttask_(parenttask)
{
    startidx0_ = dp.sampling().zsamp_.nearestIndex( zsamp_.start_ );
    stopidx0_ = dp.sampling().zsamp_.nearestIndex( zsamp_.stop_ );
    nrzsamples_ = zsamp_.nrSteps()+1;
    dpnrzsamples_ = dp.sampling().zsamp_.nrSteps()+1;
    needsudfpaddingattop_ = dp.sampling().zsamp_.start_ < zsamp_.start_;
    needsudfpaddingatbottom_ = dp.sampling().zsamp_.stop_ > zsamp_.stop_;
    nrpadtail_ = needsudfpaddingatbottom_ ? dpnrzsamples_-stopidx0_-1 : 0;
    trczidx0_ = databuf_.getZRange().nearestIndex( zsamp_.atIndex(0) );
    bytespersamp_ = dp.getDataDesc().nrBytes();
}


~ArrayFiller()
{
    delete &databuf_;
    if ( !trcscalers_ )
	return;

    deepErase( const_cast<ObjectSet<Scaler>& >(*trcscalers_) );
    delete trcscalers_;
}


void setTrcScalers( const ObjectSet<Scaler>* trcscalers )
{
    if ( trcscalers_ )
	deepErase( const_cast<ObjectSet<Scaler>&>( *trcscalers_ ) );

    delete trcscalers_;
    trcscalers_ = trcscalers;
}


bool execute() override
{
#ifdef __debug__
    if ( dp_.nrComponents() != outcomponents_.size() )
    {
	pErrMsg("Array Filler is incorrectly setup");
	DBG::forceCrash( false );
	return false;
    }
#endif

    const int nrpos = databuf_.nrPositions();
    for ( int itrc=0; itrc<nrpos; itrc++ )
    {
	if ( !shouldContinue() )
	    return true;

	if ( !doTrace(itrc) )
	    return false;
    }

    return true;
}


#define mpErrRet(msg) \
{ \
    pErrMsg(msg); \
    DBG::forceCrash( false ); \
    return false; \
}


#define mCheckPtr(ptr,writesz) \
{ \
    if ( ptr < storstartptr || ptr > storstopptr ) \
	mpErrRet("Invalid write pointer") \
\
    if ( writesz > 1 ) \
    { \
	if ( ptr+writesz > storstopptr ) \
	    mpErrRet("Invalid write pointer") \
    } \
}

bool doTrace( int itrc )
{
    if ( !shouldContinue() )
	return true;

    const TrcKey& tk = databuf_.getPosition( itrc );
    const int idx0 = is2d_ ? 0 : dp_.sampling().hsamp_.lineIdx( tk.lineNr() );
    const int idx1 = dp_.sampling().hsamp_.trcIdx( tk.trcNr() );
    // Negative indexes wrap in getOffset() and the copy writes off the volume.
    if ( idx0 < 0 || idx1 < 0 ||
	 idx0 >= dp_.sampling().nrLines() || idx1 >= dp_.sampling().nrTrcs() )
	return true;

    const Scaler* trcscaler = trcscalers_ && trcscalers_->validIdx(itrc)
			    ? (*trcscalers_)[itrc] : 0;

    for ( int cidx=0; cidx<outcomponents_.size(); cidx++ )
    {
	if ( !shouldContinue() )
	    return true;

	if ( !components_.validIdx(cidx) )
	    continue;

	const int idcin = components_[cidx];
	const Scaler* compscaler = compscalers_.validIdx(cidx)
				 ? compscalers_[cidx] : 0;
	const int idcout = outcomponents_[cidx];
	if ( !dp_.validComp(idcout) )
	    continue;

	Array3D<float>& arr = dp_.data( idcout );
	if ( !arr.info().validPos(idx0,idx1,0) )
	    continue;

	const TraceData& trcdata = databuf_.getTraceData( itrc );
	if ( !trcdata.isValidComp(idcin) )
	    continue;

	ValueSeries<float>* stor = arr.getStorage();
	float* storptr = stor ? stor->arr() : 0;
	mDynamicCastGet(ConvMemValueSeries<float>*,convmemstor,stor);
	char* storarr = convmemstor ? convmemstor->storArr()
				    : (char*)storptr;

	const int dstnrz = arr.info().getSize( 2 );
	int dstz = startidx0_;
	int nrcopy = nrzsamples_;
	int srcz = trczidx0_;
	if ( nrcopy < 0 )
	    nrcopy = 0;

	if ( dstz < 0 )
	{
	    if ( nrcopy <= -dstz )
		nrcopy = 0;
	    else
	    {
		srcz -= dstz;
		nrcopy += dstz;
	    }

	    dstz = 0;
	}

	// getData() already ignores a negative sample index and starts at 0.
	if ( !needresampling_ && srcz < 0 )
	    srcz = 0;

	if ( dstz >= dstnrz || nrcopy <= 0 )
	    nrcopy = 0;
	else if ( nrcopy > dstnrz - dstz )
	    nrcopy = dstnrz - dstz;

	const int srcnrz = trcdata.size( idcin );
	if ( !needresampling_ )
	{
	    if ( srcz >= srcnrz || nrcopy <= 0 )
		nrcopy = 0;
	    else if ( nrcopy > srcnrz - srcz )
		nrcopy = srcnrz - srcz;
	}

	const od_int64 offset = stor ? arr.info().getOffset( idx0, idx1, 0 )
				     : 0;
	const bool rawcopy = storarr && nrcopy > 0 && samedatachar_ &&
			     !needresampling_ && !compscaler && !trcscaler &&
			     trcdata.bytesPerSample(idcin) == bytespersamp_;
	if ( rawcopy )
	{
	    if ( !shouldContinue() )
		return true;

	    const od_int64 byteoff = (offset + dstz) * bytespersamp_;
	    const od_int64 nbytes = sCast(od_int64,nrcopy) * bytespersamp_;
	    const od_int64 storbytes =
			sCast(od_int64,arr.info().getTotalSz()) * bytespersamp_;
	    if ( byteoff < 0 || nbytes <= 0 || byteoff + nbytes > storbytes )
		continue;

	    char* dststartptr = storarr + byteoff;
	    const unsigned char* srcptr = databuf_.getData( itrc, idcin, srcz );
	    if ( !srcptr )
		continue;
#ifdef __debug__
	    const char* storstartptr = storarr;
	    const char* storstopptr  = storarr + storbytes;

	    mCheckPtr(dststartptr,nbytes)
#endif
	    OD::sysMemCopy( dststartptr, srcptr, nbytes );
	}
	else if ( nrcopy > 0 )
	{
	    const int zskip = dstz - startidx0_;
	    int startidx = dstz;
	    od_int64 valueidx = stor ? offset + dstz : 0;
	    int trczidx = srcz;
	    float zval = zsamp_.start_;
	    if ( needresampling_ && zskip > 0 )
		zval += zsamp_.step_ * zskip;

	    float* destptr = storptr ? storptr + offset + dstz : nullptr;
#ifdef __debug__
	    const float* storstartptr = storptr;
	    const float* storstopptr  = storptr + arr.info().getTotalSz();
#endif
	    for ( int zidx=0; zidx<nrcopy; zidx++ )
	    {
		if ( !shouldContinue() )
		    return true;

		float rawval = mUdf(float);
		if ( needresampling_ )
		    rawval = databuf_.getValue( zval, itrc, idcin );
		else if ( trczidx>=0 && trczidx<srcnrz )
		    rawval = databuf_.get( trczidx, itrc, idcin );

		trczidx++;
		if ( trcscaler )
		    rawval = sCast(float,trcscaler->scale(rawval));

		if ( needresampling_ )
		    zval += zsamp_.step_;

		const float trcval = compscaler
				   ? sCast(float,compscaler->scale(rawval) )
				   : rawval;
		if ( storptr )
		{
#ifdef __debug__
		    mCheckPtr(destptr,1)
#endif
		    *destptr++ = trcval;
		}
		else if ( stor )
		    stor->setValue( valueidx++, trcval );
		else
		    arr.set( idx0, idx1, startidx++, trcval );
	    }
	}

	const int padtop = startidx0_ > 0
			 ? (startidx0_ < dstnrz ? startidx0_ : dstnrz) : 0;
	int padstart = stopidx0_ + 1;
	int padtail = nrpadtail_;
	if ( padstart < 0 || padstart >= dstnrz || padtail <= 0 )
	    padtail = 0;
	else if ( padstart + padtail > dstnrz )
	    padtail = dstnrz - padstart;

	if ( storptr )
	{
#ifdef __debug__
	    const float* storstartptr = storptr;
	    const float* storstopptr  = storptr + arr.info().getTotalSz();
#endif
	    if ( needsudfpaddingattop_ && padtop > 0 )
	    {
#ifdef __debug__
		mCheckPtr(storptr+offset,padtop)
#endif
		OD::sysMemValueSet( storptr + offset, mUdf(float), padtop );
	    }
	    if ( needsudfpaddingatbottom_ && padtail > 0 )
	    {
#ifdef __debug__
		mCheckPtr(storptr+offset+padstart,padtail)
#endif
		OD::sysMemValueSet( storptr + offset + padstart,
				    mUdf(float), padtail );
	    }

	    continue;
	}

	if ( needsudfpaddingattop_ && padtop > 0 )
	{
	    if ( stor )
	    {
		for ( int validx=0; validx<padtop; validx++ )
		    stor->setValue( offset + validx, mUdf(float) );
	    }
	    else
	    {
		for ( int validx=0; validx<padtop; validx++ )
		    arr.set( idx0, idx1, validx, mUdf(float) );
	    }
	}
	if ( needsudfpaddingatbottom_ && padtail > 0 )
	{
	    if ( stor )
	    {
		for ( int validx=padstart; validx<padstart+padtail; validx++ )
		    stor->setValue( offset + validx, mUdf(float) );
	    }
	    else
	    {
		for ( int validx=padstart; validx<padstart+padtail; validx++ )
		    arr.set( idx0, idx1, validx, mUdf(float) );
	    }
	}
    }

    return true;
}

protected:

bool shouldContinue() override
{
    if ( parenttask_ )
	return parenttask_->shouldContinue_();

    return Task::shouldContinue();
}

    const RawTrcsSequence&	databuf_;
    const StepInterval<float>&	zsamp_;
    const TypeSet<int>&		components_;
    const ObjectSet<Scaler>&	compscalers_;
    const ObjectSet<Scaler>*	trcscalers_	= nullptr;
    const TypeSet<int>&		outcomponents_;
    RegularSeisDataPack&	dp_;
    bool			is2d_;
    bool			samedatachar_;
    bool			needresampling_;

    int				startidx0_;
    int				stopidx0_;
    int				nrzsamples_;
    int				dpnrzsamples_;
    bool			needsudfpaddingattop_;
    bool			needsudfpaddingatbottom_;
    int				nrpadtail_;
    int				trczidx0_;
    int				bytespersamp_;
    Task*			parenttask_;

};

} // namespace Seis



Seis::ParallelReader::ParallelReader( const IOObj& ioobj,
				      const TrcKeyZSampling& tkzs )
    : tkzs_(tkzs)
    , ioobj_( ioobj.clone() )
{
    const SeisIOObjInfo seisinfo( ioobj );
    const Pos::GeomID gid = tkzs.hsamp_.getGeomID();
    const int nrcomponents = seisinfo.nrComponents( gid );
    for ( int idx=0; idx<nrcomponents; idx++ )
	components_ += idx;

    const Seis::GeomType gt = seisinfo.geomType();
    SeisTrcReader rdr( ioobj, gid, &gt );
    rdr.setSelData( new Seis::RangeSelData(tkzs) );
    if ( rdr.prepareWork() )
    {
	PosInfo::CubeData cubedata;
	if ( rdr.get3DGeometryInfo(cubedata) )
	{
	    cubedata.limitTo( tkzs.hsamp_ );
	    totalnr_ = cubedata.totalSize();
	    trcssampling_ = new PosInfo::SortedCubeData( cubedata );
	}
	else
	    totalnr_ = tkzs.hsamp_.totalNr();
    }
    else
	totalnr_ = tkzs.hsamp_.totalNr();

    errmsg_ = uiStrings::phrReading( tr("%1 \'%2\'")
			    .arg( uiStrings::sVolDataName(false,true,false) )
			    .arg( ioobj_->uiName() ) );
}


Seis::ParallelReader::ParallelReader( const IOObj& ioobj,BinIDValueSet& bidvals,
				      const TypeSet<int>& components )
    : components_( components )
    , bidvals_( &bidvals )
    , ioobj_( ioobj.clone() )
    , totalnr_( bidvals.totalSize() )
{
    errmsg_ = uiStrings::phrReading( tr("%1 \'%2\'")
			    .arg( uiStrings::sVolDataName(false,true,false) )
			    .arg( ioobj_->uiName() ) );
}


Seis::ParallelReader::~ParallelReader()
{
    delete ioobj_;
    deepErase( tks_ );
    delete trcssampling_;
}


bool Seis::ParallelReader::setOutputComponents()
{
    if ( !dp_ || dp_->nrComponents() != components_.size() )
	return false;

     const int nrcomps = dp_->nrComponents();
     seisrdroutcompmgr_.setEmpty();
     for ( int idx=0; idx<nrcomps; idx++ )
	 seisrdroutcompmgr_ += idx;

     return true;
}


void Seis::ParallelReader::setDataPack( RegularSeisDataPack* dp )
{
    dp_ = dp;
}


ConstRefMan<RegularSeisDataPack> Seis::ParallelReader::getDataPack() const
{
    return dp_;
}


uiString Seis::ParallelReader::uiNrDoneText() const
{ return tr("Traces read"); }


uiString Seis::ParallelReader::uiMessage() const
{
    return errmsg_;
}


void Seis::ParallelReader::submitUdfWriterTasks()
{
    if ( !trcssampling_ || trcssampling_->totalSize() >= tkzs_.hsamp_.totalNr())
	return;

    TaskGroup* udfwriters = new TaskGroup;
    for ( int idx=0; idx<dp_->nrComponents(); idx++ )
    {
	udfwriters->addTask(
		new Array3DUdfTrcRestorer( *trcssampling_, tkzs_.hsamp_,
					   dp_->data(idx) ) );
    }

    Threads::WorkManager::twm().addWork(
		    Threads::Work(*udfwriters,true),0,
		    Threads::WorkManager::cDefaultQueueID(),false,false,true );
}


bool Seis::ParallelReader::doPrepare( int nrthreads )
{
    uiString allocprob = tr("Cannot allocate memory");

    if ( bidvals_ )
    {
	pErrMsg("The bidval-code is not used. Run through step by step, make "
		"sure everything is OK and remove this warning.");
	const int nrvals = 1+components_.size();
	if ( bidvals_->nrVals()!=nrvals )
	{
	    if ( !bidvals_->setNrVals( nrvals, true ) )
	    {
		errmsg_ = allocprob;
		return false;
	    }
	}
    }
    else
    {
	const SeisIOObjInfo seisinfo( ioobj_ );
	const ZDomain::Info& zdomdata = seisinfo.zDomain();
	if ( dp_ )
	{
	    if ( dp_->zDomain() != zdomdata )
		dp_->setZDomain( zdomdata );
	}
	else
	{
	    dp_ = new RegularSeisDataPack(
				VolumeDataPack::categoryStr(tkzs_) );
	    dp_->setName( ioobj_->name() );
	    dp_->setSampling( tkzs_ );
	    dp_->setZDomain( zdomdata );
	    if ( trcssampling_ )
		dp_->setTrcsSampling(
				new PosInfo::SortedCubeData(*trcssampling_) );

	    uiString errmsg;
	    if ( !addComponents(*dp_,*ioobj_,components_,errmsg) )
	    {
		dp_ = nullptr;
		errmsg_ = allocprob;
		errmsg_.append( errmsg, true );
		return false;
	    }
	}
    }

    if ( !setOutputComponents() )
    {
	dp_ = nullptr;
	return false;
    }

    submitUdfWriterTasks();

    deepErase( tks_ );
    for ( int idx=0; idx<nrthreads; idx++ )
        tks_ += new TrcKeySampling( tkzs_.hsamp_.getLineChunk(nrthreads,idx) );

    errmsg_ = uiStrings::phrReading( tr("%1 \'%2\'")
			    .arg( uiStrings::sVolDataName(false,true,false) )
			    .arg( ioobj_->uiName() ) );

    return true;
}


bool Seis::ParallelReader::doWork( od_int64 /*start*/, od_int64 /*stop*/,
				   int threadid )
{
    if ( !tks_.validIdx(threadid) )
	return false;

    const TrcKeySampling& tks = *tks_[threadid];
    const Pos::GeomID gid = tks.getGeomID();
    const Seis::GeomType gt = Seis::geomTypeOf( tks.is2D(), false );

    SeisTrcReader rdr( *ioobj_, gid, &gt );
    rdr.setSelData( new Seis::RangeSelData(tks) );
    if ( !rdr.prepareWork() )
	{ errmsg_ = rdr.errMsg(); return false; }

    const Seis::ObjectSummary seissummary( *ioobj_ );
    const int nrcrl = tks.nrTrcs();
    auto* databuf = new RawTrcsSequence( seissummary, nrcrl );
    if ( !databuf ) return false;
    ObjectSet<Scaler>* trcscalers = new ObjectSet<Scaler>;
    trcscalers->allowNull( true );

    TypeSet<TrcKey>* tkss = new TypeSet<TrcKey>;
    const TrcKey tkstart = tks.trcKeyAt( 0 );
    for ( int idx=0; idx<nrcrl; idx++ )
    {
	*tkss += tkstart; // Only for OD::GeomSystem
	(*trcscalers) += 0;
    }
    databuf->setPositions( *tkss );

    if ( !seissummary.isOK() || !databuf->isOK() )
    {
	delete databuf; delete trcscalers;
	return false;
    }

    const ZSampling& zsamp = tkzs_.zsamp_;
    const bool samedatachar = seissummary.hasSameFormatAs( dp_->getDataDesc() );
    const bool needresampling = !zsamp.isCompatible( seissummary.zRange() );
    ObjectSet<Scaler> compscalers;
    compscalers.allowNull( true );
    const TypeSet<int>& outcompnrs = !seisrdroutcompmgr_.isEmpty()
				   ? seisrdroutcompmgr_ : components_;
    for ( int idx=0; idx<components_.size(); idx++ )
	compscalers += 0;

    ArrayFiller fillertask( *databuf, zsamp, samedatachar, needresampling,
			   components_, compscalers, outcompnrs, *dp_, false );
    fillertask.setTrcScalers( trcscalers );
    SeisTrc trc;
    SeisTrcInfo& trcinfo = trc.info();
    int res;
    int currentinl = tks.start_.inl();
    int nrdone = 0;
    do
    {
	res = rdr.get( trcinfo );
	const BinID bid = trcinfo.binID();
	if ( bid.lineNr() > currentinl || res == 0 )
	{
	    addToNrDone( nrdone ); nrdone = 0;
	    currentinl = bid.lineNr();
	}

	nrdone++;
	if ( res == -1 )
	    { errmsg_ = rdr.errMsg(); return false; }
	else if ( res == 0 )
	    break;
	else if ( res == 2 )
	    continue;

	int crlidx = tks.trcIdx( bid.trcNr() );
	(*tkss)[crlidx].setPosition( bid );

	delete trcscalers->replace( crlidx, (Scaler*)rdr.getTraceScaler() );
	TraceData& trcdata = databuf->getTraceData( crlidx );
	if ( !rdr.getData(trcdata) )
	{
	    if ( !rdr.get(trc) )
		{ errmsg_ = rdr.errMsg(); return false; }

	    databuf->copyFrom( trc, &crlidx );
	}

	if ( !fillertask.doTrace(crlidx) )
	    return false;
    } while ( res == 1 );

    return true;
}


bool Seis::ParallelReader::doFinish( bool success )
{ return success; }



// ParallelReader2D (probably replace by a Sequential reader)
Seis::ParallelReader2D::ParallelReader2D( const IOObj& ioobj,Pos::GeomID geomid,
					  const TrcKeyZSampling* tkzs,
					  const TypeSet<int>* comps )
    : ioobj_(ioobj.clone())
    , dc_(DataCharacteristics::Auto)
{
    if ( comps )
	components_ = *comps;

    if ( tkzs )
	tkzs_ = *tkzs;
    else
	tkzs_.hsamp_ = TrcKeySampling( geomid );

    totalnr_ = tkzs_.isEmpty() ? 1 : tkzs_.hsamp_.totalNr();
    msg_ = uiStrings::phrReading( tr("%1 \'%2\'")
			    .arg( uiStrings::sVolDataName(true,false,false) )
			    .arg( ioobj_->uiName() ) );
    const BufferString linenm( Survey::GM().getName(geomid) );
    if ( !linenm.isEmpty() )
	msg_.append( tr("|%1" ).arg( linenm.str() ) );

}


Seis::ParallelReader2D::~ParallelReader2D()
{
    delete ioobj_;
    delete scaler_;
}


void Seis::ParallelReader2D::setDataChar( DataCharacteristics::UserType type )
{ dc_ = DataCharacteristics(type); }

bool Seis::ParallelReader2D::doPrepare( int )
{ return init(); }


bool Seis::ParallelReader2D::init()
{
    const SeisIOObjInfo info( *ioobj_ );
    if ( !info.isOK() )
	return false;

    const Seis::GeomType gt = info.geomType();
    const Pos::GeomID geomid = tkzs_.hsamp_.getGeomID();

    if ( dc_.userType() == DataCharacteristics::Auto )
	info.getDataChar( dc_ );
    if ( components_.isEmpty() )
    {
	const int nrcomps = info.nrComponents( geomid );
	for ( int idx=0; idx<nrcomps; idx++ )
	    components_ += idx;
    }

    if ( tkzs_.isEmpty() )
    {
	StepInterval<int> trcrg;
	info.getRanges( geomid, trcrg, tkzs_.zsamp_ );
	tkzs_.hsamp_.setTrcRange( trcrg );
    }

    SeisTrcReader rdr( *ioobj_, geomid, &gt );
    rdr.setSelData( new Seis::RangeSelData(tkzs_.hsamp_) );
    if ( !rdr.prepareWork() )
	{ msg_ = rdr.errMsg(); return false; }

    trcnrs_.setEmpty();
    SeisTrcInfo trcinfo;
    int res;
    do
    {
	res = rdr.get( trcinfo );
	if ( res == -1 )
	    { msg_ = rdr.errMsg(); return false; }
	else if ( res == 0 )
	    break;
	else if ( res == 2 )
	    continue;

    trcnrs_.addIfNew( trcinfo.trcNr() );
    } while ( res==1 );

    dp_ = new RegularSeisDataPack( VolumeDataPack::categoryStr(tkzs_),
				   &dc_ );
    dp_->setName( ioobj_->name() );
    dp_->setSampling( tkzs_ );
    dp_->setZDomain( info.zDomain() );
    if ( scaler_ )
	dp_->setScaler( *scaler_ );

    if ( !addComponents(*dp_,*ioobj_,components_,msg_) )
    {
	dp_ = nullptr;
	return false;
    }

    msg_ = uiStrings::phrReading( tr("%1 \'%2\'")
			    .arg( uiStrings::sVolDataName(true,false,false) )
			    .arg( ioobj_->uiName() ) );
    const BufferString linenm( Survey::GM().getName(geomid) );
    if ( !linenm.isEmpty() )
	msg_.append( tr("|%1" ).arg( linenm.str() ) );

    return dp_ && dp_->nrComponents() > 0;
}


void Seis::ParallelReader2D::setScaler( Scaler* newsc )
{
    delete scaler_;
    scaler_ = newsc ? newsc->clone() : nullptr;
}


uiString Seis::ParallelReader2D::uiNrDoneText() const
{ return tr("Traces read"); }

uiString Seis::ParallelReader2D::uiMessage() const
{ return msg_; }

od_int64 Seis::ParallelReader2D::nrIterations() const
{ return totalnr_; }


bool Seis::ParallelReader2D::doWork( od_int64 start,od_int64 stop, int )
{
    if ( stop < totalnr_ )
        trcnrs_.removeRange( sCast(int,stop+1), sCast(int,totalnr_) );
    if ( start > 0 )
        trcnrs_.removeRange( 0, sCast(int,start-1) );

    if ( trcnrs_.isEmpty() )
	return true;

    Interval<int> trcrg(trcnrs_[0], trcnrs_[trcnrs_.size()-1] );
    trcrg.sort();

    const Seis::GeomType gt = Seis::Line;
    const TrcKeySampling& tks = tkzs_.hsamp_;
    const Pos::GeomID geomid = tks.getGeomID();

    SeisTrcReader rdr( *ioobj_, geomid, &gt );
    TrcKeySampling tkschunk( tks );
    tkschunk.setTrcRange( trcrg );
    rdr.setSelData( new Seis::RangeSelData(tkschunk) );
    if ( !rdr.prepareWork() )
	{ msg_.append( rdr.errMsg(), true ); return false; }

    const Seis::ObjectSummary seissummary( *ioobj_, geomid );
    auto* databuf = new RawTrcsSequence( seissummary, 1 );
    if ( !databuf ) return false;

    TypeSet<TrcKey>* tkss = new TypeSet<TrcKey>;
    *tkss += tks.trcKeyAt( sCast(int,start) );
    databuf->setPositions( *tkss );

    if ( !seissummary.isOK() || !databuf->isOK() )
	{ delete databuf; return false; }

    const StepInterval<float>& zsamp = tkzs_.zsamp_;
    const bool samedatachar = seissummary.hasSameFormatAs( dp_->getDataDesc() );
    const bool needresampling = !zsamp.isCompatible( seissummary.zRange() );
    ObjectSet<Scaler> compscalers;
    compscalers.allowNull( true );
    const TypeSet<int>& components = components_;
    for ( int idx=0; idx<components_.size(); idx++ )
	compscalers += 0;

    ArrayFiller fillertask( *databuf, zsamp, samedatachar, needresampling,
			    components, compscalers, components, *dp_, true );

    SeisTrc trc;
    SeisTrcInfo& trcinfo = trc.info();
    int trcseqpos = 0;
    int res;
    TraceData& trcdata = databuf->getTraceData( trcseqpos );
    do
    {
	res = rdr.get( trcinfo );
	const int trcnr = trcinfo.trcNr();
	if ( res == -1 )
	    { msg_ = rdr.errMsg(); return false; }
	else if ( res == 0 )
	    break;
	else if ( res == 2 )
	    continue;

	(*tkss)[trcseqpos].setTrcNr( trcnr );
	// 2D Fetcher takes care of trace scaling
	if ( !rdr.getData(trcdata) )
	{
	    if ( !rdr.get(trc) )
		{ msg_ = rdr.errMsg(); return false; }

	    databuf->copyFrom( trc, &trcseqpos );
	}

	if ( !fillertask.execute() )
	    return false;

	addToNrDone(1);
    } while ( res == 1 );

    return true;
}


bool Seis::ParallelReader2D::doFinish( bool success )
{ return success; }


ConstRefMan<RegularSeisDataPack> Seis::ParallelReader2D::getDataPack() const
{
    return dp_;
}



Seis::SequentialReader::SequentialReader( const IOObj& ioobj,
					  const TrcKeyZSampling* tkzs,
					  const TypeSet<int>* comps )
    : Executor("Volume Reader")
    , ioobj_(ioobj.clone())
    , rdr_(*new SeisTrcReader(ioobj))
    , dc_(DataCharacteristics::Auto)
{
    compscalers_.setNullAllowed();
    const SeisIOObjInfo info( ioobj );
    info.getDataChar( dc_ );
    if ( !comps )
    {
	const int nrcomps = info.nrComponents();
	for ( int idx=0; idx<nrcomps; idx++ )
	{
	    components_ += idx;
	    compscalers_ += nullptr;
	}
    }
    else
    {
	components_ = *comps;
	for ( int idx=0; idx<components_.size(); idx++ )
	    compscalers_ += nullptr;
    }

    is2d_ = info.is2D();
    if ( tkzs )
	tkzs_ = *tkzs;
    else if ( is2d_ )
    {
	setName( "Line reader" );
	TypeSet<Pos::GeomID> geomids;
	info.getGeomIDs( geomids );
	if ( !geomids.isEmpty() )
	    tkzs_.hsamp_ = TrcKeySampling( geomids[0] );
    }

    seissummary_ = is2d_ ? new ObjectSummary( ioobj, tkzs_.hsamp_.getGeomID() )
			 : new ObjectSummary( ioobj );
    msg_ = uiStrings::phrReading( tr("%1 \'%2\'")
			    .arg( uiStrings::sVolDataName(is2d_,!is2d_,false) )
			    .arg( ioobj.uiName() ) );
    if ( is2d_ )
    {
	const BufferString linenm(
			   Survey::GM().getName(tkzs_.hsamp_.getGeomID()) );
	if ( !linenm.isEmpty() )
	    msg_.append( tr("|%1" ).arg( linenm.str() ) );

	totalnr_ = tkzs_.nrTrcs();
    }

    queueid_ = Threads::WorkManager::twm().addQueue(
				Threads::WorkManager::MultiThread,
				"SequentialReader" );
}


Seis::SequentialReader::~SequentialReader()
{
    Threads::WorkManager::twm().removeQueue( queueid_, false );

    delete &rdr_;
    delete ioobj_;
    delete scaler_;
    delete seissummary_;
    delete trcssampling_;
    delete trcsiterator3d_;

    deepErase( compscalers_ );
}


uiString Seis::SequentialReader::uiNrDoneText() const
{
    return uiStrings::phrJoinStrings( uiStrings::sTrace(mPlural), tr("read") );
}


bool Seis::SequentialReader::goImpl( od_ostream* strm, bool first, bool last,
				     int delay )
{
    initialized_ = false;
    const bool success = Executor::goImpl( strm, first, last, delay );
    Threads::WorkManager::twm().emptyQueue( queueid_, true );
    deleteAndNullPtr( seissummary_ );

    return success;
}


bool Seis::SequentialReader::setOutputComponents()
{
    if ( !dp_ || dp_->nrComponents() != components_.size() )
	return false;

    const int nrcomps = dp_->nrComponents();
    outcomponents_.setEmpty();
    for ( int idx=0; idx<nrcomps; idx++ )
	outcomponents_ += idx;

    return true;
}


void Seis::SequentialReader::setDataChar( DataCharacteristics::UserType type )
{ dc_ = DataCharacteristics(type); }


void Seis::SequentialReader::setScaler( Scaler* newsc )
{
    delete scaler_;
    scaler_ = newsc ? newsc->clone() : nullptr;
//    rdr_.forceFloatData( scaler_ ); // Not sure if needed
}


void Seis::SequentialReader::setComponentScaler( const Scaler& scaler,
						 int compidx )
{
    if ( scaler.isEmpty() )
	return;

    for ( int idx=0; idx<=compidx; idx++ )
    {
	if ( !compscalers_.validIdx(idx) )
	    compscalers_ += 0;
    }

    delete compscalers_.replace( compidx, scaler.clone() );
}


void Seis::SequentialReader::adjustDPDescToScalers( const BinDataDesc& trcdesc )
{
    const DataCharacteristics floatdc( DataCharacteristics::F32 );
    const BinDataDesc floatdesc( floatdc );
    if ( dp_ && dp_->getDataDesc() == floatdesc )
	return;

    bool needadjust = false;
    for ( int idx=0; idx<compscalers_.size(); idx++ )
    {
	if ( !compscalers_[idx] ||
	     compscalers_[idx]->isEmpty() || trcdesc == floatdesc )
	    continue;

	needadjust = true;
	break;
    }

    if ( !needadjust )
	return;

    setDataChar( floatdc.userType() );
    if ( !dp_ )
	return;

    BufferStringSet compnms;
    for ( int idx=0; idx<dp_->nrComponents(); idx++ )
	compnms.add( dp_->getComponentName(idx) );

    dp_->setDataDesc( floatdesc ); //Will delete incompatible arrays
    for ( int idx=0; idx<compnms.size(); idx++ )
	dp_->addComponentNoInit( compnms.get(idx).str() );
}


ConstRefMan<RegularSeisDataPack> Seis::SequentialReader::getDataPack() const
{
    return dp_;
}


namespace Seis
{

static bool canReadVolumesAtOnce( const TrcKeyZSampling& tkzs, int nrvols )
{
    if ( nrvols < 1 )
	return false;

    const od_int64 onevol = tkzs.totalNr() * sizeof(float);
    od_int64 totmem = mUdf( od_int64 );
    od_int64 freemem = mUdf( od_int64 );
    OD::getSystemMemory( totmem, freemem );
    if ( mIsUdf(totmem) || mIsUdf(freemem) )
	return false;

    const od_int64 spare = mDef1GB;
    if ( onevol<1 || freemem<spare )
	return false;

    const od_int64 reqmem = onevol * (sCast(od_int64,nrvols) + 1);
    if ( reqmem/onevol != sCast(od_int64,nrvols)+1 )
	return false;

    return freemem - spare >= reqmem;
}


struct VolumeReadResult
{
    enum class Status { Done, Failed, Skip };

    Status				status		= Status::Skip;
    RefMan<RegularSeisDataPack>		dp;
    uiString				msg;
    od_int64				totalnr		= 0;
};


static VolumeReadResult
    readFullVolume( const IOObj& ioobj, const TrcKeyZSampling& tkzs,
		    const ZSampling& zsamp, bool is2d,
		    const TypeSet<int>& components,
		    const ObjectSet<Scaler>& compscalers, const Scaler* scaler,
		    const DataCharacteristics& dc, const ZDomain::Info& zdom,
		    uiString& msg )
{
    VolumeReadResult result;
    if ( is2d || !tkzs.zsamp_.isCompatible(zsamp) ||
	 components.size()!=1 || components[0]!=0 ||
	 !canReadVolumesAtOnce(tkzs,components.size()) )
	return result;

    for ( int idx=0; idx<compscalers.size(); idx++ )
    {
	if ( compscalers[idx] && !compscalers[idx]->isEmpty() )
	    return result;
    }

    SeisTrcReader directrdr( ioobj );
    const SeisTrcTranslator* trl = directrdr.seisTranslator();
    if ( !trl || !trl->supportsReadDataPack() )
	return result;

    directrdr.setSelData( new Seis::RangeSelData(tkzs) );
    if ( !directrdr.prepareWork() )
    {
	result.status = VolumeReadResult::Status::Failed;
	result.msg = directrdr.errMsg();
	return result;
    }

    RefMan<RegularSeisDataPack> dp = new RegularSeisDataPack(
				VolumeDataPack::categoryStr(tkzs), &dc );
    dp->setName( ioobj.name() );
    dp->setSampling( tkzs );
    dp->setZDomain( zdom );
    if ( scaler && !scaler->isEmpty() )
	dp->setScaler( *scaler );

    msg = uiStrings::phrReading( od_static_tr("Seis::readFullVolume",
				 "%1 \'%2\'")
			.arg( uiStrings::sVolDataName(false,true,false) )
			.arg( ioobj.uiName() ) );
    if ( !directrdr.getDataPack(*dp,components,nullptr) )
    {
	if ( dp->nrComponents() > 0 )
	{
	    result.status = VolumeReadResult::Status::Failed;
	    result.msg = directrdr.errMsg();
	    if ( result.msg.isEmpty() )
		result.msg = od_static_tr( "Seis::readFullVolume",
					    "Failed to read volume" );
	}

	return result;
    }

    if ( dp->nrComponents() != components.size() )
	return result;

    result.status = VolumeReadResult::Status::Done;
    result.dp = dp;
    result.totalnr = dp->sampling().hsamp_.totalNr();
    if ( result.totalnr < 1 )
	result.totalnr = 1;

    return result;
}

} // namespace Seis


bool Seis::SequentialReader::init()
{
    msg_ = tr("Initializing reader");
    is2d_ = tkzs_.hsamp_.is2D();
    delete seissummary_;
    seissummary_ = is2d_ ? new ObjectSummary( *ioobj_, tkzs_.hsamp_.getGeomID())
			 : new ObjectSummary( *ioobj_ );
    if ( !seissummary_ || !seissummary_->isOK() )
    {
	deleteAndNullPtr( seissummary_ );
	return false;
    }

    const SeisIOObjInfo& seisinfo = seissummary_->getFullInformation();
    if ( !seisinfo.isOK() )
	return false;

    TrcKeyZSampling seistkzs( tkzs_ );
    seisinfo.getRanges( seistkzs );
    const DataCharacteristics datasetdc( seissummary_->getDataChar() );

    if ( components_.isEmpty() )
    {
	const int nrcomps = seisinfo.nrComponents();
	for ( int idx=0; idx<nrcomps; idx++ )
	    components_ += idx;
    }

    for ( int idx=0; idx<components_.size(); idx++ )
    {
	if ( !compscalers_.validIdx(idx) )
	    compscalers_ += 0;
    }

    adjustDPDescToScalers( datasetdc );
    const ZDomain::Info& zdomdata = seisinfo.zDomain();
    if ( dp_ )
    {
	if ( dp_->zDomain() != zdomdata )
	    dp_->setZDomain( zdomdata );
    }
    else
    {
	if ( is2d_ )
	{
	    const Pos::GeomID geomid = tkzs_.hsamp_.getGeomID();
	    StepInterval<int> trcrg;
	    ZSampling zrg;
	    if ( !seisinfo.getRanges(geomid,trcrg,zrg) )
		return false;

	    trcrg.limitTo( tkzs_.hsamp_.trcRange() );
	    tkzs_.zsamp_.limitTo( zrg );
	    tkzs_.hsamp_.setTrcRange( trcrg );
	}
	else
	{
	    TrcKeyZSampling storedtkzs;
	    seisinfo.getRanges( storedtkzs );
	    if ( tkzs_.isDefined() )
		tkzs_.limitTo( storedtkzs );
	    else
		tkzs_ = storedtkzs;
	}

	seistkzs.hsamp_.limitTo( tkzs_.hsamp_ );
	seistkzs.hsamp_.step_ = tkzs_.hsamp_.step_;
	TrcKeyZSampling readtkzs( seistkzs );
	readtkzs.zsamp_ = tkzs_.zsamp_;
	const ZSampling zsamp = seissummary_->zRange();
	const VolumeReadResult res = readFullVolume( *ioobj_, readtkzs,
		zsamp, is2d_,
		components_, compscalers_, scaler_, dc_, zdomdata, msg_ );
	if ( res.status == VolumeReadResult::Status::Done )
	{
	    dp_ = res.dp;
	    totalnr_ = res.totalnr;
	    nrdone_ = totalnr_;
	    initialized_ = true;
	    return true;
	}

	if ( res.status == VolumeReadResult::Status::Failed )
	{
	    msg_ = res.msg;
	    return false;
	}

	dp_ = new RegularSeisDataPack( VolumeDataPack::categoryStr(tkzs_),
				       &dc_);
	dp_->setName( ioobj_->name() );
	dp_->setSampling( tkzs_ );
	dp_->setZDomain( zdomdata );
	if ( scaler_ && !scaler_->isEmpty() )
	    dp_->setScaler( *scaler_ );

	if ( !addComponents(*dp_,*ioobj_,components_,msg_) )
	{
	    dp_ = nullptr;
	    return false;
	}
    }

    if ( !setOutputComponents() )
    {
	dp_ = nullptr;
	return false;
    }

    if ( is2d_ )
    {
	auto* cubedata = new PosInfo::CubeData( tkzs_.hsamp_ );
	dp_->setTrcsSampling( cubedata );
    }
    else
    {
	PosInfo::CubeData cubedata;
	if ( rdr_.get3DGeometryInfo(cubedata) )
	    dp_->setTrcsSampling( new PosInfo::SortedCubeData(cubedata) );
    }

    nrdone_ = 0;
    seistkzs.hsamp_.limitTo( tkzs_.hsamp_ );
    seistkzs.hsamp_.step_ = tkzs_.hsamp_.step_;
    rdr_.setSelData( new Seis::RangeSelData(seistkzs) );
    if ( !rdr_.prepareWork() )
    {
	msg_ = rdr_.errMsg();
	return false;
    }

    if ( trcssampling_ )
	trcssampling_->limitTo( tkzs_.hsamp_ );
    else
    {
	if ( dp_->getTrcsSampling() )
	{
	    trcssampling_ = new PosInfo::CubeData( *dp_->getTrcsSampling() );
	    trcssampling_->limitTo( tkzs_.hsamp_ );
	}
	else
	    trcssampling_ = new PosInfo::CubeData( tkzs_.hsamp_ );
    }

    delete trcsiterator3d_;
    trcsiterator3d_ = new PosInfo::CubeDataIterator( *trcssampling_ );
    totalnr_ = trcssampling_->totalSize();

    samedatachar_ = seissummary_->hasSameFormatAs( dp_->getDataDesc() );
    dpzsamp_ = dp_->sampling().zsamp_;
    needresampling_ = !dpzsamp_.isCompatible( seissummary_->zRange() );
    if ( needresampling_ )
    {
	if ( dpzsamp_.start_ < seissummary_->zRange().start_ )
	    dpzsamp_.start_ =
		dpzsamp_.snap( seissummary_->zRange().start_, OD::SnapUpward );
	if ( dpzsamp_.stop_ > seissummary_->zRange().stop_ )
	    dpzsamp_.stop_ =
		dpzsamp_.snap( seissummary_->zRange().stop_, OD::SnapDownward );
    }
    else
    {
	dpzsamp_.limitTo( seissummary_->zRange() );
    }

    initialized_ = true;
    msg_ = uiStrings::phrReading( tr("%1 \'%2\'")
			    .arg( uiStrings::sVolDataName(is2d_,!is2d_,false) )
			    .arg( ioobj_->uiName() ) );
    if ( is2d_ )
    {
	const BufferString linenm(
			   Survey::GM().getName(tkzs_.hsamp_.getGeomID()) );
	if ( !linenm.isEmpty() )
	    msg_.append( tr("|%1" ).arg( linenm.str() ) );
    }

    return true;
}


bool Seis::SequentialReader::setDataPack( RegularSeisDataPack& dp,
					  od_ostream* extstrm )
{
    initialized_ = false;
    dp_ = &dp;

    setDataChar( DataCharacteristics( dp.getDataDesc() ).userType() );
    setScaler( dp.getScaler() && !dp.getScaler()->isEmpty()
	       ? dp.getScaler()->clone() : nullptr );
    //scaler_ won't be used with external dp, but setting it for consistency

    if ( dp.sampling().isDefined() )
	tkzs_ = dp.sampling();
    else
	dp_->setSampling( tkzs_ );

    if ( dp.nrComponents() < components_.size() &&
	 !addComponents(*dp_,*ioobj_,components_,msg_) )
    {
	dp_ = nullptr;
	if ( extstrm )
	    *extstrm << msg_.getFullString() << od_endl;

	return false;
    }

    if ( compscalers_.size() < components_.size() )
    {
	for ( int idx=compscalers_.size();idx<components_.size(); idx++ )
	    compscalers_ += 0;
    }

    return init(); // New datapack, hence re-init of trace reader
}

namespace Seis
{

static bool fillTrcsBuffer( SeisTrcReader& rdr, TypeSet<TrcKey>& tks,
			    RawTrcsSequence& databuf, TypeSet<float>& refnrs,
			    ObjectSet<Scaler>& trcscalers, uiString& errmsg )
{
    deepErase( trcscalers );
    SeisTrc trc;
    SeisTrcInfo& trcinfo = trc.info();
    const int nrpos = databuf.nrPositions();
    for ( int ipos=0; ipos<nrpos; ipos++ )
    {
	const int res = rdr.get( trcinfo );
	if ( res == -1 )
	    { errmsg = rdr.errMsg(); return false; }
	else if ( res == 0 )
	    return true;
	else if ( res == 2 )
	    continue;

	TrcKey& tk = tks[ipos];
	if ( tk.is2D() )
	{
	    tk.setTrcNr( trcinfo.trcNr() );
	    refnrs[ipos] = trcinfo.refnr_;
	}
	else
	    tk.setPosition( trcinfo.binID() );

	trcscalers += (Scaler*)rdr.getTraceScaler();
	if ( !rdr.getData(databuf.getTraceData(ipos)) )
	{
	    if ( !rdr.get(trc) )
		return false;

	    databuf.copyFrom( trc, &ipos );
	}
    }

    return true;
}

} // namespace Seis

#define cTrcChunkSz	1000


int Seis::SequentialReader::nextStep()
{
    if ( !initialized_ && !init() )
	return ErrorOccurred();

    if ( nrdone_ == 0 )
	submitUdfWriterTasks();

    if ( nrdone_ >= totalnr_ )
    {
	if ( is2d_ )
	    dp_->setRefNrs( refnrs_ );

	return Finished();
    }

    if ( Threads::WorkManager::twm().queueSize(queueid_) >
	 100*Threads::WorkManager::twm().nrThreads() )
	return MoreToDo();

    int nrposperchunk = cTrcChunkSz;
    TypeSet<TrcKey>* tks = new TypeSet<TrcKey>;
    if ( !getTrcsPosForRead(nrposperchunk,*tks) )
	{ delete tks; return Finished(); }

    auto* databuf = new RawTrcsSequence( *seissummary_, tks->size() );
    ObjectSet<Scaler>* trcscalers = new ObjectSet<Scaler>;
    trcscalers->allowNull( true );
    if ( databuf ) databuf->setPositions( *tks );
    TypeSet<float> refnrs;
    if ( is2d_ )
	refnrs.setSize( tks->size(), 0.f );

    if ( !databuf || !databuf->isOK() ||
	 !fillTrcsBuffer(rdr_,*tks,*databuf,refnrs,*trcscalers,msg_) )
    {
	if ( !databuf )
	    delete tks;

	delete databuf;
	delete trcscalers;
	msg_.append( tr("Cannot allocate trace data"), true );
	return ErrorOccurred();
    }

    if ( is2d_ ) refnrs_.append( refnrs );
    auto* task = new ArrayFiller( *databuf, dpzsamp_, samedatachar_,
				  needresampling_, components_,
				  compscalers_, outcomponents_, *dp_, is2d_,
				  this );
    task->enableWorkControl( true );
    task->setTrcScalers( trcscalers );
    nrdone_ += databuf->nrPositions();
    Threads::WorkManager::twm().addWork(
		Threads::Work(*task,true), 0, queueid_, false, false, true );

    return MoreToDo();
}


bool Seis::SequentialReader::getTrcsPosForRead( int& desirednrpos,
						TypeSet<TrcKey>& tks ) const
{
    tks.setEmpty();
    BinID bid;
    for ( int idx=0; idx<desirednrpos; idx++ )
    {
	if ( !trcsiterator3d_->next(bid) )
	    break;

	tks += TrcKey( tkzs_.hsamp_.survid_, (const Pos::IdxPair&)bid );
    }

    desirednrpos = tks.size();

    return !tks.isEmpty();
}


void Seis::SequentialReader::submitUdfWriterTasks()
{
    if ( trcssampling_->totalSize() >= tkzs_.hsamp_.totalNr() )
	return;

    auto* udfwriters = new TaskGroup;
    for ( int idx=0; idx<dp_->nrComponents(); idx++ )
    {
	auto* udfrstorer =
	    new Array3DUdfTrcRestorer( *trcssampling_,
				       tkzs_.hsamp_, dp_->data(idx) );
	udfrstorer->setParentTask( this );
	udfrstorer->enableWorkControl( true );
	udfwriters->addTask( udfrstorer );
    }

    Threads::WorkManager::twm().addWork(
	    Threads::Work(*udfwriters,true),0,queueid_,false,false,true);
}
