/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "segytr.h"

#include "bendpoints2coords.h"
#include "conn.h"
#include "datainterp.h"
#include "envvars.h"
#include "file.h"
#include "filepath.h"
#include "ioman.h"
#include "iopar.h"
#include "od_istream.h"
#include "od_ostream.h"
#include "scaler.h"
#include "segyfiledef.h"
#include "segyhdr.h"
#include "seistrc.h"
#include "seisioobjinfo.h"
#include "seispacketinfo.h"
#include "seisstor.h"
#include "settings.h"
#include "survinfo.h"
#include "unitofmeasure.h"
#include "zdomain.h"

#include <math.h>


#define mBPS(cd) (int)cd->datachar_.nrBytes()
#define mInDepth \
    (othdomain_ && SI().zIsTime()) || (!othdomain_ && !SI().zIsTime())
#define mZStepFac ( mInDepth ? 0.001 : 1.e-6 )

#define mIsCoordSysSame (*coordsys_ == *SI().getCoordSystem())

static const int cSEGYWarnBadFmt = 1;
static const int cSEGYWarnPos = 2;
static const int cSEGYWarnZeroSampIntv = 3;
static const int cSEGYWarnDataReadIncomplete = 4;
static const int cSEGYWarnNonrectCoord = 5;
static const int cSEGYWarnSuspiciousCoord = 6;
static const int cSEGYFoundStanzas = 7;
static const int cSEGYWarnNonFixedLength = 8;

static const int cMaxNrSamples = 1000000;
static int maxnrconsecutivebadtrcs = -1;
static const char* sKeyMaxConsBadTrcs = "SEGY.Max Bad Trace Block";
static const od_stream::Pos cEndTapeHeader = 3600;
static const od_int64 cTraceHeaderBytes = mSEGYTraceHeaderBytes;

SEGYSeisTrcTranslator::SEGYSeisTrcTranslator( const char* nm, const char* unm )
    : SeisTrcTranslator(nm,unm)
    , binhead_(*new SEGY::BinHeader)
    , trchead_(*new SEGY::TrcHeader(headerbuf_,fileopts_.thdef_,false))
    , curcoord_(mUdf(float),0)
{
    if ( maxnrconsecutivebadtrcs < 0 )
    {
	maxnrconsecutivebadtrcs = 50;
	Settings::common().get( sKeyMaxConsBadTrcs, maxnrconsecutivebadtrcs );
    }

    curtrcnr_ = prevtrcnr_ = -1;
    mSetUdf(curbid_.inl());
    mSetUdf(prevbid_.inl());

    maxnrtrcsinbuffer_ =
		GetEnvVarIVal( "OD_MAX_NR_TRACES_IN_WRITEBUFFER", 10000 );
}


SEGYSeisTrcTranslator::~SEGYSeisTrcTranslator()
{
    cleanUp();
    delete txthead_;
    delete &binhead_;
    delete &trchead_;
}


void SEGYSeisTrcTranslator::cleanUp()
{
    SeisTrcTranslator::cleanUp();

    deleteAndNullPtr( bp2c_ );

    mSetUdf(curbid_.inl());
    mSetUdf(prevbid_.inl());
    curtrcnr_ = prevtrcnr_ = -1;
    prevoffs_ = curoffs_ = -1.f;
    mSetUdf(curcoord_.x_);

    deleteAndNullArrPtr( writebuffer_ );
    writebuffersize_ = 0;
    nrtrcsinbuffer_ = 0;

    deleteAndNullArrPtr( readbuffer_ );
    readbuffersize_ = 0;
    readbufnrbytes_ = readbufpos_ = readbufstart_ = readchunk_ = 0;
    usereadbuf_ = false;
}


void SEGYSeisTrcTranslator::setIs2D( bool yn )
{
    SeisTrcTranslator::setIs2D( yn );
    fileopts_.setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );
    if ( txthead_ )
	txthead_->setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );
}


void SEGYSeisTrcTranslator::setIsPS( bool yn )
{
    SeisTrcTranslator::setIsPS( yn );
    fileopts_.setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );
    if ( txthead_ )
	txthead_->setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );
}


int SEGYSeisTrcTranslator::dataBytes() const
{
    return SEGY::BinHeader::formatBytes(
		filepars_.fmt_ > 0 ? filepars_.fmt_ : 1 );
}


int SEGYSeisTrcTranslator::traceSizeOnDisk() const
{
    return cTraceHeaderBytes + mBPS(inpcd_) * fileNrSamples();
}


bool SEGYSeisTrcTranslator::getFullTrcAsBuf( unsigned char* buf )
{
    return readBytes( buf, traceSizeOnDisk() );
}


od_int64 SEGYSeisTrcTranslator::maxReadBufBytes() const
{
    const od_int64 trcsz = cTraceHeaderBytes + dataBytes() * fileNrSamples();
    return mMAX( trcsz, maxnrtrcsinbuffer_ * trcsz );
}


void SEGYSeisTrcTranslator::resetReadChunk()
{
    const od_int64 trcsz = cTraceHeaderBytes + dataBytes() * fileNrSamples();
    readchunk_ = mMIN( maxReadBufBytes(), 32 * trcsz );
}


void SEGYSeisTrcTranslator::startReadBuffer( od_int64 filepos )
{
    readbufstart_ = filepos;
    readbufnrbytes_ = readbufpos_ = 0;
    resetReadChunk();
    usereadbuf_ = true;
}


bool SEGYSeisTrcTranslator::fillReadBuffer()
{
    // Only call when the buffer is fully consumed
    od_istream& strm = sConn().iStream();
    readbufstart_ += readbufnrbytes_;
    readbufnrbytes_ = readbufpos_ = 0;
    if ( readchunk_ <= 0 )
	resetReadChunk();

    if ( readbuffersize_ < readchunk_ )
    {
	deleteAndNullArrPtr( readbuffer_ );
	readbuffersize_ = 0;
	mTryAlloc( readbuffer_, unsigned char[readchunk_] );
	if ( !readbuffer_ )
	{
	    usereadbuf_ = false; // Out of memory: fall back to direct reading
	    return false;
	}

	readbuffersize_ = readchunk_;
    }

    const bool res = strm.getBin( readbuffer_, readchunk_ );
    readbufnrbytes_ = res ? readchunk_ : strm.lastNrBytesRead();
    readchunk_ = mMIN( readchunk_ * 2, maxReadBufBytes() );
    return readbufnrbytes_ > 0;
}


bool SEGYSeisTrcTranslator::readBytes( void* dest, od_int64 nrbytes )
{
    od_istream& strm = sConn().iStream();
    lastnrbytesread_ = 0;
    if ( nrbytes <= 0 )
	return true;

    unsigned char* ptr = sCast(unsigned char*,dest);
    od_int64 remaining = nrbytes;
    while ( remaining > 0 )
    {
	if ( !usereadbuf_ )
	{
	    const bool res = strm.getBin( ptr, remaining );
	    lastnrbytesread_ += res ? remaining : strm.lastNrBytesRead();
	    return res && lastnrbytesread_ == nrbytes;
	}

	const od_int64 avail = readbufnrbytes_ - readbufpos_;
	if ( avail > 0 )
	{
	    const od_int64 nr = mMIN( avail, remaining );
	    OD::memCopy( ptr, readbuffer_+readbufpos_, nr );
	    readbufpos_ += nr;
	    ptr += nr;
	    remaining -= nr;
	    lastnrbytesread_ += nr;
	    continue;
	}

	if ( remaining >= readchunk_ )
	{ // Large request: read directly, no need to go via the buffer
	    readbufstart_ += readbufnrbytes_;
	    readbufnrbytes_ = readbufpos_ = 0;
	    const bool res = strm.getBin( ptr, remaining );
	    const od_int64 got = res ? remaining : strm.lastNrBytesRead();
	    readbufstart_ += got;
	    lastnrbytesread_ += got;
	    return res && lastnrbytesread_ == nrbytes;
	}

	if ( !fillReadBuffer() && usereadbuf_ )
	    break;
    }

    return remaining == 0;
}


bool SEGYSeisTrcTranslator::ignoreBytes( od_int64 nrbytes )
{
    od_istream& strm = sConn().iStream();
    if ( nrbytes <= 0 )
	return true;

    if ( !usereadbuf_ )
    {
	strm.ignore( nrbytes );
	return !strm.isBad();
    }

    const od_int64 avail = readbufnrbytes_ - readbufpos_;
    if ( nrbytes <= avail )
    {
	readbufpos_ += nrbytes;
	return true;
    }

    nrbytes -= avail;
    readbufpos_ = readbufnrbytes_;
    if ( nrbytes > readchunk_ )
    { // Far away: reposition instead of reading through
	const od_int64 newpos = readbufstart_ + readbufnrbytes_ + nrbytes;
	strm.setReadPosition( newpos );
	startReadBuffer( newpos );
	return !strm.isBad();
    }

    while ( nrbytes > 0 && usereadbuf_ )
    {
	if ( !fillReadBuffer() )
	    break;

	const od_int64 nr = mMIN( readbufnrbytes_, nrbytes );
	readbufpos_ = nr;
	nrbytes -= nr;
    }

    if ( nrbytes > 0 && !usereadbuf_ )
	strm.ignore( nrbytes );

    return !strm.isBad();
}


bool SEGYSeisTrcTranslator::seekTo( od_int64 filepos )
{
    od_istream& strm = sConn().iStream();
    if ( !usereadbuf_ )
    {
	strm.setReadPosition( filepos );
	return strm.isOK();
    }

    const od_int64 curpos = readbufstart_ + readbufpos_;
    if ( filepos >= readbufstart_ && filepos <= readbufstart_+readbufnrbytes_ )
    {
	readbufpos_ = filepos - readbufstart_;
	return true;
    }

    if ( filepos > curpos )
	return ignoreBytes( filepos - curpos );

    strm.setReadPosition( filepos );
    startReadBuffer( filepos );
    return strm.isOK();
}


#define mErrRet(s) { fillErrMsg(s,false); return false; }
#define mPosErrRet(s) { fillErrMsg(s,true); return false; }


bool SEGYSeisTrcTranslator::readTapeHeader()
{
    if ( sConn().isBad() )
	mErrRet( tr("Cannot read SEG-Y file.") )

    od_istream& strm = sConn().iStream();

    if ( !txthead_ )
    {
	txthead_ = new SEGY::TxtHeader;
	txthead_->setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );
    }

    unsigned char txthdrbuf[SegyTxtHeaderLength];
    if ( !strm.getBin(txthdrbuf,SegyTxtHeaderLength) )
	mErrRet( tr("Cannot read SEG-Y Textual header (aka 'EBCDIC header')") )

    txthead_->setText( txthdrbuf );

    const int revcodeentry = SEGY::BinHeader::EntryRevCode();
    unsigned char binheaderbuf[400];
    if ( !strm.getBin( binheaderbuf, SegyBinHeaderLength ) )
	mErrRet( tr("Cannot read SEG-Y Binary header") )

    binhead_.setInput( binheaderbuf, filepars_.swapHdrs() );
    if ( binhead_.isSwapped() )
	binhead_.unSwap();

    trchead_.setNeedSwap( filepars_.swapHdrs() );
    trchead_.isrev0_ = binhead_.revision() < 1;
    if ( forcedrev_ >= 0 )
	trchead_.isrev0_ = forcedrev_ == 0;

    if ( !trchead_.isrev0_ )
    {
	const int nrstzs = binhead_.skipRev1Stanzas( strm );
	if ( nrstzs > 0 )
	    addWarn( cSEGYFoundStanzas, toString(nrstzs) );

	const int fixedtrcflag = binhead_.entryVal( revcodeentry + 1 );
	if ( fixedtrcflag == 0 )
	    addWarn( cSEGYWarnNonFixedLength, "" );
    }

    if ( filepars_.fmt_ == 0 )
    {
	filepars_.fmt_ = binhead_.format();
	if ( filepars_.fmt_ == 4 && read_mode != Seis::PreScan )
	    mErrRet( tr("SEG-Y format '4' (fixed point/gain code) "
			"not supported") )
	else if ( filepars_.fmt_<1 || filepars_.fmt_>8
		|| filepars_.fmt_==6 || filepars_.fmt_==7 )
	{
	    addWarn( cSEGYWarnBadFmt, toString(filepars_.fmt_) );
	    filepars_.fmt_ = 1;
	}
    }

    txthead_->getFormattedText( pinfo_.usrinfo_ );
    pinfo_.nr_ = binhead_.entryVal( SEGY::BinHeader::EntryLino() );
    pinfo_.zrg_.step_ = binhead_.sampleRate( mInDepth );
    insd_.step_ = pinfo_.zrg_.step_;
    innrsamples_ = binhead_.nrSamples();

    od_stream::Pos endpos = strm.endPosition();
    if ( endpos < 0 )
	estnrtrcs_ = -1;
    else
	estnrtrcs_ = sCast( int, (endpos - cEndTapeHeader)
			    / (cTraceHeaderBytes + dataBytes()*innrsamples_) );

    if ( estnrtrcs_ < -1 )
	estnrtrcs_ = -1;

    return true;
}


void SEGYSeisTrcTranslator::addWarn( int nr, const char* detail )
{
    mDefineStaticLocalObject( const bool, nowarn,
			= Settings::common().isTrue("SEG-Y.No warnings") );
    if ( nowarn || warnnrs_.isPresent(nr) )
	return;

    uiString msg = toUiString( "[%1] " ).arg( nr );
    if ( nr == cSEGYWarnBadFmt )
    {
	msg.append( tr("SEG-Y format '%1' found.\n\t"
			"Replaced with '1' (4-byte floating point)")
		.arg(detail) );
	if ( toInt(detail) > 254 )
	    msg.append("\n-> The file may not be SEG-Y, or byte-swapped");
    }
    else if ( nr == cSEGYWarnPos )
    {
	if (nr<=1)
	    msg.append( tr("Bad position found. Such traces are ignored.\n"
			   "First occurrence %1").arg(detail) );
	else
	    msg.append( tr("Bad positions found. Such traces are ignored.\n"
			   "First occurrence %1").arg(detail) );
    }
    else if ( nr == cSEGYWarnZeroSampIntv )
    {
	msg.append( tr("Zero sample interval found in trace header.\n"
		       "First occurrence %1").arg(detail) );
    }
    else if ( nr == cSEGYWarnDataReadIncomplete )
    {
	msg.append( mToUiStringTodo( detail ) );
    }
    else if ( nr == cSEGYWarnNonrectCoord )
    {
	msg.append( tr("Trace header indicates geographic coords (byte 89).\n\n"
		"These are not supported as such.\n\n"
		"Will bluntly load them as rectangular coordinates "
		"(which they are most often)."
		"\nBeware that the positions may therefore not be correct.\n"
		"\nFirst occurrence %1").arg(detail) );
    }
    else if ( nr == cSEGYWarnSuspiciousCoord )
    {
	msg.append( tr("Suspiciously large coordinate found."
		"\nThis may be incorrect - please check the coordinate scaling."
		"\nOverrule if necessary.\nCoordinate found: %1 at %2")
	    .arg( detail ).arg( getTrcPosStr() ) );
    }
    else if ( nr == cSEGYFoundStanzas )
    {
	msg.append( tr("SEG-Y REV.1 header indicates the presence of "
		"%1 Extended Textual File Header(s)."
		"\nThis is rarely correct. Please set the variable:"
		"\nOD_SEIS_SEGY_REV1_STANZAS"
		"\nif the file indeed contains these.")
		.arg( detail ) );
    }
    else if ( nr == cSEGYWarnNonFixedLength )
    {
	msg.append( tr("SEG-Y REV.1 header indicates variable length traces."
		"\nOpendTect will assume fixed trace length anyway.") );
    }

    SeisTrcTranslator::addWarn( nr, msg.getFullString().buf() );
}


void SEGYSeisTrcTranslator::updateCDFromBuf()
{
    SeisTrcInfo info;
    trchead_.geomtype_ = Seis::geomTypeOf( is_2d, is_prestack );
    trchead_.fill( info, fileopts_.coordscale_ );
    if ( othdomain_ )
    {
	info.sampling_.start_ *= SI().zIsTime() ? 1000 : 0.001f;
	info.sampling_.step_ *= SI().zIsTime() ? 1000 : 0.001f;
    }

    insd_.start_ = info.sampling_.start_;
    insd_.step_ = pinfo_.zrg_.step_;
    if ( mIsZero(insd_.step_,1e-8) )
    {
	insd_.step_ = info.sampling_.step_;
	if ( mIsZero(insd_.step_,1e-8) )
	    insd_.step_ = SI().zRange(false).step_;
    }

    if ( !mIsUdf(fileopts_.timeshift_) && !fileopts_.varstart_ )
	insd_.start_ = fileopts_.timeshift_;

    if ( !mIsUdf(fileopts_.sampleintv_) )
	insd_.step_ = fileopts_.sampleintv_;

    innrsamples_ = filepars_.ns_;
    if ( innrsamples_ <= 0 || innrsamples_ > cMaxNrSamples )
    {
	innrsamples_ = binhead_.nrSamples();
	if ( innrsamples_ <= 0 || innrsamples_ > cMaxNrSamples )
	{
	    innrsamples_ = trchead_.nrSamples();
	    if ( innrsamples_ <= 0 || innrsamples_ > cMaxNrSamples )
		innrsamples_ = SI().zRange(false).nrSteps() + 1;
	}
    }

    filens_ = innrsamples_;
    usevarstart_ = false;
    if ( fileopts_.varstart_ && !mIsUdf(fileopts_.varstartrg_.start_) &&
	 !mIsUdf(fileopts_.varstartrg_.stop_) && insd_.step_ > 0.f )
    {
	// Align all traces on one grid spanning all possible start times
	const float zfac = othdomain_ ? (SI().zIsTime() ? 1000.f : 0.001f)
				      : 1.f;
	float minstart = fileopts_.varstartrg_.start_ * zfac;
	float maxstart = fileopts_.varstartrg_.stop_ * zfac;
	if ( minstart > maxstart )
	    std::swap( minstart, maxstart );

	const float firststart = info.sampling_.start_;
	if ( firststart < minstart )
	    minstart = firststart;
	if ( firststart > maxstart )
	    maxstart = firststart;

	insd_.start_ = minstart;
	innrsamples_ = filens_ + mNINT32( (maxstart-minstart) / insd_.step_ );
	curtrcstart_ = firststart;
	usevarstart_ = true;
    }

    addComp( getDataChar(filepars_.fmt_)  );
    DataCharacteristics& dc = tarcds_[0]->datachar_;
    dc.fmt_ = DataCharacteristics::Ieee;
    const float scfac = trchead_.postScale(filepars_.fmt_ ? filepars_.fmt_ : 1);
    if ( !mIsEqual(scfac,1,mDefEps)
      || (dc.isInteger() && dc.nrBytes() == BinDataDesc::N4) )
	dc = DataCharacteristics();
}


void SEGYSeisTrcTranslator::interpretBuf( SeisTrcInfo& ti )
{
    trchead_.geomtype_ = Seis::geomTypeOf( is_2d, is_prestack );
    trchead_.fill( ti, fileopts_.coordscale_ );
    if ( othdomain_ )
    {
	ti.sampling_.start_ *= SI().zIsTime() ? 1000 : 0.001f;
	ti.sampling_.step_ *= SI().zIsTime() ? 1000 : 0.001f;
    }

    const int unitflag = binhead_.entryVal( SEGY::BinHeader::EntryMFeet() );
    if ( unitflag == 1 || unitflag == 2 )
    {
	const UnitOfMeasure* dispunit = SI().xyInFeet() ?
			UnitOfMeasure::feetUnit() : UnitOfMeasure::meterUnit();
	const UnitOfMeasure* fileunit = unitflag == 2 ?
			UnitOfMeasure::feetUnit() : UnitOfMeasure::meterUnit();
	convValue( ti.offset_, fileunit, dispunit );
    }

    float scfac = trchead_.postScale( filepars_.fmt_ ? filepars_.fmt_ : 1 );
    if ( mIsEqual(scfac,1,mDefEps) )
	curtrcscalebase_ = 0;
    else
    {
	if ( !trcscalebase_ )
	    trcscalebase_ = new LinScaler( 0, scfac );
	else
	    trcscalebase_->factor = scfac;

	curtrcscalebase_ = trcscalebase_;
    }

    if ( !mIsUdf(fileopts_.timeshift_) && !fileopts_.varstart_ )
	ti.sampling_.start_ = fileopts_.timeshift_;
    if ( !mIsUdf(fileopts_.sampleintv_) )
	ti.sampling_.step_ = fileopts_.sampleintv_;

    if ( fileopts_.coorddef_ == SEGY::FileReadOpts::Generate )
    {
	if ( mIsUdf(curcoord_.x_) )
	    curcoord_ = fileopts_.startcoord_;
	else
	    curcoord_ += fileopts_.stepcoord_;

	ti.coord_ = curcoord_;
    }
    else if ( fileopts_.coorddef_ == SEGY::FileReadOpts::ReadFile )
    {
	if ( !bp2c_ )
	{
	    BufferString coordfnm( fileopts_.coordfnm_ );
	    if ( coordfnm.startsWith("ext=") )
	    {
		FilePath fp( ((StreamConn*)conn_)->fileName() );
		fp.setExtension( coordfnm.buf()+4 );
		coordfnm = fp.fullPath();
	    }

	    od_istream stream( coordfnm );
	    if ( !stream.isOK() )
	    {
		errmsg_ = tr( "Cannot open coordinate file:\n%1" )
				.arg( coordfnm );
		return;
	    }

	    bp2c_ = new BendPoints2Coords( stream );
	    stream.close();
	    if ( bp2c_->getIDs().size() < 2 )
	    {
		errmsg_ =
		    tr( "Coordinate file bad (need at least 2 points):\n%1" )
			.arg( coordfnm );
		return;
	    }
	}

	ti.coord_ = bp2c_->coordAt( sCast(float,ti.trcNr()) );
    }

    if ( ti.coord_.x_ > 1e9 || ti.coord_.y_ > 1e9 )
	addWarn( cSEGYWarnSuspiciousCoord, ti.coord_.toPrettyString() );
}


void SEGYSeisTrcTranslator::setTxtHeader( SEGY::TxtHeader* th )
{
    delete txthead_; txthead_ = th;
}


bool SEGYSeisTrcTranslator::writeTapeHeader()
{
    if ( filepars_.fmt_ == 0 ) // Auto-detect
	filepars_.fmt_ = nrFormatFor( storbuf_->getInterpreter()->dataChar() );

    trchead_.isrev0_ = false;
    trchead_.geomtype_ = Seis::geomTypeOf( is_2d, is_prestack );
    if ( !trchead_.isrev0_ )
	SEGY::TrcHeader::fillRev1Def( fileopts_.thdef_ );

    if ( !txthead_ )
    {
	fileopts_.thdef_.pinfo = &pinfo_;
	txthead_ = new SEGY::TxtHeader( trchead_.isrev0_ ? 0 : 1 );
	txthead_->setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );
	int lastlnr = txthead_->setInfo( dataname_, coordsys_.ptr(),
					 fileopts_.thdef_ );
	txthead_->setGeomID( curGeomID() );

	txthead_->setUserInfo( ++lastlnr, pinfo_.usrinfo_ );
    }

    unsigned char txthdrbuf[SegyTxtHeaderLength];
    const SEGY::TxtHeader::EncodingType outtyp =
	Settings::common().isTrue( SEGY::TxtHeader::sKeySettingEBCDIC() )
	    ? SEGY::TxtHeader::EBCDIC : SEGY::TxtHeader::ASCII;
    txthead_->getText( txthdrbuf, outtyp );
    if ( !sConn().oStream().addBin(txthdrbuf,SegyTxtHeaderLength) )
	mErrRet(tr("Cannot write SEG-Y Textual header"))

    binhead_.setForWrite();
    binhead_.setFormat( sCast(short,filepars_.fmt_ < 2 ? 1 : filepars_.fmt_) );
    filepars_.fmt_ = binhead_.format();
    binhead_.setEntryVal( SEGY::BinHeader::EntryLino(), pinfo_.nr_ );
    mDefineStaticLocalObject( int, jobid, = 0 );
    binhead_.setEntryVal( SEGY::BinHeader::EntryJobID(), ++jobid );
    binhead_.setNrSamples( outnrsamples_ );
    binhead_.setSampleRate( outsd_.step_, mInDepth );
    binhead_.setEntryVal( SEGY::BinHeader::EntryTsort(), is_prestack ? 0 : 4 );
					// To make Strata users happy
    binhead_.setInFeet( SI().xyInFeet() );
    if ( !sConn().oStream().addBin( binhead_.buf(), SegyBinHeaderLength ) )
	mErrRet(tr("Cannot write SEG-Y Binary header"))

    return true;
}


void SEGYSeisTrcTranslator::fillHeaderBuf( const SeisTrc& trc )
{
    SeisTrcInfo infotouse = trc.info();

    if ( coordsys_ && !mIsCoordSysSame )
	infotouse.coord_ = coordsys_->convertFrom(
			       infotouse.coord_, *SI().getCoordSystem() );

    trchead_.use( infotouse );

    SamplingData<float> sdtoput( useinpsd_ ? infotouse.sampling_ : outsd_ );
    const int nstoput = useinpsd_ ? trc.size() : outnrsamples_;
    if ( othdomain_ )
    {
	const float zfac = SI().zIsTime() ? 0.001f : 1000.f;
	sdtoput.start_ *= zfac;
	sdtoput.step_ *= zfac;
    }

    trchead_.putSampling( sdtoput, sCast(unsigned short,nstoput) );
}


void SEGYSeisTrcTranslator::usePar( const IOPar& iopar )
{
    SeisTrcTranslator::usePar( iopar );

    filepars_.usePar( iopar );
    fileopts_.usePar( iopar );
    fileopts_.setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );

    iopar.get( SEGY::FilePars::sKeyRevision(), forcedrev_ );
    if ( iopar.isTrue(SEGY::FilePars::sKeyForceRev0()) )
	forcedrev_ = 0;

    BufferString hdrtxt;
    PtrMan<IOPar> seistrpars =
	iopar.subselect( SeisTrcTranslator::sKeySeisTrPars() );
    if ( seistrpars && seistrpars->get(SeisStoreAccess::sKeyHeader(),hdrtxt) &&
	 !hdrtxt.isEmpty() )
    {
	auto* txthdr = new SEGY::TxtHeader( rev0Forced() ? 0 : 1 );
	txthdr->setFormattedText( hdrtxt );
	setTxtHeader( txthdr );
    }

    othdomain_ = !ZDomain::isSI( iopar );
}


bool SEGYSeisTrcTranslator::isRev0() const
{
    return trchead_.isrev0_;
}


int SEGYSeisTrcTranslator::estimatedNrTraces() const
{
    if ( estnrtrcs_ < 0 )
	const_cast<SEGYSeisTrcTranslator*>(this)->readTapeHeader();

    return estnrtrcs_;
}


od_int64 SEGYSeisTrcTranslator::getFileSize( const IOObj* ) const
{
    mDynamicCastGet(StreamConn*,sconn,conn_)
    const BufferString filenm = sconn->odStream().fileName();
    if ( filenm.isEmpty() || !File::exists(filenm) )
	return -1;

    return File::getFileSize( filenm );
}


void SEGYSeisTrcTranslator::toSupported( DataCharacteristics& dc ) const
{
    if ( dc.isInteger() || !dc.isIeee() )
	dc = getDataChar( nrFormatFor(dc) );
}


void SEGYSeisTrcTranslator::selectWriteDataChar( DataCharacteristics& dc ) const
{
    if ( filepars_.fmt_ == 0 )
	const_cast<int&>(filepars_.fmt_) = 1;

    dc = getDataChar( filepars_.fmt_ );
}


int SEGYSeisTrcTranslator::nrFormatFor( const DataCharacteristics& dc ) const
{
    int nrbytes = dc.nrBytes();
    if ( nrbytes > 4 )
	nrbytes = 4;
    else if ( !dc.isSigned() && nrbytes < 4 )
	nrbytes *= 2;

    int nf = 1;
    if ( nrbytes == 1 )
	nf = 8;
    else if ( nrbytes == 2 )
	nf = 3;
    else
	nf = dc.isInteger() ? 2 : 1;

    return nf;
}


DataCharacteristics SEGYSeisTrcTranslator::getDataChar( int nf ) const
{
    return SEGY::BinHeader::getDataChar( nf, filepars_.swapData() );
}


bool SEGYSeisTrcTranslator::commitSelections_()
{
    const bool forread = forRead();
    fileopts_.forread_ = forread;
    fileopts_.setGeomType( Seis::geomTypeOf(is_2d,is_prestack) );

    inpcd_ = inpcds_[0];
    outcd_ = outcds_[0];
    if ( !usevarstart_ && mIsEqual(outsd_.start_,insd_.start_,mDefEps) &&
	 mIsEqual(outsd_.step_,insd_.step_,mDefEps) )
	useinpsd_ = true;

    return forread || writeTapeHeader();
}


bool SEGYSeisTrcTranslator::initRead_()
{
    if ( !readTapeHeader() )
    {
	objstatus_ = IOObj::Status::FileDataCorrupt;
	return false;
    }

    if ( !readTraceHeadBuffer() )
    {
	objstatus_ = IOObj::Status::FileDataCorrupt;
	mErrRet(tr("Cannot find one full trace in the file."))
    }

    if ( forcedrev_ == 0 )
	trchead_.isrev0_ = true;

    trchead_.initRead();
    if ( tarcds_.isEmpty() )
	updateCDFromBuf();

    if ( innrsamples_ <= 0 || innrsamples_ > cMaxNrSamples )
    {
	objstatus_ = IOObj::Status::FileDataCorrupt;
	mErrRet(tr("Cannot find a reasonable number of samples."
		"\nFound: %1.\nPlease 'Overrule' to set something usable")
		.arg(innrsamples_))
    }

    offsetcalc_.set( fileopts_ );
    sConn().iStream().setReadPosition( cEndTapeHeader );
    startReadBuffer( cEndTapeHeader ); // From here on, read via the buffer
    return true;
}


bool SEGYSeisTrcTranslator::initWrite_( const SeisTrc& trc )
{
    filepars_.setForRead( false );

    for ( int idx=0; idx<trc.data().nrComponents(); idx++ )
    {
	DataCharacteristics dc( trc.data().getInterpreter(idx)->dataChar() );
	addComp( dc );
	toSupported( dc );
	selectWriteDataChar( dc );
	tarcds_[idx]->datachar_ = dc;
	if ( idx )
	    tarcds_[idx]->destidx = -1;
    }

    return true;
}


bool SEGYSeisTrcTranslator::goToTrace( int nr )
{
    od_stream::Pos so = nr;
    so *= (cTraceHeaderBytes + dataBytes() * fileNrSamples());
    so += cEndTapeHeader;
    const bool res = seekTo( so );
    headerdonenew_ = false;
    if ( !res )
	objstatus_ = IOObj::Status::FileDataCorrupt;

    return res;
}



const char* SEGYSeisTrcTranslator::getTrcPosStr() const
{
    mDeclStaticString( ret );
    int usecur = 1;
    const bool is2d = Seis::is2D( fileopts_.geomType() );
    if ( is2d )
    {
	if ( mIsUdf(curtrcnr_) || curtrcnr_ < 0 )
	    usecur = prevtrcnr_ < 0 ? -1 : 0;
    }
    else
    {
	if ( mIsUdf(curbid_.inl()) )
	    usecur = mIsUdf(prevbid_.inl()) ? -1 : 0;
    }

    ret = usecur ? "at " : "after ";
    if ( usecur < 0 )
    {
	ret += "start of data";
	return ret.buf();
    }

    if ( is2d )
    {
	ret += "trace number ";
	ret += usecur ? curtrcnr_ : prevtrcnr_;
    }
    else
    {
	const BinID bid( usecur ? curbid_ : prevbid_ );
	ret.add( "position " ).add( bid.toString() );
    }

    if ( Seis::isPS(fileopts_.geomType()) )
    {
	ret += " (offset ";
	ret += usecur ? curoffs_ : prevoffs_;
	ret += ")";
    }

    return ret.buf();
}


bool SEGYSeisTrcTranslator::tryInterpretBuf( SeisTrcInfo& ti )
{
    errmsg_.setEmpty();
    interpretBuf( ti );
    if ( usevarstart_ )
	curtrcstart_ = ti.sampling_.start_;

    return errmsg_.isEmpty();
}


bool SEGYSeisTrcTranslator::skipThisTrace( SeisTrcInfo& ti, int& nrbadtrcs )
{
    addWarn( cSEGYWarnPos, getTrcPosStr() );
    nrbadtrcs++;
    if ( nrbadtrcs >= maxnrconsecutivebadtrcs )
    {
	const uiString str =
		tr( "More than %1 traces with invalid position found." )
		  .arg( maxnrconsecutivebadtrcs );
	mPosErrRet(str);
    }

    if ( !inpcd_ )
	return false;

    ignoreBytes( fileNrSamples()*mBPS(inpcd_) );
    if ( !readTraceHeadBuffer() )
	return false;
    if ( !tryInterpretBuf(ti) )
	return false;
    return (headerdonenew_ = true);
}


#define mBadCoord(ti) \
	(ti.coord_.x_ < 0.01 && ti.coord_.y_ < 0.01)
#define mBadBid(ti) \
	(ti.inl() <= 0 && ti.crl() <= 0)


bool SEGYSeisTrcTranslator::readInfo( SeisTrcInfo& ti )
{
    if ( !outcds_ )
	commitSelections();

    if ( headerdonenew_ )
	return true;

    const int oldcurinl = curbid_.inl();
    const int oldcurtrcnr = curtrcnr_;
    if ( read_mode != Seis::Scan )
    {
	mSetUdf(curbid_.inl());
	mSetUdf(curtrcnr_);
    }

    if ( !readTraceHeadBuffer() )
	return false;

    if ( !tryInterpretBuf(ti) )
	return false;

    if ( !fileopts_.havetrcnrs_ )
    {
	int defnr = 0;
	if ( oldcurtrcnr < 0 )
	    defnr = fileopts_.trcnrdef_.start_;
	else
	    defnr = oldcurtrcnr + fileopts_.trcnrdef_.step_;

	ti.setGeomID( curGeomID() ).setTrcNr( defnr );
    }

    bool goodpos = true;
    int nrbadtrcs = 0;
    if ( !is_2d && fileopts_.icdef_ == SEGY::FileReadOpts::XYOnly )
    {
	if ( coordsys_ && !mIsCoordSysSame )
	    ti.coord_ = SI().getCoordSystem()->convertFrom( ti.coord_,
								*coordsys_ );
	if ( read_mode == Seis::Scan )
	    goodpos = !mBadCoord(ti);
	else if ( read_mode == Seis::Prod )
	{
	    while ( mBadCoord(ti) )
	    {
		if ( !skipThisTrace(ti,nrbadtrcs) )
		    return false;
	    }
	}

	ti.setPos( SI().transform( ti.coord_ ) );
    }
    else if ( fileopts_.icdef_ == SEGY::FileReadOpts::ICOnly )
    {
	if ( read_mode == Seis::Scan )
	    goodpos = !mBadBid(ti);
	else if ( read_mode == Seis::Prod )
	{
	    while ( mBadBid(ti) )
	    {
		if ( !skipThisTrace(ti,nrbadtrcs) )
		    return false;
	    }
	}
	ti.calcCoord();
    }
    else
    {
	if ( read_mode == Seis::Scan )
	    goodpos = !mBadBid(ti) || !mBadCoord(ti);

	if ( read_mode == Seis::Prod )
	{
	    if ( !ti.coord_.isUdf() && coordsys_ && !mIsCoordSysSame )
		ti.coord_ = SI().getCoordSystem()->convertFrom( ti.coord_,
								*coordsys_ );

	    while ( mBadBid(ti) && mBadCoord(ti) )
	    {
		if ( !skipThisTrace(ti,nrbadtrcs) )
		    return false;
	    }

	    if ( !is_2d )
	    {
		if ( mBadBid(ti) )
		    ti.setPos( SI().transform( ti.coord_ ) );
		else if ( mBadCoord(ti) )
		    ti.calcCoord();
	    }
	}
    }

    trchead_.initRead();
    if ( trchead_.isusable )
	trchead_.isusable = goodpos;

    if ( is_2d )
	ti.setGeomID( curGeomID() );

    if ( !useinpsd_ )
	ti.sampling_ = outsd_;

    offsetcalc_.setOffset( ti, trchead_ );

    curbid_.inl() = oldcurinl;
    curtrcnr_ = oldcurtrcnr;

    if ( goodpos )
    {
	prevtrcnr_ = curtrcnr_;
	curtrcnr_ = ti.trcNr();
	prevbid_ = curbid_;
	curbid_ = ti.binID();
	prevoffs_ = curoffs_;
	curoffs_ = ti.offset_;
    }

    if ( mIsZero(ti.sampling_.step_,mDefEps) )
    {
	addWarn(cSEGYWarnZeroSampIntv,getTrcPosStr());
	ti.sampling_.step_ = insd_.step_;
    }

    if ( trchead_.nonrectcoords )
	addWarn(cSEGYWarnNonrectCoord,getTrcPosStr());

    return (headerdonenew_ = true);
}


bool SEGYSeisTrcTranslator::skip( int ntrcs )
{
    if ( ntrcs < 1 )
	return true;

    if ( !storbuf_ )
	commitSelections();

    od_istream& strm = sConn().iStream();
    bool res = true;
    if ( !headerdonenew_ )
	res = ignoreBytes( mSEGYTraceHeaderBytes );

    res = ignoreBytes( fileNrSamples() * mBPS(inpcd_) ) && res;
    if ( ntrcs > 1 )
	res = ignoreBytes( sCast(od_int64,ntrcs-1)
		* (mSEGYTraceHeaderBytes + fileNrSamples() * mBPS(inpcd_)) )
	      && res;

    headerdonenew_ = false;

    if ( !res || strm.isBad() )
	mPosErrRet(tr("Read error during trace skipping"))

    return true;
}


bool SEGYSeisTrcTranslator::writeTrc_( const SeisTrc& trc )
{
    if ( !writebuffer_ )
    {
	tracedatabytes_ = outnrsamples_ * outcd_->datachar_.nrBytes();
	writebuffersize_ =
		maxnrtrcsinbuffer_ * (cTraceHeaderBytes+tracedatabytes_);
	writebuffer_ = new unsigned char[writebuffersize_];
	nrtrcsinbuffer_ = 0;
    }

    OD::memZero( headerbuf_, mSEGYTraceHeaderBytes );
    fillHeaderBuf( trc );

    bool res = true;
    if ( writebuffer_ )
    {
	if ( nrtrcsinbuffer_ == maxnrtrcsinbuffer_ )
	{
	    res = sConn().oStream().addBin( writebuffer_, writebuffersize_ );
	    nrtrcsinbuffer_ = 0;
	}

	const int offset =
	    nrtrcsinbuffer_ * (tracedatabytes_+cTraceHeaderBytes);
	OD::memCopy( writebuffer_+offset, headerbuf_, mSEGYTraceHeaderBytes );
    }
    else
	res = sConn().oStream().addBin( headerbuf_, mSEGYTraceHeaderBytes );

    if ( !res )
	mErrRet(tr("Cannot write trace header"))

    res = writeData( trc );
    nrtrcsinbuffer_++;
    return res;
}


bool SEGYSeisTrcTranslator::readTraceHeadBuffer()
{
    if ( !conn_ || conn_->isBad() || !conn_->isStream() )
	return noErrMsg();

    if ( !readBytes(headerbuf_,mSEGYTraceHeaderBytes) )
	return noErrMsg();

    return true;
}


bool SEGYSeisTrcTranslator::readDataToBuf() //Will be removed
{ return false; }


bool SEGYSeisTrcTranslator::readData( SeisTrc& trc )
{ return false; }


bool SEGYSeisTrcTranslator::readData( TraceData* extbuf )
{
    if ( !storbuf_ && !commitSelections() )
	return false;

    TraceData& tdata = extbuf ? *extbuf : *storbuf_;
    if ( usevarstart_ )
	return readVarStartData( tdata );

    od_istream& strm = sConn().iStream();
    if ( samprg_.start_ > 0 )
	ignoreBytes( samprg_.start_ * mBPS(inpcd_) );

    int rdsz = (samprg_.width()+1) * mBPS(inpcd_);
    if ( !readBytes(tdata.getComponent()->data(),rdsz) )
    {
	if ( lastnrbytesread_ != rdsz )
	    addWarn( cSEGYWarnDataReadIncomplete, lastnrbytesread_
		    ? "Last trace is incomplete" : "No data in last trace" );

	return noErrMsg();
    }

    if ( samprg_.stop_ < innrsamples_-1 )
	ignoreBytes( (innrsamples_-samprg_.stop_-1) * mBPS(inpcd_) );

    if ( !strm.isBad() )
	datareaddone_ = true;

    headerdonenew_ = false;

    return datareaddone_;
}


bool SEGYSeisTrcTranslator::readVarStartData( TraceData& tdata )
{
    // The samples in the file start at curtrcstart_, which differs per trace.
    // Place them at the right position in the common grid, pad with zeros.
    od_istream& strm = sConn().iStream();
    const int bps = mBPS(inpcd_);
    const int filens = fileNrSamples();
    bool res = true;
    const float step = insd_.step_;
    const int shift = mIsUdf(curtrcstart_) || step <= 0.f ? 0
		    : mNINT32( (curtrcstart_ - insd_.start_) / step );
    const int winstart = samprg_.start_;
    const int winstop = samprg_.stop_;
    const int lo = mMAX( winstart, shift );
    const int hi = mMIN( winstop, shift + filens - 1 );

    if ( shift < 0 || shift + filens > innrsamples_ )
	addWarn( cSEGYWarnDataReadIncomplete,
		 "Trace start time outside the scanned range of start times.\n"
		 "Such traces are clipped.\nPlease do a full scan first." );

    unsigned char* dest = tdata.getComponent()->data();
    OD::memZero( dest, sCast(od_int64,winstop-winstart+1) * bps );
    // Use the (buffered) read functions: never read from the stream directly
    if ( lo > hi )
	res = ignoreBytes( sCast(od_int64,filens) * bps );
    else
    {
	if ( lo > shift )
	    res = ignoreBytes( sCast(od_int64,lo-shift) * bps );

	const od_int64 rdsz = sCast(od_int64,hi-lo+1) * bps;
	if ( !readBytes(dest + sCast(od_int64,lo-winstart)*bps,rdsz) )
	{
	    if ( lastnrbytesread_ != rdsz )
		addWarn( cSEGYWarnDataReadIncomplete, lastnrbytesread_
			? "Last trace is incomplete" : "No data in last trace" );

	    return noErrMsg();
	}

	const int nrend = shift + filens - 1 - hi;
	if ( nrend > 0 )
	    res = ignoreBytes( sCast(od_int64,nrend) * bps ) && res;
    }

    if ( res && !strm.isBad() )
	datareaddone_ = true;

    headerdonenew_ = false;
    return datareaddone_;
}


bool SEGYSeisTrcTranslator::writeData( const SeisTrc& trc )
{
    const int curcomp = selComp();

    mDefineStaticLocalObject( bool, allowudfs,
			      = GetEnvVarYN("OD_SEIS_SEGY_ALLOW_UDF") );
    mDefineStaticLocalObject( float, udfreplaceval,
		= (float) GetEnvVarDVal( "OD_SEIS_SEGY_UDF_REPLACE", 0 ) );

    for ( int idx=0; idx<outnrsamples_; idx++ )
    {
	float val = trc.getValue( outsd_.atIndex(idx), curcomp );
	if ( !allowudfs && mIsUdf(val) )
	    val = udfreplaceval;
	storbuf_->setValue( idx, val );
    }

    if ( writebuffer_ )
    {
	int offset = nrtrcsinbuffer_ * (tracedatabytes_+cTraceHeaderBytes);
	offset += cTraceHeaderBytes;
	OD::memCopy( writebuffer_+offset, storbuf_->getComponent()->data(),
		     tracedatabytes_ );
    }
    else
    {
	if ( !sConn().oStream().addBin( storbuf_->getComponent()->data(),
			     outnrsamples_ * outcd_->datachar_.nrBytes() ) )
	    mErrRet(tr("Cannot write trace data"))
    }

    headerdonenew_ = false;
    return true;
}


bool SEGYSeisTrcTranslator::close()
{
    bool res = SeisTrcTranslator::close();
    if ( writebuffer_ )
    {
	const int bufsize = nrtrcsinbuffer_*(cTraceHeaderBytes+tracedatabytes_);
	res = sConn().oStream().addBin( writebuffer_, bufsize );
	deleteAndNullArrPtr( writebuffer_ );
    }

    return res;
}


void SEGYSeisTrcTranslator::fillErrMsg( const uiString& s, bool withpos )
{
    const BufferString fnm = sConn().odStream().fileName();

    errmsg_ = tr("%1%2:\n%3")
	    .arg( fnm.isEmpty()
		 ? toUiString(usrname_)
		 : tr("In file '%1'").arg( fnm ) )
	    .arg( withpos
		? tr(" %1").arg( getTrcPosStr() )
		: uiString::emptyString() )
	    .arg( s );
}


bool SEGYSeisTrcTranslator::noErrMsg()
{
    errmsg_.setEmpty(); return false;
}


bool SEGYSeisTrcTranslator::writeSEGYHeader( const SeisStoreAccess& ssa,
					     const char* outfnm )
{
    if ( !ssa.isOK() || !ssa.isPrepared() )
	return false;

    mDynamicCastGet(const SEGYSeisTrcTranslator*,segytr,
		    ssa.seisTranslator())
    if ( !segytr || !segytr->txtHeader() )
	return false;

    BufferString hdr;
    segytr->txtHeader()->getFormattedText( hdr );

    FilePath sgyhdr( outfnm );
    sgyhdr.setExtension( "sgyhdr" );
    od_ostream strm( sgyhdr.fullPath() );
    if ( !strm.isOK() )
	return false;

    strm << hdr << od_endl;
    return true;
}
