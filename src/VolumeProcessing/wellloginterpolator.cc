/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "wellloginterpolator.h"

#include "fftfilter.h"
#include "gridder2d.h"
#include "interpollayermodel.h"
#include "seisdatapack.h"
#include "survinfo.h"
#include "welld2tmodel.h"
#include "welldata.h"
#include "wellextractdata.h"
#include "welllog.h"
#include "welllogset.h"
#include "wellman.h"
#include "wellmarker.h"
#include "welltrack.h"


namespace VolProc
{

static const char* sKeyNrWells()	{ return "Nr of wells"; }
static const char* sKeyWellLogID()	{ return "WellLog ID"; }
static const char* sKeyLogName()	{ return "Log name"; }
static const char* sKeyAlgoName()	{ return "Algorithm"; }
static const char* sKeyLayerModel()	{ return "Layer Model"; }
static const char* sKeyLogExtension()	{ return "Extend logs"; }
static const char* sKeyExtrapolationType()	{ return "Log extrapolation"; }

class WellLogInfo
{
public:
WellLogInfo( const MultiID& mid, const char* lognm,
	     const Well::ExtractParams& params,
	     OD::ExtrapolationType extrapoltype )
    : mid_(mid)
    , logname_(lognm)
    , params_(params)
{
    logfunc_.setExtrapolateType( extrapoltype );
    mdfunc_.setExtrapolateType( extrapoltype );
}


~WellLogInfo()
{
    delete track_;
}


bool init( InterpolationLayerModel& layermodel )
{
    const bool zistime = SI().zIsTime();
    Well::LoadReqs lreqs( Well::Inf, Well::Trck );
    lreqs.addLog( logname_.buf() );
    if ( zistime )
	lreqs.add( Well::D2T );

    if ( params_.zselection_ == Well::ZRangeSelector::Markers )
    {
	if ( StringView(params_.topMarker()) !=
				Well::ZRangeSelector::sKeyDataStart() ||
	     StringView(params_.botMarker()) !=
				Well::ZRangeSelector::sKeyDataEnd() )
	    lreqs.add( Well::Mrkrs );
    }

    ConstRefMan<Well::Data> wd = Well::MGR().get( mid_, lreqs );
    if ( !wd )
	return false;

    if ( lreqs.includes(Well::Mrkrs) )
    {
	if ( (StringView(params_.topMarker()) !=
		Well::ZRangeSelector::sKeyDataStart() &&
		!wd->markers().getByName(params_.topMarker())) ||
	     (StringView(params_.sKeyBotMrk()) !=
	        Well::ZRangeSelector::sKeyDataEnd() &&
		!wd->markers().getByName(params_.botMarker())) )
	    return false;
    }

    delete track_;
    track_ = new Well::Track( wd->track() );
    if ( !getTrackSampling(wd->d2TModel()) )
	return false;

    layermodel.addSampling( bbox_.hsamp_ );
    if ( zistime )
	track_->toTime( *wd );

    const Well::Log* log = wd->logs().getLog( logname_.buf() );
    if ( !log || !log->isLoaded() )
	return false;

    logisvelocity_ = log->propType() == Mnemonic::Vel;

    PtrMan<Well::Log> usedlog = applyFilter( *wd, *log );
    if ( !usedlog )
	return false;

    return createInterpolationFunctions( layermodel, *usedlog.ptr() );
}


bool getTrackSampling( const Well::D2TModel* d2tmodel )
{
    Well::SimpleTrackSampler wts( *track_, d2tmodel, false, true );
    if ( !wts.execute() )
	return false;

    TrcKeySampling& tks = bbox_.hsamp_;
    const OD::GeomSystem gs = tks.geomsystem_;
    tks.init( false );
    TypeSet<BinID> trackpos;
    wts.getBIDs( trackpos );
    for ( int idx=0; idx<trackpos.size(); idx++ )
	tks.include( trackpos[idx] );

    tks.geomsystem_ = gs;

    return tks.isDefined();
}

#define cLogStepFact 10

Well::Log* applyFilter( const Well::Data& wd, const Well::Log& log ) const
{
    const Well::Track& track = wd.track();
    const Well::D2TModel* d2t = wd.d2TModel();
    Interval<float> mdrg;
    if ( wd.logs().isPresent(log.name().buf()) )
    {
	uiString errmsg;
	const BufferStringSet lognms( log.name().buf() );
	mdrg = params_.calcFrom( wd, lognms, errmsg );
    }
    else
	mdrg = log.dahRange();

    if ( mdrg.isUdf() )
	return nullptr;

    Interval<float> zrg;
    const bool zintime = SI().zIsTime();
    if ( zintime )
    {
	if ( !d2t )
	    return nullptr;

	zrg.start_ = d2t->getTime( mdrg.start_, track );
	zrg.stop_ = d2t->getTime( mdrg.stop_, track );
	if ( zrg.isUdf() )
	    return nullptr;
    }
    else
	zrg = track.zRange();

    ObjectSet<const Well::Log> logs;
    logs += &log;
    const float extractstep = bbox_.zsamp_.step_ / cLogStepFact;
    Well::LogSampler ls( d2t, &track, zrg, zintime, extractstep,
			 zintime, params_.samppol_, logs );
    Well::LogSampler lsnear( d2t, &track, zrg, zintime, extractstep,
			     zintime, Stats::TakeNearest, logs );
    if ( !ls.execute() || !lsnear.execute() )
	return nullptr;

    const int nrz = ls.nrZSamples();
    Array1DImpl<float> reglog( nrz );
    const int logidx = logs.size()-1;
    for ( int idz=0; idz<nrz; idz++ )
    {
	const float val = ls.getLogVal( logidx, idz );
	const float outval = mIsUdf(val) ? lsnear.getLogVal(logidx,idz) : val;
	reglog.set( idz, outval );
    }

    FFTFilter filter( nrz, extractstep );
    filter.setLowPass( 1.f / (2.f*bbox_.zsamp_.step_) );
    if ( !filter.apply(reglog) )
	return nullptr;

    auto* filteredlog = new Well::Log;
    const int intstep = mNINT32(cLogStepFact);
    for ( int idz=0; idz<nrz; idz+=intstep )
    {
	const float md = ls.getDah( idz );
	if ( mIsUdf(md) )
	    continue;

	filteredlog->addValue( md, reglog.get(idz) );
    }

    if ( filteredlog->isEmpty() )
    {
	delete filteredlog;
	return nullptr;
    }

    return filteredlog;
}


bool createInterpolationFunctions( const InterpolationLayerModel& layermodel,
				   const Well::Log& log )
{
    logfunc_.setEmpty();
    mdfunc_.setEmpty();

    const TrcKeySampling& hsamp = bbox_.hsamp_;
    const int nrlogvals = log.size();
    for ( int idz=0; idz<nrlogvals; idz++ )
    {
	const float md = log.dah( idz );
	const float logval = log.value( idz );
	const Coord3 pos = track_->getPos( md );
	const TrcKey tk = hsamp.toTrcKey( pos );
        const float layerz = layermodel.getLayerIndex( tk, sCast(float,pos.z_));
	if ( mIsUdf(layerz) || mIsUdf(logval) )
	    continue;

	logfunc_.add( layerz, logval );
	mdfunc_.add( layerz, md );
    }

    return !logfunc_.isEmpty();
}

    Well::Track*		track_			= nullptr;
    TrcKeyZSampling		bbox_;
    MultiID			mid_;
    BufferString		logname_;
    bool			logisvelocity_		= false;
    Well::ExtractParams		params_;
    PointBasedMathFunction	logfunc_;
    PointBasedMathFunction	mdfunc_;

};



WellLogInterpolator::WellLogInterpolator()
    : invdistgridder_(new InverseDistanceGridder2D())
{}


WellLogInterpolator::~WellLogInterpolator()
{
    releaseData();
}


void WellLogInterpolator::releaseData()
{
    Step::releaseData();
    deleteAndNullPtr( gridder_ );
    deleteAndNullPtr( layermodel_ );
    deepErase( infos_ );
    deleteAndNullPtr( invdistgridder_ );
}


void WellLogInterpolator::setLayerModel( InterpolationLayerModel* mdl )
{
    delete layermodel_;
    layermodel_ = mdl;
}


const InterpolationLayerModel* WellLogInterpolator::getLayerModel() const
{ return layermodel_; }


void WellLogInterpolator::setGridder( const char* nm, float radius )
{
    delete gridder_;

    if ( StringView(nm) == RadialBasisFunctionGridder2D::sFactoryKeyword() )
    {
	gridder_ = new RadialBasisFunctionGridder2D();
	trendorder_ = PolyTrend::Order0;
	return;
    }

    if ( StringView(nm) ==  TriangulatedGridder2D::sFactoryKeyword() )
    {
	gridder_ = new TriangulatedGridder2D();
	trendorder_ = PolyTrend::None;
	return;
    }

    if ( StringView(nm) == InverseDistanceGridder2D::sFactoryKeyword() )
    {
	InverseDistanceGridder2D* invgrid = new InverseDistanceGridder2D();
	gridder_ = invgrid;
	trendorder_ = PolyTrend::None;
	if ( !mIsUdf(radius) )
	    invgrid->setSearchRadius( radius );

	return;
    }
}


void WellLogInterpolator::setLogExtrapolateType( OD::ExtrapolationType type )
{
    logextrapoltype_ = type;
}


OD::ExtrapolationType WellLogInterpolator::logExtrapolateType() const
{
    return logextrapoltype_;
}


const char* WellLogInterpolator::getGridderName() const
{
    mDynamicCastGet( InverseDistanceGridder2D*, invgrid, gridder_ );
    if ( invgrid )
	return invgrid->factoryKeyword();

    mDynamicCastGet( TriangulatedGridder2D*, trigrid, gridder_ );
    if ( trigrid )
	return trigrid->factoryKeyword();

    mDynamicCastGet( RadialBasisFunctionGridder2D*, rbfgrid, gridder_ );
    if ( rbfgrid )
	return rbfgrid->factoryKeyword();

    return 0;
}


float WellLogInterpolator::getSearchRadius() const
{
    mDynamicCastGet( InverseDistanceGridder2D*, invgrid, gridder_ );
    return invgrid ? invgrid->getSearchRadius() : mUdf( float );
}


bool WellLogInterpolator::is2D() const
{ return false; }


void WellLogInterpolator::setWellData( const TypeSet<MultiID>& ids,
				       const char* lognm )
{
    wellmids_ = ids;
    logname_ = lognm;
}


void WellLogInterpolator::getWellNames( BufferStringSet& res ) const
{
    for ( int idx=0; idx<wellmids_.size(); idx++ )
    {
	ConstRefMan<Well::Data> data = Well::MGR().get( wellmids_[idx],
						    Well::LoadReqs(Well::Inf) );
	if ( data )
	    res.add( data->name() );
    }
}


const char* WellLogInterpolator::getLogName() const
{ return logname_.buf(); }

void WellLogInterpolator::getWellIDs( TypeSet<MultiID>& ids ) const
{ ids = wellmids_; }


void WellLogInterpolator::setWellExtractParams(
					const Well::ExtractParams& params )
{
    params_ = params;
}


bool WellLogInterpolator::prepareComp( int )
{
    RegularSeisDataPack* output = getOutput( getOutputSlotID(0) );
    if ( !output || output->isEmpty() || is2D() )
	return false;

    if ( !gridder_ )
	{ errmsg_ = tr("Cannot retrieve gridding method"); return false; }

    if ( !layermodel_ || !layermodel_->prepare(output->sampling()) )
    {
	errmsg_ = tr("Could not prepare the interpolation model");
	return false;
    }

    const TrcKeySampling& hs = output->sampling().hsamp_;
    outputinlrg_ = hs.inlRange();
    outputcrlrg_ = hs.crlRange();
    uiStringSet errmsgs;
    for ( int idx=0; idx<wellmids_.size(); idx++ )
    {
	auto* info = new WellLogInfo( wellmids_[idx], logname_,
				      params_, logextrapoltype_ );
	if ( !info->init(*layermodel_) )
	{
	    RefMan<Well::Data> wd = Well::MGR().get( wellmids_[idx],
						 Well::LoadReqs(Well::Inf) );
	    if ( wd )
	    {
		errmsgs.add( tr("Cannot load log '%1' for well '%2'")
				    .arg( logname_ ).arg( wd->name() ) );
	    }
	    else
	    {
		errmsgs.add( tr("Cannot load log '%1' for well with ID '%2'")
				    .arg( logname_ ).arg( wellmids_[idx] ) );
	    }
	    delete info;
	    continue;
	}

	infos_ += info;
    }

    if ( !errmsgs.isEmpty() )
    {
	errmsg_ = errmsgs.cat();
	deepErase( infos_ );
	return false;
    }

    if ( infos_.isEmpty() )
    {
	errmsg_ = tr("All wells rejected for processing");
	return false;
    }

    doinverse_ = infos_[0]->logisvelocity_;

    return true;
}

static TrcKeySampling getWorkArea( const BinID& bid, int so )
{
    const TrcKeySampling sitks( true );
    if ( mIsUdf(so) )
	return sitks;

    TrcKeySampling tks( true );
    tks.start_ = BinID(bid.inl()-so,bid.crl()-so);
    tks.stop_ = BinID(bid.inl()+so,bid.crl()+so);
    tks.limitTo( sitks );
    return tks;
}


static void getCornerPoints( const BinID& bid, int so, TypeSet<Coord>& corners )
{
    corners.setEmpty();
    TypeSet<BinID> cornerbids;
    cornerbids.add( bid );

    const TrcKeyZSampling tkzs( SI().sampling(false) );
    const TrcKeySampling tks = getWorkArea( bid, so );

    cornerbids.addIfNew( BinID( tks.start_.inl(), tks.start_.crl() ) );
    cornerbids.addIfNew( BinID( tks.start_.inl(), tks.stop_.crl() ) );
    cornerbids.addIfNew( BinID( tks.stop_.inl(), tks.start_.crl() ) );
    cornerbids.addIfNew( BinID( tks.stop_.inl(), tks.stop_.crl() ) );

    for ( int idx=1; idx<cornerbids.size(); idx++ )
    {
	const BinID& cornerbid = cornerbids[idx];
	corners.add( tks.toCoord(cornerbid) );
    }
}


static void addCornerPoints( const Gridder2D& gridder,
			     Gridder2D& invdistgridder,
			     const TypeSet<Coord>& corners,
			     TypeSet<Coord>& points, TypeSet<float>& vals )
{
    if ( BufferString(gridder.factoryKeyword()) ==
	    InverseDistanceGridder2D::sFactoryKeyword() ||
	    points.size() < 2 )
	return;

    TypeSet<Coord> initialpoints( points );
    TypeSet<float> initialvals( vals );
    invdistgridder.setPoints( initialpoints );
    invdistgridder.setValues( initialvals );

    for ( int idx=0; idx<corners.size(); idx++ )
    {
	const Coord& gridpoint = corners[idx];
	const float cornerval = invdistgridder.getValue( gridpoint );
	if ( mIsUdf(cornerval) )
	    continue;

	points += gridpoint;
	vals += cornerval;
    }
}


bool WellLogInterpolator::computeBinID( const BinID& bid, int )
{
    if ( !outputinlrg_.includes( bid.inl(), true ) ||
	 !outputcrlrg_.includes( bid.crl(), true ) ||
	 (bid.inl()-outputinlrg_.start_)%outputinlrg_.step_ ||
	 (bid.crl()-outputcrlrg_.start_)%outputcrlrg_.step_ )
	return true;

    const TrcKeySampling tks = getWorkArea( bid, workareastepout_ );
    RegularSeisDataPack* output = getOutput( getOutputSlotID(0) );
    Array3D<float>& outputarray = output->data(0);
    const int nrz = output->sampling().nrZ();
    const int nrwells = infos_.size();
    TypeSet<int> wells2use;
    for ( int iwell=0; iwell<nrwells; iwell++ )
    {
	const Coord pos = infos_[iwell]->track_->pos(0);
	if ( !tks.includes(SI().transform(pos),true) )
	    continue;

	wells2use += iwell;
    }

    TypeSet<Coord> corners;
    getCornerPoints( bid, workareastepout_, corners );

    const TrcKeySampling& hs = output->sampling().hsamp_;
    const int outputinlidx = outputinlrg_.nearestIndex( bid.inl() );
    const int outputcrlidx = outputcrlrg_.nearestIndex( bid.crl() );
    const Coord gridpoint( hs.toCoord(bid) );
    TrcKey tk = hs.trcKeyAt( 0 );
    tk.setPosition( bid );
    Gridder2D* gridder = gridder_->clone();
    Gridder2D* invdistgridder = invdistgridder_->clone();
    TypeSet<Coord> points;
    TypeSet<float> logvals;
    for ( int idz=0; idz<nrz; idz++ )
    {
	const float z = output->sampling().zsamp_.atIndex( idz );
	const float layeridx = layermodel_->getLayerIndex( tk, z );
	if ( mIsUdf(layeridx) )
	{
	    outputarray.set( outputinlidx, outputcrlidx, idz, mUdf(float) );
	    continue;
	}

	points.setEmpty();
	logvals.setEmpty();
	for ( int idw=0; idw<wells2use.size(); idw++ )
	{
	    const int iwell = wells2use[idw];
	    const float md = infos_[iwell]->mdfunc_.getValue( layeridx );
	    const Coord pos = infos_[iwell]->track_->getPos( md ).coord();
	    const float logval = infos_[iwell]->logfunc_.getValue( layeridx );
	    if ( mIsUdf(md) || mIsUdf(logval) || mIsUdf(pos) )
		continue;

	    points += pos;
	    logvals += doinverse_ ? 1.f / logval : logval;
	}

	if ( points.isEmpty() )
	{
	    outputarray.set( outputinlidx, outputcrlidx, idz, mUdf(float) );
	    continue;
	}

	addCornerPoints( *gridder, *invdistgridder, corners, points, logvals );
	if ( !gridder->setPoints(points) || !gridder->setValues(logvals) )
	{
	    outputarray.set( outputinlidx, outputcrlidx, idz, mUdf(float) );
	    continue;
	}

	gridder->setTrend( trendorder_ );
	float val = gridder->getValue( gridpoint );
	if ( doinverse_ && !mIsUdf(val) ) val = 1.f / val;
	outputarray.set( outputinlidx, outputcrlidx, idz, val );
    }

    delete gridder;
    delete invdistgridder;

    return true;
}


void WellLogInterpolator::fillPar( IOPar& pars ) const
{
    Step::fillPar( pars );

    params_.fillPar( pars );

    pars.set( sKeyAlgoName(), getGridderName() );
    if ( gridder_ )
	gridder_->fillPar( pars );

    pars.set( sKeyLogName(), logname_ );
    pars.set( sKeyNrWells(), wellmids_.size() );
    pars.set( sKeyExtrapolationType(), OD::toString(logextrapoltype_) );

    for ( int idx=0; idx<wellmids_.size(); idx++ )
    {
	const BufferString key = IOPar::compKey( sKeyWellLogID(), idx );
	pars.set( key, wellmids_[idx] );
    }

    if ( layermodel_ )
    {
	IOPar lmpar;
	layermodel_->fillPar( lmpar );
	pars.mergeComp( lmpar, sKeyLayerModel() );
    }
}


bool WellLogInterpolator::usePar( const IOPar& pars )
{
    if ( !Step::usePar(pars) )
	return false;

    const bool hassamplepol = pars.hasKey(
					Well::ExtractParams::sKeySamplePol() );
    const Stats::UpscaleType samppol = params_.samppol_;
    params_.usePar( pars );
    if ( !hassamplepol )
	params_.samppol_ = samppol;

    pars.get( sKeyLogName(), logname_ );

    bool doextrapol = true;
    if ( pars.getYN(sKeyLogExtension(),doextrapol) )
    {
	logextrapoltype_ = doextrapol ? OD::ExtrapolationType::EndValue
				      : OD::ExtrapolationType::None;
    }
    else
    {
	BufferString typestr;
	pars.get( sKeyExtrapolationType(), typestr );
	logextrapoltype_ = OD::parseEnumExtrapolationType( typestr );
    }

    workareastepout_ = mUdf(int);
    pars.get( "Stepout", workareastepout_ );

    wellmids_.erase();
    int nrwells = 0;
    pars.get( sKeyNrWells(), nrwells );
    for ( int idx=0; idx<nrwells; idx++ )
    {
	MultiID mid;
	const BufferString key = IOPar::compKey( sKeyWellLogID(), idx );
	if ( pars.get(key,mid) )
	    wellmids_ += mid;
    }

    float radius = mUdf(float);
    pars.get( InverseDistanceGridder2D::sKeySearchRadius(), radius );
    BufferString nm;
    pars.get( sKeyAlgoName(), nm );
    setGridder( nm.buf(), radius );

    PtrMan<IOPar> lmpar = pars.subselect( sKeyLayerModel() );
    BufferString lmtype( ZSliceInterpolationModel::sFactoryKeyword() );
    if ( lmpar )
	lmpar->get( InterpolationLayerModel::sKeyModelType(), lmtype );

    delete layermodel_;
    layermodel_ = InterpolationLayerModel::factory().create( lmtype );
    if ( !layermodel_ || (lmpar && !layermodel_->usePar(*lmpar)) )
	deleteAndNullPtr( layermodel_ );

    return true;
}


od_int64 WellLogInterpolator::extraMemoryUsage( OutputSlotID,
	const TrcKeySampling& hsamp, const StepInterval<int>& ) const
{
    return layermodel_ ? layermodel_->getMemoryUsage( hsamp ) : 0;
}


} // namespace VolProc
