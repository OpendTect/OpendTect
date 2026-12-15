/*+
 * (C) dGB Beheer B.V.; (LICENSE) http://opendtect.org/OpendTect_license.txt
 * AUTHOR   : Bert
 * DATE     : Aug 2003
-*/


#include "wellhdf5writer.h"

#include "file.h"
#include "filepath.h"
#include "genc.h"
#include "hdf5arraynd.h"
#include "ioman.h"
#include "iostrm.h"
#include "jsonkeystrs.h"
#include "keystrs.h"
#include "odjson.h"
#include "welld2tmodel.h"
#include "welldata.h"
#include "welldisp.h"
#include "wellio.h"
#include "welllog.h"
#include "welllogset.h"
#include "wellmarker.h"
#include "wellreader.h"
#include "welltrack.h"
#include "welltransl.h"


namespace Well
{
    static const int nrrowsperblock = 20;
};



Well::HDF5Writer::HDF5Writer( const char* fnm, const Data& wd,
			      uiString& errmsg )
    : WriteAccess(wd)
    , errmsg_(errmsg)
{
    init( fnm );
}


Well::HDF5Writer::HDF5Writer( const IOObj& ioobj, const Data& wd,
			      uiString& errmsg )
    : WriteAccess(wd)
    , errmsg_(errmsg)
{
    if ( !useHDF5(ioobj,errmsg_) || !errmsg_.isEmpty() )
	return;

    bool fnmchgd = false;
    init( ioobj.mainFileName(), &fnmchgd );
    if ( errmsg_.isEmpty() && fnmchgd )
    {
	PtrMan<IOObj> ioobjclone = ioobj.clone();
	mDynamicCastGet(IOStream*,iostrm,ioobjclone.ptr())
	if ( iostrm )
	{
	    iostrm->fileSpec().setFileName( filename_ );
	    IOM().commitChanges( *iostrm );
	}
    }
}


Well::HDF5Writer::~HDF5Writer()
{
}


bool Well::HDF5Writer::useHDF5( const IOObj& ioobj, uiString& emsg )
{
    const BufferString fnm( ioobj.mainFileName() );
    bool usehdf = HDF5::isEnabled( HDF5::sWellType() );
    emsg.setEmpty();
    if ( !File::isEmpty(fnm) )
    {
	if ( File::exists(fnm) )
	{
	    usehdf = HDF5::isHDF5File( fnm );
	    if ( usehdf && !HDF5::isAvailable() )
		emsg = HDF5::Access::sHDF5NotAvailable( fnm );
	}
	else
	{
	    const FilePath fp( fnm );
	    const Translator* hdfwelltr = hdfWellTranslator::instance();
	    usehdf = hdfwelltr &&
		     StringView(fp.extension()) == hdfwelltr->defExtension();
	}
    }

    return usehdf;
}


bool Well::HDF5Writer::convSubgrpNamesToIndexes(
					    const BufferStringSet& subgrpnms,
					    TypeSet<int>& subgrpidxs,
					    bool needssort )
{
    subgrpidxs.erase();
    TypeSet<int> subidxs;
    for ( const auto* subgrpnm : subgrpnms )
    {
	const FilePath fp( subgrpnm->buf() );
	const auto& subgrpidxstr = fp.fileName();
	const int subidx = subgrpidxstr.isNumber() ?
			   subgrpidxstr.toInt() : mUdf( int );
	if ( subidx <= 0 || mIsUdf(subidx) )
	    return false;

	subidxs += subidx;
    }

    if ( needssort )
	sort(subidxs);

    subgrpidxs = subidxs;
    return true;
}


HDF5::Reader* Well::HDF5Writer::createCoupledHDFReader() const
{
    return wrr_ ? wrr_->createCoupledReader() : nullptr;
}


void Well::HDF5Writer::init( const char* inpfnm, bool* fnmchgd )
{
    const BufferString orgfnm( inpfnm );
    if ( orgfnm.isEmpty() || !HDF5::isAvailable() )
    {
	errmsg_ = HDF5::Access::sHDF5NotAvailable( orgfnm );
	return;
    }

    wrr_ = HDF5::mkWriter().release();
    if ( !wrr_ )
    {
	pErrMsg("Available but no writer?");
	return;
    }

    filename_.set( orgfnm );
    if ( fnmchgd )
    {
	FilePath fp( orgfnm );
	fp.setExtension( HDF5::Access::sFileExtension() );
	filename_.set( fp.fullPath() );
	*fnmchgd = filename_ != orgfnm;
    }

    if ( !File::exists(filename_.buf()) )
	initGroups();
}


bool Well::HDF5Writer::initGroups()
{
    if ( !ensureFileOpen() )
	return false;

    uiRetVal uirv;
    if ( wrr_->ensureGroup(sTrackGrpName(),uirv).isUdf() )
	return false;
    if ( wrr_->ensureGroup(sLogsGrpName(),uirv).isUdf() )
	return false;
    if ( wrr_->ensureGroup(sMarkersGrpName(),uirv).isUdf() )
	return false;
    if ( wrr_->ensureGroup(sTDsGrpName(),uirv).isUdf() )
	return false;
    if ( wrr_->ensureGroup(sCSsGrpName(),uirv).isUdf() )
	return false;
    if ( wrr_->ensureGroup(sDispParsGrpName(),uirv).isUdf() )
	return false;

    return true;
}


bool Well::HDF5Writer::isFunctional() const
{
    return wrr_ && !filename_.isEmpty();
}


bool Well::HDF5Writer::canWriteInParallel() const
{
    return HDF5Access::isParallelEnabled();
}


bool Well::HDF5Writer::ensureFileOpen() const
{
    if ( !wrr_ )
	return false;
    if ( wrr_->isOpen() )
	return true;
    if ( filename_.isEmpty() )
	return false;

    auto& wrr = cCast(HDF5::Writer&,*wrr_);
    const bool neededit = HDF5::isHDF5File( filename_ );
    uiRetVal uirv = neededit
		  ? wrr.open4Edit( filename_ )
		  : wrr.open( filename_ );

    if ( !uirv.isOK() )
    {
	const_cast<HDF5Writer*>(this)->wrr_ = nullptr;
	errmsg_.set( uirv );
	return false;
    }

    return true;
}


bool Well::HDF5Writer::put() const
{
    return putInfo()
	&& putTrack()
	&& putCSMdl()
	&& putD2T()
	&& putMarkers()
	&& putLogs()
	&& putDispProps();
}


void Well::HDF5Writer::putDepthUnit( IOPar& iop ) const
{
    iop.set( sKey::DepthUnit(),
	     UnitOfMeasure::surveyDefDepthStorageUnit()->name() );
}


void Well::HDF5Writer::ensureCorrectDSSize( const HDF5::DataSetKey& dsky,
				int dim0, int dim1, uiRetVal& uirv ) const
{
    const int nrdims = dim1 > 0 ? 2 : 1;
    PtrMan<ArrayNDInfo> arrinf;
    if ( nrdims == 1 )
	arrinf = new Array1DInfoImpl( dim0 );
    else
	arrinf = new Array2DInfoImpl( dim0, dim1 );

    auto& wrr = cCast(HDF5::Writer&,*wrr_);
    uirv = wrr.resizeDataSet( dsky, *arrinf );
}


bool Well::HDF5Writer::putInfo() const
{
    if ( !ensureFileOpen() )
	return false;

    const_cast<Data&>( wd_ ).updateSurfaceCoord();

    auto& wrr = cCast(HDF5::Writer&,*wrr_);

    IOPar iop;
    wd_.info().fillPar( iop );
    putDepthUnit( iop );
    uiRetVal uirv = wrr.set( iop );
    mErrRetIfUiRvNotOK( HDF5::DataSetKey() );

    return true;
}


bool Well::HDF5Writer::putTrack() const
{
    if ( !putInfo() )
	return false;

    if ( !ensureFileOpen() )
	return false;

    auto& wrr = cCast(HDF5::Writer&,*wrr_);

    const int sz = wd_.track().size();
    Array2DImpl<double> crdarr( sz, 3 );
    Array1DImpl<double> mdarr( sz );
    TrackIter iter( wd_.track() ); // this locks not yet
    while ( iter.next() )
    {
	const Coord3 c = iter.pos();
	const int idx = iter.curIdx();
	crdarr.set( idx, 0, c.x_ );
	crdarr.set( idx, 1, c.y_ );
	crdarr.set( idx, 2, c.z_ );
	mdarr.set( idx, iter.dah() );
    }
    iter.retire();

    HDF5::DataSetKey dsky( sTrackGrpName(), "" );
    dsky.setMaximumSize( 0, nrrowsperblock );
    dsky.setDataSetName( sCoordsDSName() );
    const Array1DInfoImpl changedir( 1 );

    uiRetVal uirv;
    wrr.createDataSetIfMissing( dsky, OD::F64, crdarr.info(), changedir );
    ensureCorrectDSSize( dsky, iter.size(), 3, uirv );
    mErrRetIfUiRvNotOK( trackdsky );
    HDF5::ArrayNDTool<double> arrtool( crdarr );
    uirv = arrtool.put( wrr, dsky );
    mErrRetIfUiRvNotOK( dsky );

    dsky.setDataSetName( sMDsDSName() );
    wrr.createDataSetIfMissing( dsky, OD::F64, mdarr.info(), changedir );
    ensureCorrectDSSize( dsky, iter.size(), -1, uirv );
    uirv = wrr.put( dsky, mdarr.arr(), sz );
    mErrRetIfUiRvNotOK( dsky );

    return true;
}


bool Well::HDF5Writer::doPutD2T( bool csmdl ) const
{
    if ( !ensureFileOpen() )
	return false;

    const D2TModel* d2t = csmdl ? wd_.checkShotModel(): wd_.d2TModel();
    if ( !d2t )
	return true;

    D2TModelIter iter( *d2t ); // this locks not yet
    const int sz = iter.size();
    Array1DImpl<double> mdarr( sz );
    Array1DImpl<double> timearr( sz );
    while ( iter.next() )
    {
	const int idx = iter.curIdx();
	mdarr.set( idx, iter.dah() );
	timearr.set( idx, iter.t() );
    }
    iter.retire();

    auto& wrr = cCast(HDF5::Writer&,*wrr_);

    uiRetVal uirv;
    const int modelid = 0; // TODO: suppport multiple models
    const HDF5::DataSetKey grpky =
    HDF5::DataSetKey::groupKey( csmdl ? sCSsGrpName() : sTDsGrpName(),
				toString(modelid) );
    if ( !wrr.ensureGroup(grpky.groupName(),uirv).isValid() )
	return false;

    HDF5::DataSetKey dsky( nullptr, sMDsDSName() );
    dsky.setGroupName( grpky.fullDataSetName() );
    dsky.setMaximumSize( 0, nrrowsperblock );
    const Array1DInfoImpl changedir( 1 );
    wrr.createDataSetIfMissing( dsky, OD::F64, mdarr.info(), changedir );

    ensureCorrectDSSize( dsky, sz, -1, uirv );
    HDF5::ArrayNDTool<double> arrtool( mdarr );
    uirv = arrtool.put( wrr, dsky );
    mErrRetIfUiRvNotOK( dsky );

    dsky.setDataSetName( sTWTsDSName() );
    wrr.createDataSetIfMissing( dsky, OD::F64, timearr.info(), changedir );
    ensureCorrectDSSize( dsky, sz, -1, uirv );
    uirv = wrr.put( dsky, timearr.arr(), sz );
    mErrRetIfUiRvNotOK( dsky );

    dsky.setDataSetName( "" );
    IOPar iop;
    d2t->fillHeaderPar( iop );
    putDepthUnit( iop );
    uirv = wrr.set( iop, &dsky );
    mErrRetIfUiRvNotOK( dsky );

    return true;
}


bool Well::HDF5Writer::putD2T() const
{
    return doPutD2T( false );
}


bool Well::HDF5Writer::putCSMdl() const
{
    return doPutD2T( true );
}


bool Well::HDF5Writer::putLogs() const
{
    invalidateLogCache();
    if ( !ensureFileOpen() )
	return false;

    PtrMan<HDF5::Reader> rdr = createCoupledHDFReader();
    if ( !rdr )
    {
	errmsg_.set( mINTERNAL("Write logs: cannot create coupled reader") );
	return false;
    }

    BufferStringSet subgrps; // links' names
    rdr->getSubGroups( sLogsGrpName(), subgrps );

    TypeSet<int> subgrpidxs;
    if ( !convSubgrpNamesToIndexes(subgrps, subgrpidxs, true) ||
	 subgrpidxs.size() != subgrps.size() )
    {
	errmsg_.set( mINTERNAL("Finding log idx: "
			       "cannot convert subgrp names to indexes") );
	return false;
    }

    HDF5::DataSetKey logdsky( sLogsGrpName() );
    logdsky.setMaximumSize( 0, nrrowsperblock );

    const LogSet& logs = wd_.logs();

    for ( int idx=0; idx<subgrpidxs.size(); idx++ ) // Soft delete first
    {
	HDF5::DataSetKey dsky = logdsky;
	dsky.setDataSetName( toString(subgrpidxs[idx]) );
	HDF5::DataSetKey grpkey;
	grpkey.setGroupName( dsky.fullDataSetName() );
	BufferString grpname = grpkey.fullDataSetName();

	if ( rdr->hasGroup(grpname.buf()) )
	{
	    IOPar iop;
	    const uiRetVal uirv = rdr->get( iop, &grpkey );
	    if ( !uirv.isOK() || iop.isEmpty() )
		continue;

	    BufferString lognm;
	    iop.get( sKey::Name(), lognm );
	    const auto* wl = logs.getLog( lognm );
	    if ( !wl && !setLogAttribs(grpkey, nullptr) )
	    {
		errmsg_.set( mINTERNAL("Write logs: cannot delete log") );
		return false;
	    }
	}
	else
	{
	    errmsg_.set( mINTERNAL("Write logs: cannot find log group") );
	    return false;
	}
    }

    for ( int idx=0; idx<logs.size(); idx++ ) // Put existing and new logs
    {
	const auto& wl = logs.getLogByIdx( idx );
	const bool success = putLog( wl );
	if ( !success )
	{
	    errmsg_.set( mINTERNAL("Write logs: cannot write log") );
	    return false;
	}
    }

    return putDefLogs();
}

bool Well::HDF5Writer::putDefLogs() const
{
    IOPar defiop;
    wd_.logs().defaultLogFillPar( defiop );
    PtrMan<IOPar> defmniop = defiop.subselect( Well::LogSet::sKeyDefMnem() );
    if ( !defmniop )
	return true;

    const HDF5::DataSetKey dsky( sLogsGrpName(), nullptr );
    if ( !ensureFileOpen() )
	return false;

    auto& wrr = cCast(HDF5::Writer&,*wrr_);
    OD::JSON::Array jsonarr( true );
    IOParIterator iter( *defmniop.ptr() );
    BufferString key, val;
    while( iter.next(key,val) )
    {
	OD::JSON::Object* subobj = jsonarr.add( new OD::JSON::Object );
	subobj->set( sJSONKey::Mnemonic(), key.buf() );
	subobj->set( sJSONKey::Log(), val.buf() );
    }

    const uiRetVal uirv = wrr.writeJSonAttribute( Well::LogSet::sKeyDefMnem(),
						  jsonarr, &dsky );
    return uirv.isOK();
}


bool Well::HDF5Writer::setLogAttribs( const HDF5::DataSetKey& dsky,
				      const Log* wl ) const
{
    IOPar iop;
    if ( wl )
    {
	iop = wl->pars();
	const bool havepars = !iop.isEmpty();
	iop.set( sKey::Name(), wl->name() );
	const BufferString uomlbl = wl->unitMeasLabel();
	if ( uomlbl.isEmpty() )
	    iop.removeWithKey( Log::sKeyUnitLbl() );
	else
	    iop.set( Log::sKeyUnitLbl(), uomlbl );

	const bool havemnemonics = !StringView( wl->mnemonicLabel() ).isEmpty();
	if ( havemnemonics )
	    iop.set( Log::sKeyMnemLbl(), wl->mnemonicLabel());
	else
	    iop.removeWithKey( Log::sKeyMnemLbl() );

	iop.set( Log::sKeyHdrInfo(), havepars );
	const Interval<float>& dahrange = wl->dahRange();
	if ( dahrange.isUdf() )
	    iop.removeWithKey( Log::sKeyDahRange() );
	else
	    iop.set( Log::sKeyDahRange(), dahrange.start_, dahrange.stop_ );

	const Interval<float> logrange = wl->valueRange();
	if ( logrange.isUdf() )
	    iop.removeWithKey( Log::sKeyLogRange() );
	else
	    iop.set( Log::sKeyLogRange(), logrange.start_, logrange.stop_ );
    }

    iop.setYN( sKeyLogDel(), !wl );
    auto& wrr = cCast(HDF5::Writer&,*wrr_);
    putDepthUnit( iop );
    const uiRetVal uirv = wrr.set( iop, &dsky );
    return uirv.isOK();
}


bool Well::HDF5Writer::setLastLogIndex( int idx ) const
{
    if ( mIsUdf(idx) )
	return false;

    const int lastlogidx = logcacheok_ ? cachedlastidx_ : getLastLogIndex();
    if ( mIsUdf(lastlogidx) )
	return false;

    if ( idx < lastlogidx )
	return true;

    if ( !ensureFileOpen() )
	return false;

    auto& wrr = cCast( HDF5::Writer&, *wrr_ );
    HDF5::DataSetKey dsky( sLogsGrpName() );
    IOPar iop;
    iop.set( sKeyLastLogID(), idx );
    const uiRetVal uirv = wrr.set( iop, &dsky );
    if ( uirv.isOK() && logcacheok_ )
	cachedlastidx_ = idx;

    return uirv.isOK();
}


int Well::HDF5Writer::getLastLogIndex() const
{
    PtrMan<HDF5::Reader> rdr = createCoupledHDFReader();
    if ( !rdr )
    {
	errmsg_.set( mINTERNAL("Finding last log idx: "
			       "cannot create coupled reader") );
	return mUdf( int );
    }

    BufferStringSet subgrps; // links' names
    rdr->getSubGroups( sLogsGrpName(), subgrps );

    TypeSet<int> subgrpidxs;
    if ( !convSubgrpNamesToIndexes(subgrps, subgrpidxs, true) ||
	 subgrpidxs.size() != subgrps.size() )
    {
	errmsg_.set( mINTERNAL("Finding last log idx: "
			       "cannot convert subgrp names to indexes") );
	return mUdf( int );
    }

    const int lastlogpresent = subgrpidxs.isEmpty() ? 0 : subgrpidxs.last();

    HDF5::DataSetKey logdsky( sLogsGrpName() );
    logdsky.setMaximumSize( 0, nrrowsperblock );

    BufferString grpname = logdsky.fullDataSetName();

    if ( !rdr->hasGroup( grpname.buf() ) )
    {
	errmsg_.set( mINTERNAL("Finding last log idx: "
			       "cannot find existing log group") );
	return mUdf( int );
    }

    IOPar iop;
    int lastbookedlogidx;
    const uiRetVal uirv = rdr->get( iop, &logdsky );

    if ( !uirv.isOK() || iop.isEmpty() ||
	 !iop.get(sKeyLastLogID(), lastbookedlogidx) )
    {
	return mIsUdf( lastlogpresent ) ? mUdf( int ) : lastlogpresent;
    }

    const int lastlogidx = mMAX( lastbookedlogidx, lastlogpresent );

    return mIsUdf( lastlogidx ) ? mUdf( int ) : lastlogidx;
}


void Well::HDF5Writer::invalidateLogCache() const
{
    logcacheok_ = false;
    cachedlognms_.setEmpty();
    cachedlogidxs_.setEmpty();
    cachedlastidx_ = mUdf(int);
}


bool Well::HDF5Writer::fillLogCache() const
{
    invalidateLogCache();
    PtrMan<HDF5::Reader> rdr = createCoupledHDFReader();
    if ( !rdr )
    {
	errmsg_.set( mINTERNAL("Finding log idx: "
			       "cannot create coupled reader") );
	return false;
    }

    BufferStringSet subgrps; // links' names
    rdr->getSubGroups( sLogsGrpName(), subgrps );

    TypeSet<int> subgrpidxs;
    if ( !convSubgrpNamesToIndexes(subgrps, subgrpidxs, true) ||
	 subgrpidxs.size() != subgrps.size() )
    {
	errmsg_.set( mINTERNAL("Finding log idx: "
			       "cannot convert subgrp names to indexes") );
	return false;
    }

    HDF5::DataSetKey logdsky( sLogsGrpName() );
    logdsky.setMaximumSize( 0, nrrowsperblock );

    for ( int idx=0; idx<subgrpidxs.size(); idx++ )
    {
	HDF5::DataSetKey dsky = logdsky;
	dsky.setDataSetName( toString(subgrpidxs[idx]) );
	HDF5::DataSetKey grpkey;
	grpkey.setGroupName( dsky.fullDataSetName() );
	BufferString grpname = grpkey.fullDataSetName();

	if ( !rdr->hasGroup(grpname.buf()) )
	{
	    errmsg_.set( mINTERNAL("Finding log idx: "
				   "cannot find existing log group") );
	    invalidateLogCache();
	    return false;
	}

	IOPar iop;
	const uiRetVal uirv = rdr->get( iop, &grpkey );
	if ( !uirv.isOK() || iop.isEmpty() )
	{
	    // Safer not to write than overwrite the wrong log
	    errmsg_.set( mINTERNAL("Finding log idx: "
				   "cannot read log pars") );
	    invalidateLogCache();
	    return false;
	}

	BufferString lognmbuff;
	iop.get( sKey::Name(), lognmbuff );
	cachedlognms_.add( lognmbuff );
	cachedlogidxs_ += subgrpidxs[idx];
    }

    cachedlastidx_ = getLastLogIndex();
    if ( mIsUdf(cachedlastidx_) )
    {
	invalidateLogCache();
	return false;
    }

    logcacheok_ = true;
    return true;
}


int Well::HDF5Writer::getLogIndex( const char* lognm ) const
{
    if ( !logcacheok_ && !fillLogCache() )
	return mUdf( int );

    const int pos = cachedlognms_.indexOf( lognm );
    if ( cachedlogidxs_.validIdx(pos) )
	return cachedlogidxs_[pos];

    return cachedlastidx_ + 1;
}


bool Well::HDF5Writer::putLog( const Log& wl ) const
{
    if ( !ensureFileOpen() )
	return false;

    LogIter iter( wl );
    const int sz = iter.size();
    Array1DImpl<double> mdarr( sz );
    Array1DImpl<double> valarr( sz );
    while ( iter.next() )
    {
	const int arridx = iter.curIdx();
	mdarr.set( arridx, iter.dah() );
	valarr.set( arridx, iter.value() );
    }
    iter.retire();

    auto& wrr = cCast(HDF5::Writer&,*wrr_);

    const int logidx = getLogIndex( wl.name() );
    if ( mIsUdf(logidx) )
	return false;

    HDF5::DataSetKey grpky =
	    HDF5::DataSetKey::groupKey( sLogsGrpName(), toString(logidx) );

    uiRetVal uirv;

    if ( wrr.ensureGroup(grpky.groupName(),uirv).isUdf() )
	return false;

    HDF5::DataSetKey dsky( nullptr, sMDsDSName() );
    dsky.setGroupName( grpky.fullDataSetName() );

    dsky.setMaximumSize( 0, nrrowsperblock );
    const Array1DInfoImpl changedir( 1 );
    wrr.createDataSetIfMissing( dsky, OD::F64, mdarr.info(), changedir );

    ensureCorrectDSSize( dsky, sz, -1, uirv );
    HDF5::ArrayNDTool<double> arrtool( mdarr );
    uirv = arrtool.put( wrr, dsky );
    mErrRetIfUiRvNotOK( dsky );

    dsky.setDataSetName( sValuesDSName() );
    wrr.createDataSetIfMissing( dsky, OD::F64, valarr.info(), changedir );
    ensureCorrectDSSize( dsky, sz, -1, uirv );
    uirv = wrr.put( dsky, valarr.arr(), sz );
    mErrRetIfUiRvNotOK( dsky );

    if ( logcacheok_ && !cachedlognms_.isPresent(wl.name()) )
    {
	cachedlognms_.add( wl.name() );
	cachedlogidxs_ += logidx;
    }

    return setLogAttribs( grpky, &wl ) && setLastLogIndex( logidx );
}


bool Well::HDF5Writer::renameLog( const char* oldnm, const char* newnm )
{
    if ( !ensureFileOpen() )
	return false;

    const int logidx = getLogIndex( oldnm );
    if ( mIsUdf(logidx) )
	return false;

    const Log* wl = wd_.logs().getLogInfos( oldnm );
    getNonConst( wl )->setName( newnm );

    auto& wrr = cCast(HDF5::Writer&,*wrr_);
    const HDF5::DataSetKey grpky =
	HDF5::DataSetKey::groupKey( sLogsGrpName(), toString(logidx) );
    wrr.setAttribute( sKey::Name().str(), wl->name().buf(), &grpky );
    invalidateLogCache();
    return true;
}


bool Well::HDF5Writer::removeLogs( const BufferStringSet& logstodel ) const
{
    if ( logstodel.isEmpty() )
	return true;

    if ( !ensureFileOpen() )
	return false;

    TypeSet<int> grpindexes;

    for ( int idx = 0; idx < logstodel.size(); idx++ )
    {
	const int logidx = getLogIndex( logstodel.get(idx) );
	if ( mIsUdf(logidx) )
	    return false;

	grpindexes += logidx;
    }

    if ( grpindexes.size() != logstodel.size() )
	return false;

    auto& wwr = cCast( HDF5::Writer&, *wrr_ );

    for ( const auto& grpidx : grpindexes )
    {
	const HDF5::DataSetKey todelgrpkey( sLogsGrpName(), toString(grpidx) );

	if ( !wwr.deleteObject(todelgrpkey) )
	{
	    invalidateLogCache();
	    return false;
	}
    }

    invalidateLogCache();

    return true;
}


bool Well::HDF5Writer::putMarkers() const
{
    if ( !ensureFileOpen() )
	return false;

    const MarkerSet& ms = wd_.markers();
    if ( ms.isEmpty() )
	return true;

    HDF5::DataSetKey dsky( sMarkersGrpName(), "" );
    dsky.setMaximumSize( 0, nrrowsperblock );

    BufferStringSet nms, colors;
    TypeSet<double> mds;
    TypeSet<int> lvlids;
    for ( const auto* mrkr : ms )
    {
	nms.add( mrkr->name() );
	colors.add( mrkr->color().getStdStr() );
	mds.add( mrkr->dah() );
	lvlids.add( mrkr->levelID().asInt() );
    }

    auto& wrr = cCast(HDF5::Writer&,*wrr_);

    const int nrmarkers = ms.size();
    const Array1DInfoImpl arrinfo( nrmarkers );
    const Array1DInfoImpl changedir( 1 );
    dsky.setDataSetName( sMDsDSName() );
    wrr.createDataSetIfMissing( dsky, OD::F64, arrinfo, changedir );
    uiRetVal uirv;
    ensureCorrectDSSize( dsky, nrmarkers, -1, uirv );
    uirv = wrr.put( dsky, mds );
    mErrRetIfUiRvNotOK( dsky );
    IOPar iop;
    putDepthUnit( iop );
    uirv = wrr.set( iop, &dsky );
    mErrRetIfUiRvNotOK( dsky );

    dsky.setDataSetName( sNamesDSName() );
    uirv = wrr.put( dsky, nms );
    mErrRetIfUiRvNotOK( dsky );

    dsky.setDataSetName( sColorsDSName() );
    uirv = wrr.put( dsky, colors );
    mErrRetIfUiRvNotOK( dsky );

    dsky.setDataSetName( sLvlIDsDSName() );
    wrr.createDataSetIfMissing( dsky, OD::SI32, arrinfo, changedir );
    ensureCorrectDSSize( dsky, nrmarkers, -1, uirv );
    uirv = wrr.put( dsky, lvlids );
    mErrRetIfUiRvNotOK( dsky );

    return true;
}


bool Well::HDF5Writer::putDispProps() const
{
    if ( !ensureFileOpen() )
	return false;

    IOPar iop;
    wd_.displayProperties(true).fillPar( iop );
    wd_.displayProperties(false).fillPar( iop );
    putDepthUnit( iop );

    auto& wrr = cCast(HDF5::Writer&,*wrr_);

    const char* usernm = GetInterpreterName();
    const HDF5::DataSetKey grpdsky( sDispParsGrpName(), usernm );
    wrr.createTextDataSet( grpdsky );
    uiRetVal uirv = wrr.set( iop, &grpdsky );
    mErrRetIfUiRvNotOK( grpdsky );

    return true;
}
