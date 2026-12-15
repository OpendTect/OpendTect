/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiexphorizon.h"

#include "emhorizon3d.h"
#include "emioobjinfo.h"
#include "emmanager.h"
#include "emsurfaceauxdata.h"
#include "emsurfaceiodata.h"
#include "emsurfacetr.h"
#include "executor.h"
#include "ioman.h"
#include "file.h"
#include "filepath.h"
#include "ioobj.h"
#include "iopar.h"
#include "keystrs.h"
#include "mousecursor.h"
#include "oddirs.h"
#include "od_helpids.h"
#include "od_ostream.h"
#include "ptrman.h"
#include "strmprov.h"
#include "survinfo.h"
#include "transl.h"
#include "unitofmeasure.h"
#include "zaxistransform.h"
#include "zdomain.h"

#include "uibutton.h"
#include "uicoordsystem.h"
#include "uifileinput.h"
#include "uigeninput.h"
#include "uiioobjselgrp.h"
#include "uiiosurface.h"
#include "uimsg.h"
#include "uimultisurfaceread.h"
#include "uistrings.h"
#include "uitaskrunner.h"
#include "uit2dconvsel.h"
#include "uiunitsel.h"

#include <stdio.h> // for sprintf


static uiStringSet exptyps()
{
    uiStringSet exptyps;
    exptyps.add( toUiString("%1/%2").arg(uiStrings::sX())
						    .arg(uiStrings::sY()) );
    exptyps.add( toUiString("%1/%2").arg(uiStrings::sInline())
						.arg(uiStrings::sCrossline()) );
    exptyps.add( toUiString("%1/%2 and %3/%4")
		 .arg(uiStrings::sX())
		 .arg(uiStrings::sY())
		 .arg(uiStrings::sInline())
		 .arg(uiStrings::sCrossline()));
    exptyps.add( toUiString("IESX (3d_ci7m)") );
    return exptyps;
}

static uiStringSet hdrtyps()
{
    uiStringSet hdrtyps;
    hdrtyps.add(uiStrings::sNo());
    hdrtyps.add( od_static_tr("hdrtyps", "Single Line") );
    hdrtyps.add( od_static_tr("hdrtyps", "Multi Line") );
    return hdrtyps;
}


#define mHdr1GFLineLen 102
#define mDataGFLineLen 148


mExpClass(uiEarthModel) Write3DHorASCII : public Executor
{ mODTextTranslationClass(Write3DHorASCII)
public:
	struct Setup
	{
	    Setup()
		: doxy_(true)
		, doic_(true)
		, addzpos_(true)
		, dogf_(false)
		, issingle_(true)
		, nrattrib_(1)
	    {
		udfstr_ = mUdf(float);
	    }

	  mDefSetupMemb(bool,doxy)
	  mDefSetupMemb(bool,doic)
	  mDefSetupMemb(bool,addzpos)
	  mDefSetupMemb(bool,dogf)
	  mDefSetupMemb(bool,issingle)
	  mDefSetupMemb(int,nrattrib)
	  mDefSetupMemb(BufferString,udfstr)
      };

Write3DHorASCII( od_ostream&, int sectionidx, int sidx, const EM::Horizon3D*,
			    const UnitOfMeasure*, const Coords::CoordSystem*,
			    const Setup& );

    int				nextStep() override;
    const char*			message() const override    { return msg_; }
    const char*			nrDoneText() const override;
    od_int64			nrDone() const override;
    od_int64			totalNr() const override;

protected:
    od_ostream&			stream_;
    const int			sidx_;
    int				maxsize_;
    const EM::Horizon3D*	hor_;
    EM::EMObjectIterator*	it_;
    const UnitOfMeasure*	zunitout_;
    BufferString		msg_;
    int				counter_;
    ConstRefMan<Coords::CoordSystem>  coordsys_;
    const Setup			setup_;
};


Write3DHorASCII::Write3DHorASCII( od_ostream& stream, const int sectionidx,
    const int sidx, const EM::Horizon3D* hor, const UnitOfMeasure* unit,
    const Coords::CoordSystem* crs, const Setup& su )
    : Executor(hor->name())
    , stream_(stream)
    , sidx_(sidx)
    , hor_(hor)
    , zunitout_(unit)
    , counter_(0)
    , setup_(su)
{
    it_ = hor->createIterator();
    maxsize_ = it_->maximumSize();
    if ( crs && !(*crs == *SI().getCoordSystem()) )
	coordsys_ = crs;
}


od_int64 Write3DHorASCII::nrDone() const
{
    return counter_ < maxsize_ ? counter_ : -1;
}


const char* Write3DHorASCII::nrDoneText() const
{
    return "Number of points processed";
}


od_int64 Write3DHorASCII::totalNr() const
{
    return maxsize_;
}


static void writeGF( od_ostream& strm, const BinID& bid, float z,
	      float val, const Coord& crd, int segid )
{
    const double crl = bid.crl();
    const float gfval = mIsUdf(val) ? MAXFLOAT : val ;
    const double depth = mIsUdf(z) ? MAXFLOAT : z ;

    BufferString xval_str, yval_str, segid_str, temp_intstr, depth_str, crl_str,
			 bid_str, gfval_str, bid_inlstr;

    xval_str.set( crd.x_, 16, 'E', 8 );
    yval_str.set( crd.y_, 16, 'E', 8 );
    segid_str.set( segid, (od_uint16)3 );
    temp_intstr.set( 14, (od_uint16)3 );
    depth_str.set( depth, 9, 'f', 2 );
    crl_str.set( crl, 10, 'f', 2 );
    bid_str.set( bid.crl(), (od_uint16)5 );
    gfval_str.set( gfval, 14, 'E', 7);
    bid_inlstr.set( bid.inl(), (od_uint16)7 );

    BufferString tmpstr(mDataGFLineLen+2, false);
    tmpstr.add( xval_str ).add( yval_str ).add( segid_str ).add( temp_intstr )
	      .add( depth_str ).add( crl_str ).add( crl_str ).add( bid_str )
	  .add( gfval_str ).add( " I" ).add( bid_inlstr ).add( " XX" )
	  .addNewLine();
    strm << tmpstr;
}


#define mFlushInterval 1000
int Write3DHorASCII::nextStep()
{
    BufferString str;
    const EM::PosID posid = it_->next();
    if ( !posid.objectID().isValid() || counter_ > maxsize_ )
    {
	stream_.flush();
	if ( stream_.isBad() )
	{
	    msg_ =  "Cannot write output file";
	    Executor::ErrorOccurred();
	}

	return Executor::Finished();
    }

    if ( !setup_.issingle_ )
    {
	BufferString hornm( hor_->name() );
	stream_ << hornm.quote('\"') << od_tab;
    }

    Coord3 crd = hor_->getPos( posid );
    const BinID bid = SI().transform( crd.coord() );
    const UnitOfMeasure* horzunit = hor_->zUnit();
    if ( !mIsUdf(crd.z_) && zunitout_ )
        convValue( crd.z_, horzunit, zunitout_ );

    if ( coordsys_ )
    {
	const Coord crdxy =
		coordsys_->convertFrom( crd.coord(), *SI().getCoordSystem() );
        crd.setXY( crdxy.x_, crdxy.y_ );
    }

    if ( setup_.dogf_ )
    {
	const float auxvalue = setup_.nrattrib_ > 0
	    ? hor_->auxdata.getAuxDataVal(0,posid) : mUdf(float);
        writeGF( stream_, bid, (float) crd.z_, auxvalue,
		 crd.coord(), sidx_ );
	Executor::MoreToDo();
    }

    str.setEmpty();
    if ( setup_.doxy_ )
        str.add( toString(crd.x_,0,'f',2) ).addTab()
	   .add( toString(crd.y_,0,'f',2) );

    if ( setup_.doxy_ && setup_.doic_ )
	str.addTab();

    if ( setup_.doic_ )
	str.add( bid.inl() ).addTab().add( bid.crl() );

    // ostreams print doubles awfully
    stream_ << str;

    str.setEmpty();
    if ( setup_.addzpos_ )
    {
        if ( mIsUdf(crd.z_) )
	    stream_ << od_tab << setup_.udfstr_;
	else
	{
            str.addTab().add( crd.z_ );
	    stream_ << str;
	}
    }

    for ( int idx=0; idx<setup_.nrattrib_; idx++ )
    {
	const float auxvalue = hor_->auxdata.getAuxDataVal( idx, posid );
	if ( mIsUdf(auxvalue) )
	    stream_ << od_tab << setup_.udfstr_;
	else
	{
	    str = od_tab; str += auxvalue;
	    stream_ << str;
      }
    }

    stream_ << od_newline;

    if ( setup_.dogf_ )
	stream_ << "EOD";

    counter_++;
    if ( counter_%mFlushInterval == 0 )
    {
	stream_.flush();
	if ( stream_.isBad() )
	{
	    msg_ =  "Cannot write output file";
	    Executor::ErrorOccurred();
	}
    }

    return Executor::MoreToDo();
}


// uiExportHorizon

uiExportHorizon::Setup::Setup( bool isbulk )
    : isbulk_(isbulk)
    , multisel_(OD::ChooseAtLeastOne)
{
    multisel_.allowsetdefault( true );
}


uiExportHorizon::Setup::~Setup()
{}


uiExportHorizon::uiExportHorizon( uiParent* p, bool isbulk )
    : uiExportHorizon( p, Setup(isbulk) )
{
}


uiExportHorizon::uiExportHorizon( uiParent* p, const Setup& su )
    : uiDialog(p,uiDialog::Setup(uiStrings::phrExport(uiStrings::sHorizon()),
				 mODHelpKey(mExportHorizonHelpID)))
    , isbulk_(su.isbulk_)
{
    setOkCancelText( uiStrings::sExport(), uiStrings::sClose() );
    setDeleteOnClose( false );

    uiObject* attachobj = nullptr;

    if ( isbulk_ )
    {
	horzdomypefld_ = new uiGenInput( this, tr("Depth Domain"),
				    BoolInpSpec(SI().zIsTime(),
				    uiStrings::sTime(), uiStrings::sDepth()) );
	mAttachCB( horzdomypefld_->valueChanged,
		   uiExportHorizon::zDomainTypeChg );

	auto* multigrp = new uiGroup( this, "Multi Surface Read" );
	multigrp->attach( alignedBelow, horzdomypefld_ );
	const char* surftype = EMHorizon3DTranslatorGroup::sGroupName();
	const ZDomain::Info& depthinfo = SI().depthsInFeet() ?
			ZDomain::DepthFeet() : ZDomain::DepthMeter();
	multisurfdepthread_ = new uiMultiSurfaceRead( multigrp, surftype,
				&depthinfo, su.multisel_, su.constraints_ );
	multisurftimeread_ = new uiMultiSurfaceRead( multigrp, surftype,
				&ZDomain::TWT(), su.multisel_, su.constraints_);
	attachobj = multigrp->attachObj();
    }
    else
    {
	uiSurfaceRead::SelSetup srsu(
				EMHorizon3DTranslatorGroup::sGroupName() );
	srsu.withsubsel_ = true;
	srsu.withsectionfld_ = false;
	srsu.objsel_ = su.objsel_;
	srsu.constraints_ = su.constraints_;
	infld_ = new uiSurfaceRead( this, srsu );
	mAttachCB( infld_->inpChange, uiExportHorizon::inpSel );
	mAttachCB( infld_->attrSelChange, uiExportHorizon::attrSel );
	attachobj = infld_->attachObj();
    }

    typfld_ = new uiGenInput( this, uiStrings::phrOutput( uiStrings::sType() ),
			      StringListInpSpec(exptyps()) );
    mAttachCB( typfld_->valueChanged, uiExportHorizon::typChg );
    typfld_->attach( alignedBelow, attachobj );
    attachobj = typfld_->attachObj();

    settingsbutt_ = new uiPushButton( this, uiStrings::sSettings(),
				      mCB(this,uiExportHorizon,settingsCB),
				      false);
    settingsbutt_->attach( rightOf, typfld_ );

    if ( SI().hasProjection() )
    {
	coordsysselfld_ = new Coords::uiCoordSystemSel( this );
	coordsysselfld_->attach( alignedBelow, attachobj );
	attachobj = coordsysselfld_->attachObj();
    }

    writezfld_ = new uiGenInput( this, tr("Write Z"), BoolInpSpec(true) );
    writezfld_->attach( alignedBelow, attachobj );
    mAttachCB( writezfld_->valueChanged, uiExportHorizon::addZChg );

    unitsel_ = new uiUnitSel( this, uiUnitSel::Setup(tr("Z Unit")) );
    unitsel_->setUnit( UnitOfMeasure::surveyDefZUnit() );
    unitsel_->attach( alignedBelow, writezfld_ );

    const uiStringSet& headerdrtyps = hdrtyps();
    headerfld_ = new uiGenInput( this, tr("Header"),
				 StringListInpSpec(headerdrtyps) );
    headerfld_->setText( headerdrtyps[1].getString() );
    headerfld_->attach( alignedBelow, unitsel_ );

    udffld_ = new uiGenInput( this, tr("Undefined value"),
			      StringInpSpec(sKey::FloatUdf()) );
    udffld_->attach( alignedBelow, headerfld_ );

    outfld_ = new uiASCIIFileInput( this, false );
    outfld_->attach( alignedBelow, udffld_ );

    mAttachCB( postFinalize(), uiExportHorizon::initGrpCB );
    mAttachCB( this->afterPopup, uiExportHorizon::onPopupCB );
}


uiExportHorizon::~uiExportHorizon()
{
    detachAllNotifiers();
}


void uiExportHorizon::initGrpCB( CallBacker* )
{
    typChg( nullptr );
    if ( isbulk_ )
	zDomainTypeChg( nullptr );
    else
	inpSel( nullptr );
}


void uiExportHorizon::onPopupCB( CallBacker* )
{
    if ( isbulk_ )
    {
	multisurfdepthread_->update();
	multisurftimeread_->update();
    }
}


#define mErrRet(s) { uiMSG().error(s); return false; }


static void initGF( od_ostream& strm, const char* hornm,
		    const char* comment )
{
    BufferString hnm( hornm );
    hnm.clean();

    BufferString tmpstr( mHdr1GFLineLen+2, false );
    tmpstr.add( "PROFILE" ).addSpace( 17 ).add( "TYPE 1  4" ).addSpace( 45 )
	  .add( "3d_ci7m.ifdf" ).addSpace( 5 )
	  .add( SI().getXYUnitString(false) ).add( " ms" ).addNewLine();

    int sz = hnm.size();
    if ( sz > 17 )
	sz = 17;

    OD::memCopy( tmpstr.getCStr()+8, hnm.buf(), sz );
    hnm = comment;
    sz = hnm.size(); if ( sz > 45 ) sz = 45;
    OD::memCopy( tmpstr.getCStr()+35, hnm.buf(), sz );
    strm << tmpstr << "SNAPPING PARAMETERS 5	 0 1" << od_endl;
}


void uiExportHorizon::writeHeader( od_ostream& strm )
{
    if ( headerfld_->getIntValue() == 0 )
	return;

    BufferStringSet selattribs;
    if ( isbulk_ )
    {
	TypeSet<MultiID> midset;
	if ( getInputMIDs(midset) )
	{
	    EM::SurfaceIOData sd;
	    uiString errmsg;
	    for ( int idx=0; idx<midset.size(); idx++ )
	    {
		if ( !EM::EMM().getSurfaceData(midset[idx],sd,errmsg) )
		    continue;

		for ( int iattr=0; iattr<sd.valnames.size(); iattr++ )
		    selattribs.addIfNew( sd.valnames.get(iattr) );
	    }
	}
    }
    else if ( infld_->haveAttrSel() )
	infld_->getSelAttributes( selattribs );

    const int typ = typfld_->getIntValue();
    const bool doxy = typ==0 || typ==2;
    const bool doic = typ==1 || typ==2;
    const bool addzpos = writezfld_->getBoolValue();
    if ( headerfld_->getIntValue() == 1 )
    {
	BufferString posstr;
	if ( isbulk_ )
	    posstr.add( sKey::Name() ).addTab();

	if ( doxy )
	    posstr += "\"X\"\t\"Y\"";

	if ( doxy && doic )
	    posstr += "\t";

	if ( doic )
	    posstr += "\"Inline\"\t\"Crossline\"";

	if ( addzpos )
	    posstr += "\t\"Z\"";

	for ( int idx=0; idx<selattribs.size(); idx++ )
	{
	    posstr += "\t\"";
	    posstr += selattribs.get( idx ); posstr += "\"";
	}

	strm << "# " << posstr.buf();
    }
    else
    {
	if ( doxy && doic )
	    strm << "# 1: X\n# 2: Y\n# 3: Inline\n# 4: Crossline";
	else if ( doxy )
	    strm << "# 1: X\n# 2: Y";
	else if ( doic )
	    strm << "# 1: Inline\n# 2: Crossline";

	int colidx = doxy && doic ? 5 : 3;
	if ( addzpos )
	{
	    strm << "\n# " << colidx << ": Z";
	    colidx++;
	}

	for ( int idx=0; idx<selattribs.size(); idx++ )
	{
	    strm << "\n# " << colidx << ": ";
	    strm << selattribs.get( idx );
	    colidx++;
	}
    }

    strm << "\n# - - - - - - - - - -\n";
}


bool uiExportHorizon::writeAscii()
{
    TypeSet<MultiID> midset;
    if ( !getInputMIDs(midset) )
	mErrRet(tr("Cannot find object in database"))

    const int typ = typfld_->getIntValue();
    const bool doxy = typ==0 || typ==2;
    const bool doic = typ==1 || typ==2;
    const bool addzpos = writezfld_->getBoolValue();
    const bool dogf = exportToGF();

    BufferString udfstr = udffld_->text();
    if ( udfstr.isEmpty() )
	udfstr = sKey::FloatUdf();

    EM::EMManager& em = EM::EMM();
    EM::SurfaceIOData sd;
    uiString errmsg;
    const BufferString outfnm = outfld_->fileName();
    od_ostream stream( outfnm.buf() );
    if ( stream.isBad() )
	mErrRet( uiStrings::sCantOpenOutpFile() );

    if ( !dogf )
    {
	stream.stdStream() << std::fixed;
	writeHeader( stream );
    }

    for ( int horidx=0; horidx<midset.size(); horidx++ )
    {
	ConstPtrMan<IOObj> ioobj = IOM().get( midset[horidx] );
	if ( !ioobj )
	    mErrRet(uiStrings::phrCannotFind( tr("horizon object")));

	if ( !em.getSurfaceData(ioobj->key(),sd,errmsg) )
	    mErrRet( errmsg )

	EM::SurfaceIODataSelection sels( sd );
	if ( isbulk_ )
	    sels.setDefault();
	else
	    infld_->getSelection( sels );

	RefMan<EM::EMObject> emobj = em.createTempObject( ioobj->group() );
	if ( !emobj )
	    mErrRet(uiStrings::sCantCreateHor())

	emobj->setMultiID( ioobj->key() );
	mDynamicCastGet(EM::Horizon3D*,hor,emobj.ptr())
	PtrMan<Task> loader = hor->geometry().loader( &sels );
	if ( !loader )
	    mErrRet( uiStrings::phrCannotRead( uiStrings::sHorizon() ) )

	uiTaskRunner taskrunner( this );
	if ( !TaskRunner::execute(&taskrunner,*loader) )
	    return false;

	if ( dogf && sels.selvalues.size() > 1 && uiMSG().askContinue(
			tr("Only the first selected attribute will be used\n"
				 "Do you wish to continue?")) )
	    return false;

	MouseCursorChanger cursorlock( MouseCursor::Wait );
	const UnitOfMeasure* unit = unitsel_->getUnit();
	const int nrattribs = hor->auxdata.nrAuxData();
	BufferString dispstr("Writing Horizon ");
	dispstr.add( hor->name() );
	ExecutorGroup exphorgrp( dispstr );

	if ( stream.isBad() )
	    mErrRet( uiStrings::sCantOpenOutpFile() );

	if ( dogf )
	    initGF( stream, gfname_.buf(), gfcomment_.buf() );

	Write3DHorASCII::Setup su;
	su.addzpos( addzpos ).doxy( doxy ).doic(doic).dogf( dogf )
	    .issingle( !isbulk_ ).nrattrib( nrattribs ).udfstr( udfstr );

	ConstRefMan<Coords::CoordSystem> crs =
	    coordsysselfld_ ? coordsysselfld_->getCoordSystem() : nullptr;
	Write3DHorASCII* executor = new Write3DHorASCII( stream, 0,
			0, hor, unit, crs.ptr(), su );
	exphorgrp.add( executor );
	if ( !TaskRunner::execute(&taskrunner,exphorgrp) )
	    return false;
    }

    return true;
}


void uiExportHorizon::zDomainTypeChg(CallBacker*)
{
    const bool istime = horzdomypefld_->getBoolValue();
    multisurfdepthread_->display( !istime );
    multisurftimeread_->display( istime );
    const ZDomain::Info& zinfo( istime ? ZDomain::Time() : ZDomain::Depth() );
    unitsel_->setUnit( UnitOfMeasure::zUnit(zinfo,false) );
}


bool uiExportHorizon::acceptOK( CallBacker* )
{
    const BufferString outfnm( outfld_->fileName() );
    if ( outfnm.isEmpty() )
	mErrRet( uiStrings::sSelOutpFile() );

    if ( File::exists(outfnm) &&
	 !uiMSG().askOverwrite(uiStrings::sOutputFileExistsOverwrite()) )
	return false;

    const FilePath fnmfp( outfnm );
    SetExportToDir( fnmfp.pathOnly() );

    const bool res = writeAscii();
    if ( !res )
    {
      uiMSG().error( uiStrings::phrCannotWrite(tr("output file.")));
      return false;
    }

    uiString msg = tr("%1 successfully exported."
			"\n\nDo you want to export more %2?").arg(
				  uiStrings::sHorizon(!isbulk_?1:mPlural))
				  .arg(uiStrings::sHorizon(mPlural));
    bool ret = uiMSG().askGoOn( msg, uiStrings::sYes(),
				tr("No, close window") );
    return !ret;
}


bool uiExportHorizon::getInputMIDs( TypeSet<MultiID>& midset )
{
    if ( !isbulk_ )
    {
	const IOObj* ioobj = infld_->selIOObj();
	if ( !ioobj ) return false;

	MultiID mid = ioobj->key();
	midset.add(mid);
    }
    else
    {
	const bool istime = horzdomypefld_->getBoolValue();
	if ( istime )
	    multisurftimeread_->getSurfaceIds( midset );
	else
	    multisurfdepthread_->getSurfaceIds( midset );
    }

    return true;
}


void uiExportHorizon::typChg( CallBacker* cb )
{
    if ( coordsysselfld_ )
    {
	const int typesel = typfld_->getIntValue();
	const bool expxy = typesel==0 || typesel==2;
	coordsysselfld_->display( expxy );
    }

    attrSel( cb );
    addZChg( cb );

    const bool isgf = exportToGF();
    headerfld_->display( !isgf );
    if ( isgf && gfname_.isEmpty() )
	settingsCB( cb );
}


void uiExportHorizon::inpSel( CallBacker* )
{
    const IOObj* ioobj = infld_ ? infld_->selIOObj() : nullptr;
    if ( !ioobj )
	return;

    gfname_ = ioobj->name();
    const EM::IOObjInfo info( ioobj->key() );
    unitsel_->setUnit( UnitOfMeasure::zUnit(info.zDomain(),false) );

    const FilePath prevfnm( outfld_->fileName() );
    FilePath fp( ioobj->mainFileName() );
    fp.setExtension( prevfnm.isEmpty() ? outfld_->defaultExtension()
				       : prevfnm.extension() );
    outfld_->setFileName( fp.fileName() );
}


void uiExportHorizon::addZChg( CallBacker* )
{
    const bool isgf = exportToGF();
    settingsbutt_->display( isgf );
    writezfld_->display( !isgf );
    const bool addz = writezfld_->getBoolValue();
    unitsel_->display( isgf || addz );
}


bool uiExportHorizon::exportToGF() const
{
    return typfld_->getIntValue()==3;
}


void uiExportHorizon::attrSel( CallBacker* )
{
    const bool isgf = exportToGF();
    const bool haveattrs = isbulk_ || (infld_ && infld_->haveAttrSel());
    udffld_->display( !isgf && haveattrs );
}


void uiExportHorizon::settingsCB( CallBacker* )
{
    if ( typfld_->getIntValue() != 3 )
	return;

    uiDialog dlg( this, uiDialog::Setup(tr("IESX details"),
					mNoHelpKey) );
    uiGenInput* namefld = new uiGenInput( &dlg, tr("Horizon name in file") );
    uiGenInput* commentfld = new uiGenInput( &dlg, tr("[Comment]") );
    commentfld->attach( alignedBelow, namefld );
    namefld->setText( gfname_.buf() );
    commentfld->setText( gfcomment_.buf() );

    while ( dlg.go() )
    {
	StringView nm = namefld->text();
	if ( nm.isEmpty() )
	{
	    uiMSG().error( tr("No name selected") );
	    continue;
	}

	gfname_ = namefld->text();
	gfcomment_ = commentfld->text();
	return;
    }
}
