/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "segyfiledef.h"

#include "ctxtioobj.h"
#include "genc.h"
#include "ioman.h"
#include "iopar.h"
#include "iostrm.h"
#include "keystrs.h"
#include "seistrctr.h"
#include "segyhdr.h"
#include "zdomain.h"

namespace SEGY
{
const char* FilePars::sKeyForceRev0()	   { return "Force Rev0"; }
const char* FilePars::sKeyRevision()	   { return "Revision"; }
const char* FilePars::sKeyNrSamples()	   { return "Nr samples overrule"; }
const char* FilePars::sKeyNumberFormat()   { return "Number format"; }
const char* FilePars::sKeyByteSwap()	   { return "Byte swapping"; }
const char* FileReadOpts::sKeyCoordScale() { return "Coordinate scaling "
						    "overrule"; }
const char* FileReadOpts::sKeyTimeShift()  { return "Start time overrule"; }
const char* FileReadOpts::sKeySampleIntv() { return "Sample rate overrule"; }
const char* FileReadOpts::sKeyVarStart()   { return "Variable start time"; }
const char* FileReadOpts::sKeyVarStartRg() { return "Start time range"; }
const char* FileReadOpts::sKeyICOpt()	   { return "IC -> XY"; }
const char* FileReadOpts::sKeyHaveTrcNrs() { return "Have trace numbers"; }
const char* FileReadOpts::sKeyTrcNrDef()   { return "Generate trace numbers"; }
const char* FileReadOpts::sKeyPSOpt()	   { return "Offset source"; }
const char* FileReadOpts::sKeyCoordOpt()   { return "Coord source"; }
const char* FileReadOpts::sKeyOffsDef()	   { return "Generate offsets"; }
const char* FileReadOpts::sKeyCoordStart() { return "Generate coords.Start"; }
const char* FileReadOpts::sKeyCoordStep() { return "Generate coords.Step"; }
const char* FileReadOpts::sKeyCoordFileName() { return "Coordinate file"; }
}


static const char* allsegyfmtoptions[] = {
	"From file header",
	"1 - Floating point",
	"2 - Integer (32 bits)",
	"3 - Integer (16 bits)",
	"5 - IEEE float (32 bits)",
	"8 - Signed char (8 bits)",
	nullptr
};

SEGY::FileSpec::FileSpec( const char* fnm )
    : ::FileSpec(fnm)
{}


SEGY::FileSpec::FileSpec( const IOPar& iop )
    : ::FileSpec(iop)
{}


SEGY::FileSpec::~FileSpec()
{}


IOObj* SEGY::FileSpec::getIOObj( bool tmp ) const
{
    IOStream* iostrm;
    const MultiID seisdirky( mIOObjContext(SeisTrc).getSelKey() );
    if ( tmp )
    {
	DBKey idstr( seisdirky, SI().diskLocation() );
	idstr.setObjectID( IOObj::tmpID() );
	iostrm = new IOStream( usrStr(), idstr );
    }
    else
    {
	const DBKey idstr( MultiID::udf(), SI().diskLocation() );
	iostrm = new IOStream( usrStr(), idstr );
	iostrm->acquireNewKeyIn( seisdirky );
    }

    iostrm->fileSpec() = *this;
    iostrm->setGroup( SeisTrcTranslatorGroup::sGroupName() );
    iostrm->setTranslator( "SEG-Y" );
    iostrm->setDirName( "Seismics" );

    return iostrm;
}


void SEGY::FileSpec::fillParFromIOObj( const IOObj& ioobj, IOPar& iop )
{
    mDynamicCastGet(const IOStream*,iostrm,&ioobj)
    if ( iostrm )
	iostrm->fileSpec().fillPar( iop );
}


SEGY::FilePars::FilePars( bool forread )
    : fmt_(forread ? 0 : 1)
    , forread_(forread)
{
    if ( !NeedDataBase() )
	return;

    if ( IOMan::isOK() )
	iomReadyCB( nullptr );
    else
	mAttachCB( IOMan::iomReady(), FilePars::iomReadyCB );
}


SEGY::FilePars::FilePars( const FilePars& oth )
{
    *this = oth;
    if ( NeedDataBase() && IOMan::isOK() )
	mAttachCB(IOM().surveyToBeChanged, FilePars::onSurveyChgCB);
}


SEGY::FilePars::~FilePars()
{
    detachAllNotifiers();
}


SEGY::FilePars& SEGY::FilePars::operator=( const FilePars& oth )
{
    if ( &oth == this )
	return *this;

    ns_ = oth.ns_;
    fmt_ = oth.fmt_;
    byteswap_ = oth.byteswap_;
    forread_ = oth.forread_;
    coordsys_ = oth.coordsys_;
    return *this;
}


void SEGY::FilePars::iomReadyCB( CallBacker* )
{
    mAttachCB( IOM().surveyToBeChanged, FilePars::onSurveyChgCB );
}


void SEGY::FilePars::onSurveyChgCB( CallBacker* )
{
    coordsys_ = nullptr;
}


ConstRefMan<Coords::CoordSystem> SEGY::FilePars::getCoordSys() const
{
    if ( !coordsys_ )
	getNonConst(*this).coordsys_ = SI().getCoordSystem();

    return coordsys_;
}


const char** SEGY::FilePars::getFmts( bool fr )
{
    return fr ? allsegyfmtoptions : allsegyfmtoptions+1;
}


void SEGY::FilePars::setForRead( bool fr )
{
    forread_ = fr;
    if ( !forread_ )
    {
	ns_ = 0;
	if ( fmt_ == 0 ) fmt_ = 1;
    }
}


void SEGY::FilePars::fillPar( IOPar& iop ) const
{
    if ( ns_ > 0 )
	iop.set( sKeyNrSamples(), ns_ );
    else
	iop.removeWithKey( sKeyNrSamples() );
    if ( fmt_ != 0 )
	iop.set( sKeyNumberFormat(), nameOfFmt(fmt_,forread_) );
    else
	iop.removeWithKey( sKeyNumberFormat() );
    iop.set( sKeyByteSwap(), byteswap_ );
}


bool SEGY::FilePars::usePar( const IOPar& iop )
{
    const bool foundns = iop.get( sKeyNrSamples(), ns_ );
    const bool foundbs = iop.get( sKeyByteSwap(), byteswap_ );
    const BufferString fmtstr = iop.find( sKeyNumberFormat() );
    const bool foundnf = !fmtstr.isEmpty();
    if ( foundnf )
	fmt_ = fmtOf( fmtstr, forread_ );

    return foundns || foundbs || foundnf;
}


void SEGY::FilePars::getReport( StringPairSet& report, bool ) const
{
    if ( ns_ > 0 )
	report.add( "Number of samples used", ns_ );
    if ( fmt_ > 0 )
	report.add( forread_ ? "SEG-Y 'format' used" : "SEG-Y 'format'",
		    nameOfFmt(fmt_,forread_) );

    if ( byteswap_ )
    {
	const char* str =
	    byteswap_ == 2 ? (forread_?"All bytes are":"All bytes will be")
	 : (byteswap_ == 1 ? (forread_?"Data bytes are":"Data bytes will be")
		       : (forread_?"Header bytes are":"Header bytes will be") );
	report.add( str, "swapped" );
    }
}


void SEGY::FilePars::getReport( IOPar& iop, bool ) const
{
    if ( ns_ > 0 )
	iop.set( "Number of samples used", ns_ );
    if ( fmt_ > 0 )
	iop.set( forread_ ? "SEG-Y 'format' used" : "SEG-Y 'format'",
		nameOfFmt(fmt_,forread_) );
    if ( byteswap_ )
    {
	const char* str =
	    byteswap_ == 2 ? (forread_?"All bytes are":"All bytes will be")
	 : (byteswap_ == 1 ? (forread_?"Data bytes are":"Data bytes will be")
		       : (forread_?"Header bytes are":"Header bytes will be") );
	iop.set( str, "swapped" );
    }
}


const char* SEGY::FilePars::nameOfFmt( int fmt, bool forread )
{
    const char** fmts = getFmts(true);
    if ( fmt > 0 && fmt < 4 )
	return fmts[fmt];
    if ( fmt == 5 )
	return fmts[4];
    if ( fmt == 8 )
	return fmts[5];

    return forread ? fmts[0] : nameOfFmt( 1, false );
}


int SEGY::FilePars::fmtOf( const char* str, bool forread )
{
    if ( !str || !*str || !iswdigit(*str) )
	return forread ? 0 : 1;

    return (int)(*str - '0');
}


SEGY::FileReadOpts::FileReadOpts( Seis::GeomType gt )
    : forread_(true)
    , coordscale_(mUdf(float))
    , timeshift_(mUdf(float))
    , sampleintv_(mUdf(float))
    , varstartrg_(mUdf(float),mUdf(float))
    , icdef_(Both)
    , havetrcnrs_(true)
    , trcnrdef_(1000,1)
    , psdef_(InFile)
    , offsdef_(0.f,25.f)
    , coorddef_(Present)
    , stepcoord_(1,1)
{
    setGeomType( gt );
    thdef_.fromSettings();
}


SEGY::FileReadOpts::~FileReadOpts()
{}


void SEGY::FileReadOpts::setGeomType( Seis::GeomType gt )
{
    geom_ = gt;
    if ( Seis::is2D(geom_) )
	icdef_ = XYOnly;
}

static int getICOpt( SEGY::FileReadOpts::ICvsXYType opt )
{
    return opt == SEGY::FileReadOpts::XYOnly ? -1
	: (opt == SEGY::FileReadOpts::ICOnly ? 1 : 0);
}


static SEGY::FileReadOpts::ICvsXYType getICType( int opt )
{
    return opt < 0 ? SEGY::FileReadOpts::XYOnly
	: (opt > 0 ? SEGY::FileReadOpts::ICOnly
		   : SEGY::FileReadOpts::Both);
}


#define mFillFromDefIf(cond,def,ky) \
    if ( cond ) \
	def.fillPar( iop, ky ); \
    else \
	def.removeFromPar( iop, ky )

#define mFillIf(cond,key,val) \
    if ( cond ) \
	iop.set( key, val ); \
    else \
	iop.removeWithKey( key )


void SEGY::FileReadOpts::fillPar( IOPar& iop ) const
{
    iop.set( sKeyICOpt(), getICOpt( icdef_ ) );

    mFillFromDefIf(icdef_!=XYOnly,thdef_.inl_,TrcHeaderDef::sInlByte());
    mFillFromDefIf(icdef_!=XYOnly,thdef_.crl_,TrcHeaderDef::sCrlByte());
    mFillFromDefIf(icdef_!=ICOnly,thdef_.xcoord_,TrcHeaderDef::sXCoordByte());
    mFillFromDefIf(icdef_!=ICOnly,thdef_.ycoord_,TrcHeaderDef::sYCoordByte());

    const bool is2d = Seis::is2D( geom_ );
    mFillFromDefIf(is2d,thdef_.trnr_,TrcHeaderDef::sTrNrByte());
    mFillFromDefIf(is2d,thdef_.refnr_,TrcHeaderDef::sRefNrByte());

    mFillIf(!mIsUdf(coordscale_),sKeyCoordScale(),coordscale_);
    mFillIf(!mIsUdf(timeshift_),sKeyTimeShift(),timeshift_);
    mFillIf(!mIsUdf(sampleintv_),sKeySampleIntv(),sampleintv_);
    const bool havevarstart = varstart_ && !mIsUdf(varstartrg_.start_)
					&& !mIsUdf(varstartrg_.stop_);
    if ( havevarstart )
    {
	iop.setYN( sKeyVarStart(), true );
	iop.set( sKeyVarStartRg(), varstartrg_.start_, varstartrg_.stop_ );
    }
    else
    {
	iop.removeWithKey( sKeyVarStart() );
	iop.removeWithKey( sKeyVarStartRg() );
    }

    const bool isps = Seis::isPS( geom_ );

    if ( is2d && !isps )
    {
	iop.setYN( sKeyHaveTrcNrs(), havetrcnrs_ );
	mFillIf(!havetrcnrs_,sKeyTrcNrDef(),trcnrdef_);
	mFillIf(true,sKeyCoordOpt(),(int)coorddef_);
	mFillIf(coorddef_==Generate,sKeyCoordStart(),startcoord_);
	mFillIf(coorddef_==Generate,sKeyCoordStep(),stepcoord_);
	mFillIf(coorddef_==ReadFile,sKeyCoordFileName(),coordfnm_);
    }

    if ( !isps ) return;

    mFillIf(true,sKeyPSOpt(),(int)psdef_);
    mFillIf(psdef_==UsrDef,sKeyOffsDef(),offsdef_);
    mFillFromDefIf(psdef_==InFile,thdef_.offs_,TrcHeaderDef::sOffsByte());
    mFillFromDefIf(psdef_==InFile,thdef_.azim_,TrcHeaderDef::sAzimByte());
}


bool SEGY::FileReadOpts::usePar( const IOPar& iop )
{
    thdef_.usePar( iop );

    iop.get( sKeyCoordScale(), coordscale_ );
    iop.get( sKeyTimeShift(), timeshift_ );
    iop.get( sKeySampleIntv(), sampleintv_ );

    varstart_ = false;
    varstartrg_ = Interval<float>( mUdf(float), mUdf(float) );
    if ( iop.isTrue(sKeyVarStart()) &&
	 iop.get(sKeyVarStartRg(),varstartrg_.start_,varstartrg_.stop_) &&
	 !mIsUdf(varstartrg_.start_) && !mIsUdf(varstartrg_.stop_) )
    {
	varstartrg_.sort();
	varstart_ = true;
    }

    iop.getYN( sKeyHaveTrcNrs(), havetrcnrs_ );
    iop.get( sKeyTrcNrDef(), trcnrdef_ );

    int icopt = getICOpt( icdef_ );
    iop.get( sKeyICOpt(), icopt );
    icdef_ = getICType( icopt );

    int psopt = (int)psdef_;
    iop.get( sKeyPSOpt(), psopt );
    psdef_ = (PSDefType)psopt;
    iop.get( sKeyOffsDef(), offsdef_ );

    int coordopt = (int)coorddef_;
    iop.get( sKeyCoordOpt(), coordopt );
    coorddef_ = (CoordDefType)coordopt;
    iop.get( sKeyCoordStart(), startcoord_ );
    iop.get( sKeyCoordStep(), stepcoord_ );
    iop.get( sKeyCoordFileName(), coordfnm_ );

    return true;
}


void SEGY::FileReadOpts::shallowClear( IOPar& iop )
{
    iop.removeWithKey( sKeyCoordOpt() );
    iop.removeWithKey( sKeyCoordScale() );
    iop.removeWithKey( sKeyTimeShift() );
    iop.removeWithKey( sKeySampleIntv() );
    iop.removeWithKey( sKeyVarStart() );
    iop.removeWithKey( sKeyVarStartRg() );
}


static const ZDomain::Info& reportZDomain( const ZDomain::Info* zinfo )
{
    return zinfo ? *zinfo : SI().zDomainInfo();
}


static BufferString zValueKey( const char* txt, const ZDomain::Info& zdom )
{
    BufferString key( txt, " " );
    key.add( zdom.unitStr(true) );
    return key;
}


static float toUserZ( float z, const ZDomain::Info& zdom )
{
    if ( mIsUdf(z) )
	return z;

    const int userfac = zdom.userFactor();
    return userfac > 0 ? z * sCast(float,userfac) : z;
}


static void reportHdrEntry( StringPairSet& report, const char* nm,
			    const SEGY::HdrEntry& he )
{
    BufferString keyw( nm, " byte" );
    BufferString val;
    if ( he.isUdf() )
	val += "<undef>";
    else
    {
	val += (int)he.bytepos_ + 1;
	val += " (size "; val += he.byteSize(); val += ")";
	report.add( keyw.buf(), val.buf() );
    }
}


void SEGY::FileReadOpts::getReport( StringPairSet& report, bool isrev0,
				    const ZDomain::Info* zinfo ) const
{
    const ZDomain::Info& zdom = reportZDomain( zinfo );
    if ( !mIsUdf(coordscale_) )
	report.add( sKeyCoordScale(), coordscale_ );

    if ( !mIsUdf(timeshift_) )
	report.add( zValueKey("Data starts at",zdom).buf(),
		    toUserZ(timeshift_,zdom) );

    if ( !mIsUdf(sampleintv_) )
	report.add( zValueKey("Sample interval used",zdom).buf(),
		    toUserZ(sampleintv_,zdom) );

    if ( Seis::is2D(geom_) )
    {
	if ( havetrcnrs_ )
	    reportHdrEntry( report, sKey::TraceNr(), thdef_.trnr_ );
	else
	{
	    report.add( "First Trace number", trcnrdef_.start_ );
	    report.add( "Trace number increment", trcnrdef_.step_ );
	}
    }
    else
    {
	report.add( "Positioning defined by",
		icdef_ == XYOnly ? "Coordinates" : "Inline/Crossline" );
	if ( isrev0 )
	{
	    if ( icdef_ != XYOnly )
	    {
		reportHdrEntry( report, "Inline", thdef_.inl_ );
		reportHdrEntry( report, "Crossline", thdef_.crl_ );
	    }
	    else
	    {
		reportHdrEntry( report, "X-coordinate", thdef_.xcoord_ );
		reportHdrEntry( report, "Y-coordinate", thdef_.ycoord_ );
	    }
	}
    }

    if ( Seis::isPS(geom_) )
    {
	report.add( "Offsets",
		   psdef_ == UsrDef	? "User defined"
		: (psdef_ == InFile	? "In file"
					: "Source/Receiver coordinates") );
	if ( psdef_ == UsrDef )
	{
	    report.add( "First Offset", offsdef_.start_ );
	    report.add( "Offset increment", offsdef_.step_ );
	}
	else if ( psdef_ != SrcRcvCoords )
	{
	    reportHdrEntry( report, sKey::Offset(), thdef_.offs_ );
	    if ( !thdef_.azim_.isUdf() )
		reportHdrEntry( report, sKey::Azimuth(), thdef_.azim_ );
	}
    }
}


static void reportHdrEntry( IOPar& iop, const char* nm,
			    const SEGY::HdrEntry& he )
{
    BufferString keyw( nm, " byte" );
    BufferString val;
    if ( he.isUdf() )
	val += "<undef>";
    else
    {
	val += (int)he.bytepos_ + 1;
	val += " (size "; val += he.byteSize(); val += ")";
	iop.set( keyw.buf(), val.buf() );
    }
}


void SEGY::FileReadOpts::getReport( IOPar& iop, bool isrev0,
				    const ZDomain::Info* zinfo ) const
{
    const ZDomain::Info& zdom = reportZDomain( zinfo );
    if ( !mIsUdf(coordscale_) )
	iop.set( sKeyCoordScale(), coordscale_ );

    if ( !mIsUdf(timeshift_) )
	iop.set( zValueKey("Data starts at",zdom).buf(),
	toUserZ(timeshift_,zdom) );

    if ( !mIsUdf(sampleintv_) )
	iop.set( zValueKey("Sample interval used",zdom).buf(),
		 toUserZ(sampleintv_,zdom) );

    if ( Seis::is2D(geom_) )
    {
	if ( havetrcnrs_ )
	    reportHdrEntry( iop, sKey::TraceNr(), thdef_.trnr_ );
	else
	    iop.set( sKeyTrcNrDef(), trcnrdef_ );
    }
    else
    {
	iop.set( "Positioning defined by",
		icdef_ == XYOnly ? "Coordinates" : "Inline/Crossline" );
	if ( isrev0 )
	{
	    if ( icdef_ == XYOnly )
	    {
		reportHdrEntry( iop, "X-coordinate", thdef_.xcoord_ );
		reportHdrEntry( iop, "Y-coordinate", thdef_.ycoord_ );
	    }
	    else
	    {
		reportHdrEntry( iop, "Inline", thdef_.inl_ );
		reportHdrEntry( iop, "Crossline", thdef_.crl_ );
	    }
	}
    }

    if ( Seis::isPS(geom_) )
    {
	iop.set( "Offsets",
		   psdef_ == UsrDef	? "User defined"
		: (psdef_ == InFile	? "In file"
					: "Source/Receiver coordinates") );
	if ( psdef_ == UsrDef )
	    iop.set( sKeyOffsDef(), offsdef_ );
	else if ( psdef_ != SrcRcvCoords )
	{
	    reportHdrEntry( iop, sKey::Offset(), thdef_.offs_ );
	    if ( !thdef_.azim_.isUdf() )
		reportHdrEntry( iop, sKey::Azimuth(), thdef_.azim_ );
	}
    }
}


SEGY::OffsetCalculator::OffsetCalculator()
    : type_(FileReadOpts::InFile)
    , def_(0.f,1.f)
    , is2d_(false)
    , coordscale_(1.0f)
{
    reset();
}


SEGY::OffsetCalculator::~OffsetCalculator()
{}


void SEGY::OffsetCalculator::set( const SEGY::FileReadOpts& opts )
{
    type_ = opts.psdef_;
    def_ = opts.offsdef_;
    is2d_ = Seis::is2D( opts.geomType() );
    coordscale_ = opts.coordscale_;
    reset();
}


void SEGY::OffsetCalculator::reset()
{
    curoffs_ = def_.start_;
    prevbid_.inl() = prevbid_.crl() = mUdf(int);
}


void SEGY::OffsetCalculator::setOffset( SeisTrcInfo& ti,
					const SEGY::TrcHeader& trchdr ) const
{
    if ( type_ == FileReadOpts::InFile )
	return;
    else if ( type_ == FileReadOpts::SrcRcvCoords )
    {
	Coord c1( trchdr.getCoord(true,coordscale_) );
	Coord c2( trchdr.getCoord(false,coordscale_) );
	ti.setPSFlds( c1, c2 );
	return;
    }

    bool diffcrl = false;
    bool diffinl = false;
    if ( is2d_ )
	diffcrl = mIsUdf(prevbid_.trcNr()) || prevbid_.trcNr() != ti.trcNr();
    else
    {
	diffinl = mIsUdf(prevbid_.inl()) || prevbid_.inl() != ti.inl();
	diffcrl = mIsUdf(prevbid_.crl()) || prevbid_.crl() != ti.crl();
    }

    if ( diffcrl || diffinl )
	curoffs_ = def_.start_;
    else
	curoffs_ += def_.step_;

    ti.offset_ = curoffs_;
    if ( is2d_ )
	prevbid_.trcNr() = ti.trcNr();
    else
	prevbid_ = ti.binID();
}
