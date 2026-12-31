/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "segyscanner.h"

#include "dataclipper.h"
#include "datapointset.h"
#include "filepath.h"
#include "iopar.h"
#include "od_istream.h"
#include "oddirs.h"
#include "posinfodetector.h"
#include "segyfiledata.h"
#include "segyhdr.h"
#include "segytr.h"
#include "seistrc.h"
#include "survinfo.h"
#include "uistrings.h"
#include "zdomain.h"


SEGY::Scanner::Scanner( const FileSpec& fs, Seis::GeomType gt, const IOPar& i )
    : Executor("SEG-Y file scan")
    , geom_(gt)
    , pars_(*new IOPar(i))
    , fds_(*new FileDataSet(i))
    , clipsmplr_(*new DataClipSampler)
    , trc_(*new SeisTrc)
    , msg_(Openff())
    , dtctor_(*new PosInfo::Detector( PosInfo::Detector::Setup(Seis::is2D(gt))
			.isps(Seis::isPS(gt)).reqsorting(true) ) )
{
    init( fs );
}


namespace SEGY
{

static FileSpec getFileSpec( const IOPar& iop )
{
    FileSpec fs;
    fs.usePar( iop );
    return fs;
}

} // namespace SEGY


SEGY::Scanner::Scanner( const IOPar& iop, Seis::GeomType gt )
    : Scanner( getFileSpec(iop), gt, iop )
{}


void SEGY::Scanner::init( const FileSpec& fs )
{
    const int nrfiles = fs.nrFiles();
    for ( int idx=0; idx<nrfiles; idx++ )
	fnms_.add( fs.fileName(idx) );
    pars_.getYN( FilePars::sKeyForceRev0(), forcerev0_ );
}


SEGY::Scanner::~Scanner()
{
    closeTr();
    delete &fds_;
    delete &trc_;
    delete &clipsmplr_;
    delete const_cast<IOPar*>(&pars_);
    delete &dtctor_;
}


void SEGY::Scanner::closeTr()
{
    if ( !tr_ ) return;
    trwarns_.add( tr_->warnings(), true );
    deleteAndNullPtr( tr_ );
}


void SEGY::Scanner::getReport( StringPairSet& report,
			       const IOPar* inppars ) const
{
    const bool isrev0 = forcerev0_ || fds_.isEmpty() || fds_.isRev0();

    if ( !inppars )
	inppars = &pars_;
    report.add( StringPairSet::sKeyH1(), "Provided information" );

    FileSpec fs;
    fs.usePar( *inppars );
    fs.getReport( report );

    FilePars fp( true );
    fp.usePar( *inppars );
    fp.getReport( report, isrev0 );

    FileReadOpts fro( geom_ );
    fro.usePar( *inppars );
    const ZDomain::Info* zinfo = ZDomain::Info::getFrom( pars_ );
    if ( !zinfo )
	zinfo = ZDomain::Info::getFrom( *inppars );

    fro.getReport( report, isrev0, zinfo );

    if ( fds_.isEmpty() )
    {
	if ( failedfnms_.isEmpty() )
	    report.add( StringPairSet::sKeyH2(), "No matching files found" );
	else
	    addErrReport( report );
	return;
    }

    report.add( StringPairSet::sKeyH1(), "Position scanning results" );
    dtctor_.report( report );
    if ( richinfo_ )
    {
	report.add( StringPairSet::sKeyH1(), "Clipping data" );
	clipsmplr_.report( report );
    }

    addErrReport( report );

    fds_.getReport( report );
}


void SEGY::Scanner::addErrReport( StringPairSet& report ) const
{
    report.add( StringPairSet::sKeyH1(),  "Status" );
    for ( int idx=0; idx<fnms_.size(); idx++ )
    {
	const char* fnm = fnms_.get( idx );
	if ( !scanerrfnms_.isPresent(fnm) )
	{
	    if ( idx < fds_.nrFiles() )
		report.add( "Successfully scanned", fnm );
	    else
		report.add( "Not scanned", fnm );
	}
	else
	{
	    BufferString keyw( "Error during read of " );
	    keyw += fnm;
	    report.add( keyw, scanerrmsgs_[idx].getFullString() );
	}
    }

    for ( int idx=0; idx<failedfnms_.size(); idx++ )
    {
	BufferString keyw( "Failed to read " );
	keyw += failedfnms_.get( idx );
	report.add( keyw, failerrmsgs_[idx].getFullString() );
    }
}


mStartAllowDeprecatedSection

void SEGY::Scanner::getReport( IOPar& iop, const IOPar* inppars ) const
{
    const bool isrev0 = forcerev0_ || fds_.isEmpty() || fds_.isRev0();

    if ( !inppars )
	inppars = &pars_;

    iop.add( IOPar::sKeyHdr(), "Provided information" );
    FileSpec fs;
    fs.usePar( *inppars );
    fs.getReport( iop );
    FilePars fp(true);
    fp.usePar( *inppars );
    fp.getReport( iop, isrev0 );
    FileReadOpts fro(geom_);
    fro.usePar( *inppars );
    const ZDomain::Info* zinfo = ZDomain::Info::getFrom( pars_ );
    if ( !zinfo )
	zinfo = ZDomain::Info::getFrom( *inppars );

    fro.getReport( iop, isrev0, zinfo );

    if ( fds_.isEmpty() )
    {
	if ( failedfnms_.isEmpty() )
	    iop.add( IOPar::sKeySubHdr(), "No matching files found" );
	else
	    addErrReport( iop );
	return;
    }

    iop.add( IOPar::sKeyHdr(), "Position scanning results" );
    dtctor_.report( iop );
    if ( richinfo_ )
    {
	iop.add( IOPar::sKeyHdr(), "Clipping data" );
	clipsmplr_.report( iop );
    }

    addErrReport( iop );

    fds_.getReport( iop );
}


void SEGY::Scanner::addErrReport( IOPar& iop ) const
{
    iop.add( IOPar::sKeyHdr(),  "Status" );
    for ( int idx=0; idx<fnms_.size(); idx++ )
    {
	const char* fnm = fnms_.get( idx );
	if ( !scanerrfnms_.isPresent(fnm) )
	{
	    if ( idx < fds_.nrFiles() )
		iop.add( "Successfully scanned", fnm );
	    else
		iop.add( "Not scanned", fnm );
	}
	else
	{
	    BufferString keyw( "Error during read of " );
	    keyw += fnm;
	    iop.add( keyw, scanerrmsgs_[idx].getFullString() );
	}
    }

    for ( int idx=0; idx<failedfnms_.size(); idx++ )
    {
	BufferString keyw( "Failed to read " );
	keyw += failedfnms_.get( idx );
	iop.add( keyw, failerrmsgs_[idx].getFullString() );
    }
}

mStopAllowDeprecatedSection


bool SEGY::Scanner::doPrepare( od_ostream* )
{
    while ( !tr_ )
    {
	const int res = openNext();
	if ( res <= Finished() )
	    return false;
    }

    totnr_ = tr_->estimatedNrTraces();
    const int nrfiles = fnms_.size();
    if ( nrfiles > 1 )
	totnr_ *= nrfiles;

    return true;
}


int SEGY::Scanner::nextStep()
{
    static const int cBatchSize = 1000;
    int res = MoreToDo();
    for ( int idx=0; idx<cBatchSize && res==MoreToDo(); idx++ )
    {
	if ( nrtrcs_ > 0 && nrdone_ >= nrtrcs_ )
	    return Finished();

	res = tr_ ? readNext() : openNext();
    }

    return res;
}


int SEGY::Scanner::readNext()
{
    if ( curfidx_ < 0 || curfidx_ >= fds_.nrFiles() )
	return Finished();

    // Only the headers are needed unless clipping data is requested
    const bool ok = richinfo_ ? tr_->read( trc_ )
			      : tr_->readInfo( trc_.info() ) && tr_->skip( 1 );
    if ( !ok )
    {
	const uiString emsg = tr_->errMsg();
	if ( emsg.isSet() )
	{
	    scanerrfnms_.add( fnms_.get(curfidx_) );
	    scanerrmsgs_.add( emsg );
	}
	closeTr();
	return MoreToDo();
    }

    const SeisTrcInfo& ti = trc_.info();
    dtctor_.add( ti.coord_, ti.binID(), ti.trcNr(), ti.offset_ );
    if ( richinfo_ )
	clipsmplr_.add( (const float*)trc_.data().getComponent(0)->data(),
			trc_.size() );
    nrdone_++;

    if ( notrcinfo_ )
	return MoreToDo();

    fds_.addTrace( curfidx_, ti.posKey( geom_ ), ti.refnr_, ti.coord_,
		   tr_->trcHeader().isusable );

    return MoreToDo();
}


int SEGY::Scanner::openNext()
{
    msg_ = uiStrings::sScanning();
    curfidx_++;
    if ( curfidx_ >= fnms_.size() )
    {
	if ( fnms_.isEmpty() )
	{
	    msg_ = tr("No valid file found");
	    return ErrorOccurred();
	}

	return Finished();
    }

    BufferString path = fnms_.get(curfidx_);
#ifdef __win__
    path.replace( '/', '\\' );
#endif
    FilePath fp( path );
    if ( !fp.isAbsolute() )
	fp.insert( GetDataDir() );
    BufferString abspath = fp.fullPath();

    od_istream* strm = new od_istream( abspath );
    if ( !strm || !strm->isOK() )
	{ delete strm; addFailed( tr("Cannot open this file") );
		return MoreToDo(); }

    tr_ = new SEGYSeisTrcTranslator( "SEG-Y", "SEGY" );
    tr_->usePar( pars_ );
    tr_->setForceRev0( forcerev0_ );
    if ( !tr_->initRead(new StreamConn(strm),Seis::Scan) )
    {
	addFailed( tr_->errMsg() );
	return MoreToDo();
    }
    for ( int idx=0; idx<tr_->componentInfo().size(); idx++ )
	tr_->componentInfo()[idx]->datachar_
	    = DataCharacteristics( DataCharacteristics::F32 );

    initFileData();
    return MoreToDo();
}


bool SEGY::Scanner::doFinish( bool success, od_ostream* strm )
{
    dtctor_.finish();
    return SequentialTask::doFinish( success, strm );
}


void SEGY::Scanner::addFailed( const uiString& errmsg )
{
    failerrmsgs_.add( errmsg );
    failedfnms_.add( fnms_.get(curfidx_) );
    fnms_.removeSingle( curfidx_ );
    curfidx_--;
    closeTr();
}


StepInterval<float> SEGY::Scanner::zRange() const
{
    if ( fds_.isEmpty() )
	return SI().zRange( false );

    return StepInterval<float>( fds_.getSampling().interval(fds_.getTrcSz()) );
}


void SEGY::Scanner::initFileData()
{
    if ( curfidx_ == 0 )
	fds_.setAuxData( geom_, *tr_ );
    else if ( tr_->inpNrSamples() != fds_.getTrcSz() )
    {
	uiString emsg = tr("Wrong #samples: %1"
			   "(must be same as first file: %2)")
		      .arg(tr_->inpNrSamples())
		      .arg(fds_.getTrcSz());
	addFailed( tr_->errMsg() );
	return;
    }

    fds_.addFile( fnms_.get(curfidx_) );
}
