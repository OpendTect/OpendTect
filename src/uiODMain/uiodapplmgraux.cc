/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiodapplmgraux.h"
#include "uiodapplmgr.h"

#include "ctxtioobj.h"
#include "datapointset.h"
#include "filepath.h"
#include "genc.h"
#include "ioobj.h"
#include "od_helpids.h"
#include "oddirs.h"
#include "odinst.h"
#include "odsession.h"
#include "posvecdataset.h"
#include "posvecdatasettr.h"
#include "string2.h"
#include "survinfo.h"
#include "mousecursor.h"

#include "uiioobjseldlg.h"
#include "ui2dgeomman.h"
#include "uibatchlaunch.h"
#include "uibatchprestackproc.h"
#include "uibatchprogs.h"
#include "uicoltabexport.h"
#include "uicoltabimport.h"
#include "uicoltabman.h"
#include "uiconvpos.h"
#include "uidatapointset.h"
#include "uidatapointsetio.h"
#include "uidatapointsetman.h"
#include "uiimpexppdf.h"
#include "uiimpexp2dgeom.h"
#include "uiimppvds.h"
#include "uimanprops.h"
#include "uimsg.h"
#include "uipluginman.h"
#include "uiprestackanglemutecomputer.h"
#include "uiprestackexpmute.h"
#include "uiprestackimpmute.h"
#include "uiprobdenfuncman.h"
#include "uirandomlineman.h"
#include "uiseisbayesclass.h"
#include "uiseis2dfrom3d.h"
#include "uiseis2dto3d.h"
#include "uiseis2dto3dinterpol.h"
#include "uiselsimple.h"
#include "uishortcuts.h"
#include "uistrattreewin.h"
#include "uistrings.h"
#include "uivelocityfunctionimp.h"
#include "uivisdatapointsetdisplaymgr.h"

#include "uiattribpartserv.h"
#include "uiemattribpartserv.h"
#include "uiempartserv.h"
#include "uipickpartserv.h"
#include "uiseispartserv.h"
#include "uiwellattribpartserv.h"
#include "uiwellpartserv.h"


uiODApplService::uiODApplService( uiParent* p, uiODApplMgr& am )
    : uiApplService(p,am,"OpendTect")
{}


uiODApplService::~uiODApplService()
{}


//uiODApplMgrDispatcher

uiODApplMgrDispatcher::uiODApplMgrDispatcher( uiODApplMgr& a, uiParent* p )
    : am_(a)
    , par_(p)
{}


uiODApplMgrDispatcher::~uiODApplMgrDispatcher()
{
    deleteDlgs();
    deepErase( uidpsset_ );
}


void uiODApplMgrDispatcher::survChg( bool before )
{
    if ( before )
	deleteDlgs();

    deepErase( uidpsset_ );
}


void uiODApplMgrDispatcher::deleteDlgs()
{
    closeAndNullPtr( convposdlg_ );
    closeAndNullPtr( mandpsdlg_ );
    closeAndNullPtr( manpropsdlg_ );
    closeAndNullPtr( man2dgeomdlg_ );
    closeAndNullPtr( manpdfdlg_ );
    closeAndNullPtr( mansessiondlg_ );
    closeAndNullPtr( impcrossplotdlg_ );
    closeAndNullPtr( expcrossplotdlg_ );
    closeAndNullPtr( impmutedlg_ );
    closeAndNullPtr( imppdfdlg_ );
    closeAndNullPtr( exppdfdlg_ );
    closeAndNullPtr( impvelfunc2d_ );
    closeAndNullPtr( impvelfunc3d_ );
    closeAndNullPtr( exp2dgeomdlg_ );
    closeAndNullPtr( imp2dgeomdlg_ );
    closeAndNullPtr( batchprocps2ddlg_ );
    closeAndNullPtr( batchprocps3ddlg_ );
}


void uiODApplMgrDispatcher::doOperation( int iot, int iat, int opt )
{
    const uiODApplMgr::ObjType ot = (uiODApplMgr::ObjType)iot;
    const uiODApplMgr::ActType at = (uiODApplMgr::ActType)iat;

    uiEMPartServer& emserv = *am_.EMServer();
    uiPickPartServer& pickserv = *am_.pickServer();
    uiSeisPartServer& seisserv = *am_.seisServer();
    uiWellPartServer& wellserv = *am_.wellServer();
    uiAttribPartServer& attrserv = *am_.attrServer();
    uiEMAttribPartServer& emattrserv = *am_.EMAttribServer();

    switch ( ot )
    {
    case uiODApplMgr::ObjType::NrObjTypes:
    break;
    case uiODApplMgr::ObjType::Seis:
	switch ( at )
	{
	case uiODApplMgr::ActType::Exp: seisserv.exportSeis( opt );	break;
	case uiODApplMgr::ActType::Man: seisserv.manageSeismics( opt ); break;
	case uiODApplMgr::ActType::Imp: seisserv.importSeis( opt );	break;
	}
    break;
    case uiODApplMgr::ObjType::Hor:
	switch ( at )
	{
	case uiODApplMgr::ActType::Imp:
	    if ( opt == 0 )
		emserv.import3DHorGeom();
	    else if ( opt == 1 )
		emserv.import3DHorAttr();
	    else if ( opt == 2 )
		emattrserv.import2DHorizon();
	    else if ( opt == 3 )
		emserv.import3DHorGeom( true );
	    else if ( opt == 4 )
		emserv.importBulk2DHorizon();
	break;
	case uiODApplMgr::ActType::Exp:
	    if ( opt == 0 )
		emserv.export3DHorizon();
	    else if ( opt == 1 )
		emserv.export2DHorizon();
	    else if ( opt == 2 )
		emserv.export3DHorizon(true);
	    else if ( opt == 3 )
		emserv.export2DHorizon(true);
	break;
	case uiODApplMgr::ActType::Man:
	    if ( opt == 0 )
		opt = SI().has3D() ? 2 : 1;

	    if ( opt == 1 )
		emserv.manage2DHorizons();
	    else if ( opt == 2 )
		emserv.manage3DHorizons();
	break;
	}
    break;
    case uiODApplMgr::ObjType::Flt:
	switch( at )
	{
	case uiODApplMgr::ActType::Imp:
	    if ( opt==0 )
		emserv.importFault();
	    else if ( opt==1 )
		emserv.importBulkFaults();
	break;
	case uiODApplMgr::ActType::Exp:
	    emserv.exportFault( opt==0 );
	break;
	case uiODApplMgr::ActType::Man:
	    if ( opt == 0 )
		opt = SI().has3D() ? 2 : 1;

	    if ( opt == 1 )
		emserv.manageFaultStickSets();
	    else if ( opt == 2 )
		emserv.manage3DFaults();
	break;
	}
    break;
    case uiODApplMgr::ObjType::Fltss:
	switch ( at )
	{
	    case uiODApplMgr::ActType::Imp:
	    if ( opt == 0 )
		emserv.importFaultStickSet();
	    else if ( opt == 1 )
		emserv.import2DFaultStickset();
	    else if ( opt == 2 )
		emserv.importBulkFaultStickSet();
	    else if ( opt == 3 )
		emserv.importBulk2DFaultStickset();
	    break;
	    case uiODApplMgr::ActType::Exp:
		emserv.exportFaultStickSet( opt==0 );
	    break;
	    default:
		break;
	}
    break;
    case uiODApplMgr::ObjType::FltSet:
	switch( at )
	{
	case uiODApplMgr::ActType::Imp:
	    emserv.importFaultSet();
	break;
	case uiODApplMgr::ActType::Exp:
	    emserv.exportFaultSet();
	break;
	case uiODApplMgr::ActType::Man:
	    emserv.manageFaultSets();
	break;
	}
    break;
    case uiODApplMgr::ObjType::Wll:
	switch ( at )
	{
	case uiODApplMgr::ActType::Imp:
	    if ( opt == 0 )
		wellserv.importTrack();
	    else if ( opt == 1 )
		wellserv.importLogs();
	    else if ( opt == 2 )
		wellserv.importMarkers();
	    else if ( opt == 4 )
		wellserv.createSimpleWells();
	    else if ( opt == 5 )
		wellserv.bulkImportTrack();
	    else if ( opt == 6 )
		wellserv.bulkImportLogs();
	    else if ( opt == 7 )
		wellserv.bulkImportMarkers();
	    else if ( opt == 8 )
		wellserv.bulkImportD2TModel();
	    else if ( opt == 9 )
		wellserv.bulkImportDirectional();
	break;
	case uiODApplMgr::ActType::Exp:
	    if ( opt == 0 )
		wellserv.exportWellData();
	    else if ( opt == 1 )
		wellserv.exportLogToLAS();
	break;
	case uiODApplMgr::ActType::Man: wellserv.manageWells();
	break;
	default:	break;
	}
    break;
    case uiODApplMgr::ObjType::Attr:
	switch( at )
	{
	case uiODApplMgr::ActType::Man: attrserv.manageAttribSets( opt==1 );
	break;
	case uiODApplMgr::ActType::Imp:
	    if ( opt == 0 )
		attrserv.importAttrSetFromFile();
	    else if ( opt == 1 )
		attrserv.importAttrSetFromOtherSurvey();
	break;
	default:	break;
	}
    break;
    case uiODApplMgr::ObjType::Pick:
	switch ( at )
	{
	case uiODApplMgr::ActType::Imp: pickserv.importSet();		break;
	case uiODApplMgr::ActType::Exp: pickserv.exportSet();		break;
	case uiODApplMgr::ActType::Man: pickserv.managePickSets();	break;
	}
    break;
    case uiODApplMgr::ObjType::Wvlt:
	switch ( at )
	{
	case uiODApplMgr::ActType::Imp: seisserv.importWavelets();	break;
	case uiODApplMgr::ActType::Exp: seisserv.exportWavelets();	break;
	default:		seisserv.manageWavelets();	break;
	}
    break;
    case uiODApplMgr::ObjType::MDef:
	if ( at == uiODApplMgr::ActType::Imp )
	{
	    if ( !impmutedlg_ )
	    {
		impmutedlg_ = new PreStack::uiImportMute( par_ );
		impmutedlg_->setModal( false );
	    }

	    impmutedlg_->show();
	}
	else if ( at == uiODApplMgr::ActType::Exp )
	{
	    if ( !expmutedlg_ )
	    {
		expmutedlg_ = new PreStack::uiExportMute( par_ );
		expmutedlg_->setModal( false );
	    }

	    expmutedlg_->show();
	}
    break;
    case uiODApplMgr::ObjType::Vel:
	if ( at == uiODApplMgr::ActType::Imp)
	{
	    if ( opt==0 )
	    {
		if ( !impvelfunc3d_ )
		    impvelfunc3d_ = new Vel::uiImportVelFunc( par_, false );

		impvelfunc3d_->show();
	    }
	    if ( opt==1 )
	    {
		if ( !impvelfunc2d_ )
		    impvelfunc2d_ = new Vel::uiImportVelFunc( par_, true );

		impvelfunc2d_->show();
	    }
	}
    break;
    case uiODApplMgr::ObjType::Strat:
	StratTWin().popUp();
    break;
    case uiODApplMgr::ObjType::PDF:
	if ( at == uiODApplMgr::ActType::Imp )
	{
	    if ( !imppdfdlg_ )
		imppdfdlg_ = new uiImpRokDocPDF( par_ );

	    imppdfdlg_->show();
	}
	else if ( at == uiODApplMgr::ActType::Exp )
	{
	    if ( !exppdfdlg_ )
		exppdfdlg_ = new uiExpRokDocPDF( par_ );

	    exppdfdlg_->show();
	}
	else if ( at == uiODApplMgr::ActType::Man )
	{
	    delete manpdfdlg_;
	    manpdfdlg_ = new uiProbDenFuncMan( par_ );
	    manpdfdlg_->go();
	}
    break;
    case uiODApplMgr::ObjType::Geom:
	if ( at == uiODApplMgr::ActType::Man )
	{
	    delete man2dgeomdlg_;
	    man2dgeomdlg_ = new ui2DGeomManageDlg( par_ );
	    man2dgeomdlg_->go();
	}
	else if ( at == uiODApplMgr::ActType::Exp )
	{
	    if ( !exp2dgeomdlg_ )
		exp2dgeomdlg_ = new uiExp2DGeom( par_ );

	    exp2dgeomdlg_->show();
	}
	else if ( at == uiODApplMgr::ActType::Imp )
	{
	    if ( opt==0 )
	    {
		if ( !imp2dgeomdlg_ )
		{
		    imp2dgeomdlg_ = new uiImp2DGeom( par_ );
		    imp2dgeomdlg_->setModal( false );
		}

		imp2dgeomdlg_->show();
	    }
	}
    break;
    case uiODApplMgr::ObjType::PVDS:
	if ( at == uiODApplMgr::ActType::Imp )
	{
	    if ( !impcrossplotdlg_ )
		impcrossplotdlg_ = new uiImpPVDS( par_ );

	    impcrossplotdlg_->show();
	}
	else if ( at == uiODApplMgr::ActType::Exp )
	{
	    if ( !expcrossplotdlg_ )
		expcrossplotdlg_ = new uiExportDataPointSet( par_ );

	    expcrossplotdlg_->show();
	}
	else if ( at == uiODApplMgr::ActType::Man )
	{
	    delete mandpsdlg_;
	    mandpsdlg_ = new uiDataPointSetMan( par_ );
	    mandpsdlg_->show();
	}
    break;
    case uiODApplMgr::ObjType::Body:
	if ( at == uiODApplMgr::ActType::Man )
	    emserv.manageBodies();
    break;
    case uiODApplMgr::ObjType::Props:
	if ( at == uiODApplMgr::ActType::Man )
	{
	    delete manpropsdlg_;
	    manpropsdlg_ = new uiManPROPS( par_ );
	    manpropsdlg_->setModal( false );
	    manpropsdlg_->show();
	}
    break;
    case uiODApplMgr::ObjType::Sess:
	if ( at == uiODApplMgr::ActType::Man )
	{
	    delete mansessiondlg_;
	    mansessiondlg_ = new uiSessionMan( par_ );
	    mansessiondlg_->show();
	}
    break;
    case uiODApplMgr::ObjType::NLA:
	    pErrMsg("NLA event occurred");
    break;
    case uiODApplMgr::ObjType::ColTab:
	if ( at == uiODApplMgr::ActType::Man )
	{
	    ColTab::Sequence ctseq( "" );
	    uiColorTableMan dlg( par_, ctseq, true );
	    dlg.go();
	}
	else if ( at == uiODApplMgr::ActType::Imp )
	{
	    uiColTabImport dlg( par_ );
	    dlg.go();
	}
	else if ( at == uiODApplMgr::ActType::Exp )
	{
	    uiColTabExport dlg( par_ );
	    dlg.go();
	}
    break;
    case uiODApplMgr::ObjType::RanL:
	if ( at == uiODApplMgr::ActType::Man )
	{
	    delete manrldlg_;
	    manrldlg_ = new uiRandomLineMan( par_ );
	    manrldlg_->show();
	}
    break;
    case uiODApplMgr::ObjType::Shape:
    break;
    }
}


void uiODApplMgrDispatcher::manPreLoad( int iot )
{
    const uiODApplMgr::ObjType ot = (uiODApplMgr::ObjType)iot;
    switch ( ot )
    {
	case uiODApplMgr::ObjType::Seis:
	    am_.seisServer()->managePreLoad();
	break;
	case uiODApplMgr::ObjType::Hor:
	    am_.EMServer()->managePreLoad();
	break;
	default:
	break;
    }
}


void uiODApplMgrDispatcher::posConversion()
{
    if ( !convposdlg_ )
    {
	convposdlg_ = new uiConvertPos( par_, SI(), false );
	convposdlg_->windowClosed.notify(
				mCB(this,uiODApplMgrDispatcher,posDlgClose) );
	convposdlg_->setDeleteOnClose( true );
    }
    convposdlg_->show();
}


void uiODApplMgrDispatcher::posDlgClose( CallBacker* )
{
    convposdlg_ = nullptr;
}


void uiODApplMgrDispatcher::openXPlot()
{
    IOObjContext ctxt = PosVecDataSetTranslatorGroup::ioContext();
    ctxt.forread_ = true;
    ctxt.setName( "Cross-plot Data" );
    uiIOObjSelDlg seldlg( par_, ctxt );
    seldlg.setHelpKey( mODHelpKey(mOpenCossplotHelpID) );

    while ( seldlg.go() && seldlg.ioObj() )
    {
	MouseCursorManager::setOverride( MouseCursor::Wait );

	PosVecDataSet pvds;
	uiString errmsg;
	bool rv = pvds.getFrom(seldlg.ioObj()->fullUserExpr(true),errmsg);
	MouseCursorManager::restoreOverride();

	if ( !rv )
	{
	    uiMSG().error( errmsg );
	}
	else if ( pvds.data().isEmpty() )
	{
	    uiMSG().error(uiDataPointSetMan::sSelDataSetEmpty());
	}
	else
	{
	    RefMan<DataPointSet> newdps = new DataPointSet( pvds, false );
	    newdps->setName( seldlg.ioObj()->name() );
	    DPM(DataPackMgr::PointID()).add( newdps );
	    auto* uidps = new uiDataPointSet( ODMainWin(), *newdps,
			    uiDataPointSet::Setup(tr("Cross-plot Data: %1")
						    .arg(newdps->name())),
				ODMainWin()->applMgr().visDPSDispMgr() );
	    uidps->go();
	    uidpsset_ += uidps;
	    return;
	}
    }
}


class uiUpdateInfoDlg : public uiDialog
{ mODTextTranslationClass(uiUpdateInfoDlg);
public:
		uiUpdateInfoDlg(uiParent*,uiString&);

protected:
    bool	acceptOK(CallBacker*) override;
    uiCheckBox* relnotesbut_;
};


uiUpdateInfoDlg::uiUpdateInfoDlg( uiParent* p, uiString& infomsg )
    : uiDialog(p,Setup(tr("Information"),infomsg,"mNoHelpID"))
{
    setCancelText( uiString::empty() );
    relnotesbut_ = new uiCheckBox( this, tr("Show release notes") );
    relnotesbut_->setChecked( true );
}


bool uiUpdateInfoDlg::acceptOK( CallBacker* )
{
    if ( relnotesbut_->isChecked() )
	uiODApplMgr::showReleaseNotes( true );

    return true;
}


void uiODApplMgrDispatcher::startInstMgr()
{
    startInstMgr( ODInst::ActionType::Standard );
}


void uiODApplMgrDispatcher::startInstMgr( ODInst::ActionType typ )
{
    uiString msg;
    if ( __iswin__ )
	msg = tr("Please close OpendTect application and all other "
		      "OpendTect processes before proceeding for"
		      " installation/update");
    else
	msg = tr("If you make changes to the application,\nplease "
		      "restart OpendTect for the changes to take effect.");

    if ( typ == ODInst::ActionType::Manage || typ == ODInst::ActionType::Update)
    {
	uiUpdateInfoDlg dlg( par_, msg );
	dlg.go();
    }

    ODInst::startInstManagement( typ );
}


void uiODApplMgrDispatcher::setAutoUpdatePol()
{
    const ODInst::AutoInstType curait = ODInst::getAutoInstType();
    BufferStringSet options, alloptions;
    alloptions = ODInst::autoInstTypeUserMsgs();
    options.add( alloptions.get( (int)ODInst::AutoInstType::InformOnly) );
    options.add( alloptions.get( (int)ODInst::AutoInstType::NoAuto) );

    uiGetChoice dlg( par_, options,
			tr("Select policy for auto-update"), true,
		       mODHelpKey(mODApplMgrDispatchersetAutoUpdatePolHelpID));

    const int idx = options.indexOf( alloptions.get((int)curait) );
    dlg.setDefaultChoice( idx < 0 ? 0 : idx );
    if ( !dlg.go() )
	return;

    ODInst::AutoInstType newait = (ODInst::AutoInstType)
				alloptions.indexOf( options.get(dlg.choice()));
    if ( newait != curait )
	ODInst::setAutoInstType( newait );

    if ( newait == ODInst::AutoInstType::InformOnly )
	am_.updateCaption();
}


#define mPreStackBatchdlg(dlgobj) \
	if ( !dlgobj ) \
	    dlgobj = new PreStack::uiBatchProcSetup( par_, gs ); \
	dlgobj->show(); \

void uiODApplMgrDispatcher::processPreStack( bool is2d )
{
    const OD::GeomSystem gs = is2d ? OD::Geom2D : OD::Geom3D;
    if ( is2d )
    {
	if ( OD::InDebugMode() )
	{
	    mPreStackBatchdlg( batchprocps2ddlg_ )
	}
	else
	{
	    uiMSG().message( tr("Coming soon") );
	    return;
	}
    }
    else
    {
	if ( !batchprocps3ddlg_ )
	    batchprocps3ddlg_ = new PreStack::uiBatchProcSetup( par_, gs );

	batchprocps3ddlg_->show();
    }
}


void uiODApplMgrDispatcher::genAngleMuteFunction()
{ PreStack::uiAngleMuteComputer dlg( par_ ); dlg.go(); }
void uiODApplMgrDispatcher::bayesClass( bool is2d )
{ new uiSeisBayesClass( ODMainWin(), is2d ); }
void uiODApplMgrDispatcher::startBatchJob()
{ uiStartBatchJobDialog dlg( par_ ); dlg.go(); }
void uiODApplMgrDispatcher::batchProgs()
{ uiBatchProgLaunch dlg( par_ ); dlg.go(); }
void uiODApplMgrDispatcher::pluginMan()
{ uiPluginMan dlg( par_ ); dlg.go(); }
void uiODApplMgrDispatcher::manageShortcuts()
{ uiShortcutsDlg dlg( par_, "ODScene" ); dlg.go(); }
void uiODApplMgrDispatcher::createCubeFromWells()
{ am_.wellAttribServer()->createLogCube( MultiID::udf() ); }

void uiODApplMgrDispatcher::process2D3D( int opt )
{
    if ( opt==0 )
	am_.EMAttribServer()->create2DGrid( nullptr );
    else if ( opt==1 )
    {
	uiSeis2DFrom3D dlg( par_ );
	dlg.go();
    }
    else if ( opt==2 )
    {
	uiSeis2DTo3D dlg( par_ );
	dlg.go();
    }
    else if ( opt==3 )
    {
	uiString str = uiStrings::phrCreate(tr("3D cube from 2D DataSet"));
	uiSeis2DTo3DInterPol dlg( par_, str );
	dlg.go();
    }
}


void uiODApplMgrDispatcher::setupBatchHosts()
{
    OS::MachineCommand mc(
		FilePath(GetExecPlfDir(),
			 ODInst::sKeyODBatchHostsExecNm()).fullPath());
    const OS::CommandExecPars pars( OS::RunInBG );
    mc.execute(pars);
}
