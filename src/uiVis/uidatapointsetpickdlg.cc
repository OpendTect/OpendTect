/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uidatapointsetpickdlg.h"

#include "uiarray2dinterpol.h"
#include "uidatapointsetman.h"
#include "uigeninput.h"
#include "uigeninputdlg.h"
#include "uigroup.h"
#include "uiimppvds.h"
#include "uiioobjsel.h"
#include "uiioobjseldlg.h"
#include "uimsg.h"
#include "uistrings.h"
#include "uitable.h"
#include "uitaskrunner.h"
#include "uitoolbar.h"
#include "uitoolbutton.h"
#include "uivispartserv.h"
#include "visdataman.h"
#include "visselman.h"

#include "array2dinterpol.h"
#include "arrayndalgo.h"
#include "arrayndimpl.h"
#include "bidvsetarrayadapter.h"
#include "bufstringset.h"
#include "callback.h"
#include "ctxtioobj.h"
#include "datacoldef.h"
#include "datapointset.h"
#include "emhorizon3d.h"
#include "emioobjinfo.h"
#include "emmanager.h"
#include "emsurfaceauxdata.h"
#include "executor.h"
#include "flatview.h"
#include "ioman.h"
#include "math2.h"
#include "pickset.h"
#include "posvecdataset.h"
#include "posvecdatasettr.h"
#include "ptrman.h"
#include "survinfo.h"
#include "typeset.h"


// Accept state cannot be added to uiImpPVDS without changing its layout.
class uiImpPVDSForPick : public uiImpPVDS
{
public:
uiImpPVDSForPick( uiParent* p, bool is2d=false )
    : uiImpPVDS(p,is2d)
{}

bool accepted() const			{ return accepted_; }
MultiID multiID() const			{ return outfld_->key( true ); }

protected:

bool rejectOK( CallBacker* cb ) override
{
    accepted_ = false;
    return uiImpPVDS::rejectOK( cb );
}

bool acceptOK( CallBacker* cb ) override
{
    accepted_ = false;
    const bool close = uiImpPVDS::acceptOK( cb );
    // Non-modal dialogs always finish as Rejected. Closing means import worked.
    accepted_ = close;
    return close;
}

    bool		accepted_		= false;
};


uiDataPointSetPickDlg::uiDataPointSetPickDlg( uiParent* p,
					      uiVisPartServer* vispartserv,
					      const SceneID& sceneid )
    : uiDialog(p,Setup(tr("DataPointSet picking"),
		       mODHelpKey(mDataPointSetPickDlgHelpID)).modal(false))
    , vispartserv_(vispartserv)
    , sceneid_(sceneid)
    , dps_(new DataPointSet(false,false))
    , picksetmgr_(Pick::SetMgr::getMgr("DPSPicks"))
{
    setCtrlStyle( CloseOnly );

    tb_ = new uiToolBar( this, "ToolBar" );
    pickbutid_ = tb_->addButton( "seedpickmode", uiString::emptyString(),
	mCB(this,uiDataPointSetPickDlg,pickModeCB), true );
    tb_->addButton( "open", tr("Open DataPointSet"),
	mCB(this,uiDataPointSetPickDlg,openCB) );
    savebutid_ = tb_->addButton( "save", tr("Save DataPointSet"),
	mCB(this,uiDataPointSetPickDlg,saveCB) );
    tb_->addButton( "saveas", tr("Save DataPointSet As"),
	mCB(this,uiDataPointSetPickDlg,saveasCB) );

    table_ = new uiTable( this, uiTable::Setup(10,6), "Position table" );
    table_->setPrefWidth( 500 );
    uiStringSet lbls;
    lbls.add( uiStrings::sInline() ).add( uiStrings::sCrossline() )
	.add( uiStrings::sX() ).add( uiStrings::sY() )
	.add( uiStrings::sZ() ).add( uiStrings::sValue() );
    table_->setColumnLabels( lbls );
    mAttachCB( table_->valueChanged, uiDataPointSetPickDlg::valChgCB );
    mAttachCB( table_->rowClicked, uiDataPointSetPickDlg::rowClickCB );

    dps_->dataSet().add( new DataColDef("Value") );
    initPickSet();
    updateButtons();

    mAttachCB( windowClosed, uiDataPointSetPickDlg::winCloseCB );
    mAttachCB( visBase::DM().selMan().selnotifier,
	       uiDataPointSetPickDlg::objSelCB );
}


uiDataPointSetPickDlg::~uiDataPointSetPickDlg()
{
    detachAllNotifiers();
    if ( psd_ )
	cleanUp();
}


void uiDataPointSetPickDlg::winCloseCB( CallBacker* )
{
    cleanUp();
}


void uiDataPointSetPickDlg::objSelCB( CallBacker* cb )
{
    mDynamicCastGet(uiDataPointSetPickDlgExt*,extdlg,this)
    if ( extdlg )
    {
	extdlg->objSelCB( cb );
	return;
    }

    mCBCapsuleUnpack(VisID,sel,cb);
    visBase::DataObject* dobj = visBase::DM().getObject( sel );
    if ( dobj == psd_.ptr() )
	return;

    tb_->turnOn( pickbutid_, false );
}


void uiDataPointSetPickDlg::cleanUp()
{
    table_->clearTable();
    dps_ = nullptr;

    RefMan<visSurvey::Scene> scene = vispartserv_->getScene( sceneid_ );
    if ( scene && psd_ )
    {
	const int objidx = scene->getFirstIdx( psd_->id() );
	scene->removeObject( objidx );
	psd_ = nullptr;
    }

    mDetachCB( picksetmgr_.locationChanged,
	       uiDataPointSetPickDlg::locChgCB );
    mDetachCB( picksetmgr_.setChanged, uiDataPointSetPickDlg::pickCB );
}


static MultiID getMultiID( const SceneID& sceneid )
{
    // Create dummy multiid, I don't want to save these picks
    return MultiID( 9999, sceneid.asInt() );
}


void uiDataPointSetPickDlg::initPickSet()
{
    psd_ = new visSurvey::PickSetDisplay();

    RefMan<Pick::Set> ps = new Pick::Set( "DPS picks" );
    ps->disp_.color_ = OD::Color( 255, 0, 0 );
    psd_->setSet( ps.ptr() );
    psd_->setSetMgr( &picksetmgr_ );
    picksetmgr_.set( getMultiID(sceneid_), ps.ptr() );
    mAttachCB( picksetmgr_.locationChanged,
	       uiDataPointSetPickDlg::locChgCB );
    mAttachCB( picksetmgr_.setChanged, uiDataPointSetPickDlg::pickCB );

    RefMan<visSurvey::Scene> scene = vispartserv_->getScene( sceneid_ );
    if ( scene )
	scene->addObject( psd_.ptr() );
}


void uiDataPointSetPickDlg::pickModeCB( CallBacker* )
{
    if ( !psd_ )
	return;

    if ( tb_->isOn(pickbutid_) )
	visBase::DM().selMan().select( psd_->id() );
    else
	visBase::DM().selMan().deSelect( psd_->id() );
}


void uiDataPointSetPickDlg::openCB( CallBacker* )
{
    CtxtIOObj ctio( PosVecDataSetTranslatorGroup::ioContext() );
    ctio.ctxt_.forread_ = true;
    uiIOObjSelDlg dlg( this, ctio );
    if ( !dlg.go() )
	return;

    const IOObj* ioobj = dlg.ioObj();
    if ( !ioobj )
	return;

    PosVecDataSet pvds;
    uiString errmsg;
    const bool rv = pvds.getFrom( ioobj->fullUserExpr(true), errmsg );
    if ( !rv )
    {
	uiMSG().error( errmsg );
	return;
    }

    if ( pvds.data().isEmpty() )
    {
	uiMSG().error(uiDataPointSetMan::sSelDataSetEmpty());
	return;
    }

    RefMan<Pick::Set> pickset = psd_ ? psd_->getSet() : nullptr;
    if ( !pickset )
	return;

    values_.erase();
    pickset->setEmpty();
    RefMan<DataPointSet> newdps = new DataPointSet( pvds, false );
    for ( int idx=0; idx<newdps->size(); idx++ )
    {
	const DataPointSet::Pos pos( newdps->pos(idx) );
	Pick::Location loc( pos.coord(), pos.z() );
	pickset->add( loc );
	values_ += newdps->value(0,idx);
    }

    if ( psd_ )
	psd_->redrawAll();

    updateDPS();
    updateTable();
    changed_ = false;
    updateButtons();

    setCaption( toUiString(ioobj->name()) );
}


void uiDataPointSetPickDlg::saveCB( CallBacker* )
{
    doSave( false );
}


void uiDataPointSetPickDlg::saveasCB( CallBacker* )
{
    doSave( true );
}


void uiDataPointSetPickDlg::doSave( bool saveas )
{
    CtxtIOObj ctio( PosVecDataSetTranslatorGroup::ioContext() );
    ctio.ctxt_.forread_ = false;
    uiIOObjSelDlg dlg( this, ctio );
    if ( !dlg.go() )
	return;

    const IOObj* ioobj = dlg.ioObj();
    if ( !ioobj )
	return;

    PosVecDataSet pvds;
    uiString errmsg;
    const bool rv = dps_->dataSet().putTo( ioobj->fullUserExpr(true),
					   errmsg, false );
    if ( !rv )
    {
	uiMSG().error( errmsg );
	return;
    }

    setCaption( toUiString(ioobj->name()) );
    changed_ = false;
    updateButtons();
}


void uiDataPointSetPickDlg::valChgCB( CallBacker* cb )
{
    mDynamicCastGet(uiDataPointSetPickDlgExt*,extdlg,this)
    if ( extdlg )
    {
	extdlg->valChgCB( cb );
	return;
    }

    const int col = table_->notifiedCell().col();
    if ( col < 5 )
	return;

    const int row = table_->notifiedCell().row();
    const float val = table_->getFValue(RowCol(row,5) );
    dps_->setValue( 0, row, val );
    dps_->dataChanged();

    ConstRefMan<Pick::Set> set = psd_ ? psd_->getSet() : nullptr;
    if ( !set )
	return;

    const DataPointSet::Pos pos( dps_->pos(row) );
    const Coord3 dpscrd( pos.coord(), pos.z() );
    double mindist = mUdf( double );
    int locidx = -1;
    for ( int idx=0; idx<set->size(); idx++ )
    {
	const double dst = dpscrd.distTo( set->getPos(idx) );
	if ( dst > mindist )
	    continue;

	mindist = dst;
	locidx = idx;
    }

    if ( values_.validIdx(locidx) )
	values_[locidx] = val;
}


void uiDataPointSetPickDlg::rowClickCB( CallBacker* cb )
{
//    mCBCapsuleUnpack(int,row,cb);
//    const DataPointSet::Pos pos( dps_->pos(row) );
//    TODO: Highlight this pick in 3D scene
}


void uiDataPointSetPickDlg::locChgCB( CallBacker* cb )
{
    mDynamicCastGet(uiDataPointSetPickDlgExt*,extdlg,this)
    if ( extdlg )
    {
	extdlg->locChgCB( cb );
	return;
    }

    mDynamicCastGet(Pick::SetMgr::ChangeData*,cd,cb)
    if ( !cd || !psd_ || (cd->set_ != psd_->getSet().ptr()) )
	return;

    if ( cd->ev_ == Pick::SetMgr::ChangeData::Added )
    {
	values_ += mUdf(float);
    }
    else if ( cd->ev_ == Pick::SetMgr::ChangeData::ToBeRemoved )
    {
	if ( values_.validIdx(cd->loc_) )
	    values_.removeSingle( cd->loc_ );
    }
    else if ( cd->ev_ == Pick::SetMgr::ChangeData::Changed )
    {
	//TODO: Change Data
    }

    pickCB( cb );
}


void uiDataPointSetPickDlg::pickCB( CallBacker* cb )
{
    mDynamicCastGet(uiDataPointSetPickDlgExt*,extdlg,this)
    if ( extdlg )
    {
	extdlg->pickCB( cb );
	return;
    }

    mDynamicCastGet(Pick::SetMgr::ChangeData*,cd,cb);
    if ( !cd || !cd->set_ )
	return;

    changed_ = true;
    updateDPS();
    updateTable();
    updateButtons();
}


void uiDataPointSetPickDlg::updateButtons()
{
    tb_->setSensitive( savebutid_, changed_ );
}


void uiDataPointSetPickDlg::updateDPS()
{
    dps_->clearData();
    ConstRefMan<Pick::Set> set = psd_ ? psd_->getSet() : nullptr;
    if ( !set )
    {
	dps_->dataChanged();
	return;
    }

    for ( int idx=0; idx<set->size(); idx++ )
    {
	DataPointSet::Pos pos;
	pos.set( set->getPos(idx) );
	DataPointSet::DataRow row( pos );
	row.data_ += values_[idx];
	dps_->addRow( row );
    }

    dps_->dataChanged();
}


void uiDataPointSetPickDlg::updateTable()
{
    NotifyStopper ns( table_->valueChanged );
    table_->clearTable();
    if ( table_->nrRows() < dps_->size() )
	table_->setNrRows( dps_->size() );

    for ( int idx=0; idx<dps_->size(); idx++ )
    {
	const DataPointSet::Pos pos( dps_->pos(idx) );
	table_->setValue( RowCol(idx,0), pos.lineNr() );
	table_->setValue( RowCol(idx,1), pos.trcNr() );
        table_->setValue( RowCol(idx,2), pos.coord().x_ );
        table_->setValue( RowCol(idx,3), pos.coord().y_ );
	table_->setValue( RowCol(idx,4), pos.z() );
	table_->setValue( RowCol(idx,5), dps_->value(0,idx) );
    }
}


bool uiDataPointSetPickDlg::acceptOK( CallBacker* )
{
    return true;
}



// uiEMDataPointSetPickDlg
uiEMDataPointSetPickDlg::uiEMDataPointSetPickDlg( uiParent* p,
						  uiVisPartServer* vispartserv,
						  const SceneID& sceneid,
						  const EM::ObjectID& emid )
    : uiDataPointSetPickDlg(p,vispartserv,sceneid)
    , readyForDisplay(this)
    , emdps_(new DataPointSet(false,true))
{
    setCaption( toUiString("Surface data picking") );

    auto* interpolbut = new uiPushButton( this, tr("Interpolate"), true );
    mAttachCB( interpolbut->activated, uiEMDataPointSetPickDlg::interpolateCB );
    interpolbut->attach( alignedBelow, table_ );

    auto* settbut = new uiToolButton( this, "settings",
				tr("Interpolation settings"),
				mCB(this,uiEMDataPointSetPickDlg,settCB) );
    settbut->attach( rightOf, interpolbut );

    emdps_->dataSet().add( new DataColDef("Section ID") );
    emdps_->dataSet().add( new DataColDef("AuxData") );

    emobj_ = EM::EMM().getObject( emid );
}


uiEMDataPointSetPickDlg::~uiEMDataPointSetPickDlg()
{
    detachAllNotifiers();
}


void uiEMDataPointSetPickDlg::cleanUp()
{
    uiDataPointSetPickDlg::cleanUp();
    emdps_ = nullptr;
    emobj_ = nullptr;
}


int uiEMDataPointSetPickDlg::addSurfaceData()
{
    emdps_->clearData();
    mDynamicCastGet(EM::Horizon3D*,hor3d,emobj_.ptr())
    if ( !hor3d )
	return -1;

    float auxvals[3];
    tks_ = hor3d->range();
    auxvals[1] = EM::SectionID::def().asInt();
    PtrMan<EM::EMObjectIterator> iterator = hor3d->createIterator();
    while ( true )
    {
	const EM::PosID pid = iterator->next();
	if ( !pid.isValid() )
	    break;

        auxvals[0] = (float) hor3d->getPos( pid ).z_;
	auxvals[2] = mUdf( float );
	auto bid = BinID::fromInt64( pid.subID() );
	emdps_->bivSet().add( bid, auxvals );
    }

    emdps_->dataChanged();
    return 1;
}


void uiEMDataPointSetPickDlg::interpolateCB( CallBacker* )
{
    if ( !interpol_ )
	settCB( nullptr );

    if ( !interpol_ )
	return;

    if ( dataidx_ < 0 )
	dataidx_ = addSurfaceData();
    if ( dataidx_ < 0 )
	return;

    int nrinl = tks_.nrInl();
    int nrcrl = tks_.nrCrl();
    Array2DImpl<float> arr( nrinl, nrcrl );
    arr.setAll( mUdf(float) );
    for ( int idx=0; idx<dps_->size(); idx++ )
    {
	DataPointSet::Pos pos = dps_->pos( idx );
	const int inlidx = tks_.inlIdx( pos.lineNr() );
	const int crlidx = tks_.crlIdx( pos.trcNr() );
	const float* vals = dps_->getValues( idx );
	arr.set( inlidx, crlidx, vals[0] );
    }

    uiTaskRunner uitr( this );
    if ( !interpol_->setArray(arr,&uitr) )
	return;

    if ( !uitr.execute(*interpol_) )
	return;

    BinIDValueSet& bivs = emdps_->bivSet();
    BIDValSetArrAdapter adapter( bivs, 2, tks_.step_ );
    Array2DCopier<float> copier( arr, tks_, tks_, adapter );
    copier.executeParallel( true );

    readyForDisplay.trigger();
}


void uiEMDataPointSetPickDlg::settCB( CallBacker* )
{
    uiSingleGroupDlg dlg( this,
		uiDialog::Setup(tr("Interpolate Horizon Data"),
				mODHelpKey(muiEMDataPointSetPickDlgHelpID)));
    auto* settings =
	new uiArray2DInterpolSel( &dlg, false, false, true, interpol_, false );
    settings->setDistanceUnit( SI().xyInFeet() ? tr("[ft]") : tr("[m]") );
    dlg.setGroup( settings );
    if ( !dlg.go() )
	return;

    delete interpol_;
    interpol_ = settings->getResult();
    if ( !interpol_ )
	return;

    interpol_->setFillType( Array2DInterpol::Full );
    interpol_->setRowStep( SI().inlDistance() * tks_.step_.inl() );
    interpol_->setColStep( SI().crlDistance() * tks_.step_.crl() );
}


static bool posFromTableRow( const uiTable& tbl, int row,
			     DataPointSet::Pos& pos, float& val, float zfac )
{
    const int inl = tbl.getIntValue( RowCol(row,0) );
    const int crl = tbl.getIntValue( RowCol(row,1) );
    const double x = tbl.getDValue( RowCol(row,2) );
    const double y = tbl.getDValue( RowCol(row,3) );
    val = tbl.getFValue( RowCol(row,5) );

    const bool hasic = !mIsUdf(inl) && !mIsUdf(crl);
    const bool hasxy = !mIsUdf(x) && !mIsUdf(y);
    if ( !hasic && !hasxy )
	return false;

    if ( hasic )
	pos.set( BinID(inl,crl) );
    else
	pos.set( Coord(x,y) );

    if ( hasic && hasxy )
    {
	const Coord bidcrd = pos.coord();
	pos.setBinIDOffsets( sCast(float,x-bidcrd.x_),
			     sCast(float,y-bidcrd.y_) );
    }

    const float z = tbl.getFValue( RowCol(row,4) );
    pos.z_ = mIsUdf(z) || mIsZero(zfac,mDefEpsF) ? z : z / zfac;
    return true;
}


static bool zChanged( float oldz, float newz )
{
    if ( mIsUdf(newz) )
	return false;
    if ( mIsUdf(oldz) )
	return true;

    const float scale = Math::Abs(oldz) + Math::Abs(newz) + 1.f;
    return Math::Abs(oldz-newz) > 1e-5f * scale;
}


static int matchingPick( const Pick::Set& set, const BoolTypeSet& used,
			 const DataPointSet::Pos& pos )
{
    const BinID tbid = pos.binID();
    const Coord tcrd = pos.coord();
    int locidx = -1;
    double mindistsq = 0.;
    for ( int idx=0; idx<set.size(); idx++ )
    {
	if ( used[idx] )
	    continue;

	const Coord3& pcrd = set.getPos( idx );
	if ( SI().transform(pcrd.coord()) != tbid )
	    continue;

	const double dx = tcrd.x_ - pcrd.x_;
	const double dy = tcrd.y_ - pcrd.y_;
	const double distsq = dx*dx + dy*dy;
	if ( locidx>=0 && distsq>mindistsq )
	    continue;

	mindistsq = distsq;
	locidx = idx;
    }

    return locidx;
}


static int findSrcRow( const DataPointSet& src, const DataPointSet::Pos& pos )
{
    const BinID bid = pos.binID();
    int rid = src.findFirst( bid );
    if ( rid < 0 )
	return -1;

    int bestrid = -1;
    double bestdist = 0.;
    const Coord want = pos.coord();
    for ( ; rid<src.size(); rid++ )
    {
	if ( src.binID(rid) != bid )
	    break;

	const Coord crd = src.coord( rid );
	const double dx = crd.x_ - want.x_;
	const double dy = crd.y_ - want.y_;
	double dist = dx*dx + dy*dy;
	const float sz = src.z( rid );
	const float pz = pos.z();
	if ( !mIsUdf(sz) && !mIsUdf(pz) )
	    dist += double(sz-pz) * double(sz-pz);

	if ( bestrid < 0 || dist < bestdist )
	{
	    bestdist = dist;
	    bestrid = rid;
	}
    }

    return bestrid;
}


// uiDataPointSetPickDlgExt

uiDataPointSetPickDlgExt::uiDataPointSetPickDlgExt( uiParent* p,
					uiVisPartServer* vispartserv,
					const SceneID& sceneid )
    : uiDataPointSetPickDlg(p,vispartserv,sceneid)
{
    tb_->removeAllActions();
    tb_->addButton( "new", tr("Empty table"),
		    mCB(this,uiDataPointSetPickDlgExt,clearCB) );
    tb_->addButton( "open", tr("Open DataPointSet"),
		    mCB(this,uiDataPointSetPickDlgExt,openCB) );
    tb_->addButton( "import", uiStrings::phrImport(tr("Cross-plot Data")),
		    mCB(this,uiDataPointSetPickDlgExt,importCB) );
    savebutid_ = tb_->addButton( "save", tr("Save DataPointSet"),
		    mCB(this,uiDataPointSetPickDlgExt,saveCB) );
    tb_->addButton( "saveas", tr("Save DataPointSet As"),
		    mCB(this,uiDataPointSetPickDlgExt,saveasCB) );

    const ZDomain::Info* zdom = vispartserv_->zDomainInfo( sceneid_ );
    uiStringSet lbls;
    lbls.add( uiStrings::sInline() ).add( uiStrings::sCrossline() )
	.add( uiStrings::sX().withSurvXYUnit() )
	.add( uiStrings::sY().withSurvXYUnit() )
	.add( zdom ? zdom->getLabel() : uiStrings::sZ() )
	.add( uiStrings::sValue() );
    table_->setColumnLabels( lbls );

    valselfld_ = new uiGenInput( this, uiStrings::sValue(),
				 StringListInpSpec(BufferStringSet()) );
    valselfld_->setElemSzPol( uiObject::MedVar );
    valselfld_->setToolTip( tr("Attribute used as the Value column") );
    valselfld_->retainSizeWhenHidden( true );
    mAttachCB( valselfld_->valueChanged, uiDataPointSetPickDlgExt::valueSelCB );
    valselfld_->attach( leftAlignedBelow, table_ );
    mAttachCB( postFinalize(), uiDataPointSetPickDlgExt::postFinalizeCB );

    updateButtons();
}


void uiDataPointSetPickDlgExt::postFinalizeCB( CallBacker* )
{
    doPostFinalize();
}


void uiDataPointSetPickDlgExt::doPostFinalize()
{
    valselfld_->display( false );
}


uiDataPointSetPickDlgExt::~uiDataPointSetPickDlgExt()
{
    detachAllNotifiers();
    delete imppvdsdlg_;
}


void uiDataPointSetPickDlgExt::cleanUp()
{
    uiDataPointSetPickDlg::cleanUp();
    srcdps_ = nullptr;
}


void uiDataPointSetPickDlgExt::objSelCB( CallBacker* cb )
{
    mCBCapsuleUnpack(VisID,sel,cb);
    visBase::DataObject* dobj = visBase::DM().getObject( sel );
    if ( dobj == psd_.ptr() )
	return;

    if ( pickbut_ && pickbut_->isOn() )
    {
	pickbut_->setOn( false );
	pickModeCB( nullptr );
    }
}


void uiDataPointSetPickDlgExt::pickModeCB( CallBacker* )
{
    if ( !psd_ )
	return;

    if ( pickbut_ && pickbut_->isOn() )
	visBase::DM().selMan().select( psd_->id() );
    else
	visBase::DM().selMan().deSelect( psd_->id() );
}


void uiDataPointSetPickDlgExt::pickSetChanged()
{
}


void uiDataPointSetPickDlgExt::clearCB( CallBacker* )
{
    NotifyStopper nstbl( table_->valueChanged );
    NotifyStopper nsloc( picksetmgr_.locationChanged );
    NotifyStopper nsset( picksetmgr_.setChanged );

    RefMan<Pick::Set> set = psd_ ? psd_->getSet() : nullptr;
    if ( set )
	set->setEmpty();

    values_.erase();
    if ( psd_ )
	psd_->redrawAll();

    if ( dps_ )
    {
	dps_->clearData();
	dps_->dataChanged();
    }

    table_->clearTable();
    table_->setNrRows( 10 );
    srcdps_ = nullptr;
    setValueChoice();
    changed_ = true;
    updateButtons();
    pickSetChanged();
}


void uiDataPointSetPickDlgExt::openCB( CallBacker* )
{
    CtxtIOObj ctio( PosVecDataSetTranslatorGroup::ioContext() );
    ctio.ctxt_.forread_ = true;
    uiIOObjSelDlg dlg( this, ctio );
    if ( dlg.go() != uiDialog::Accepted )
	return;

    const IOObj* ioobj = dlg.ioObj();
    if ( !ioobj )
	return;

    loadDataSet( *ioobj );
}


void uiDataPointSetPickDlgExt::importCB( CallBacker* )
{
    if ( !imppvdsdlg_ )
    {
	imppvdsdlg_ = new uiImpPVDSForPick( this );
	mAttachCB( imppvdsdlg_->windowClosed,
		   uiDataPointSetPickDlgExt::importClosedCB );
    }

    imppvdsdlg_->show();
}


void uiDataPointSetPickDlgExt::importClosedCB( CallBacker* )
{
    mDynamicCastGet(uiImpPVDSForPick*,impdlg,imppvdsdlg_)
    if ( !impdlg || !impdlg->accepted() )
	return;

    PtrMan<IOObj> ioobj = IOM().get( impdlg->multiID() );
    if ( !ioobj )
	return;

    const uiString msg =
	tr("Load imported cross-plot data '%1' into the table?")
	.arg( ioobj->uiName() );
    if ( !uiMSG().askGoOn(msg,uiStrings::sYes(),uiStrings::sNo()) )
	return;

    loadDataSet( *ioobj );
}


bool uiDataPointSetPickDlgExt::loadDataSet( const IOObj& ioobj )
{
    PosVecDataSet pvds;
    uiString errmsg;
    const bool rv = pvds.getFrom( ioobj.fullUserExpr(true), errmsg );
    if ( !rv )
    {
	uiMSG().error( errmsg );
	return false;
    }

    if ( pvds.data().isEmpty() )
    {
	uiMSG().error( uiDataPointSetMan::sSelDataSetEmpty() );
	return false;
    }

    RefMan<Pick::Set> pickset = psd_ ? psd_->getSet() : nullptr;
    if ( !pickset )
	return false;

    values_.erase();
    pickset->setEmpty();
    srcdps_ = new DataPointSet( pvds, false );
    setValueChoice();
    const int colid = valselfld_->getIntValue();
    for ( int idx=0; idx<srcdps_->size(); idx++ )
    {
	const DataPointSet::Pos pos( srcdps_->pos(idx) );
	Pick::Location loc( pos.coord(), pos.z() );
	pickset->add( loc );
	const float val = srcdps_->validColID(colid)
			    ? srcdps_->value(colid,idx) : mUdf(float);
	values_ += val;
    }

    if ( psd_ )
	psd_->redrawAll();

    updateDPS();
    updateTable();
    changed_ = false;
    updateButtons();
    setCaption( ioobj.uiName() );
    pickSetChanged();
    return true;
}


void uiDataPointSetPickDlgExt::setValueChoice()
{
    if ( !valselfld_ )
	return;

    BufferStringSet nms;
    const int nrcols = srcdps_ ? srcdps_->nrCols() : 0;
    for ( int idx=0; idx<nrcols; idx++ )
	nms.add( srcdps_->colName(idx) );

    const bool hasvals = !nms.isEmpty();
    if ( !hasvals )
	nms.add( "" );

    StringListInpSpec spec( nms );
    spec.setValue( 0 );
    NotifyStopper ns( valselfld_->valueChanged );
    valselfld_->newSpec( spec, 0 );
    valselfld_->display( hasvals && nms.size() > 1 );
}


void uiDataPointSetPickDlgExt::valueSelCB( CallBacker* )
{
    if ( !srcdps_ || !valselfld_ || !table_ )
	return;

    const int colid = valselfld_->getIntValue();
    if ( !srcdps_->validColID(colid) )
	return;

    NotifyStopper nstbl( table_->valueChanged );
    syncDPSFromTable();

    const ZDomain::Info* zdom = vispartserv_->zDomainInfo( sceneid_ );
    const float zfac = zdom ? sCast(float,zdom->userFactor()) : 1.f;

    int pickidx = 0;
    bool any = false;
    const int nrrows = table_->nrRows();
    for ( int row=0; row<nrrows; row++ )
    {
	DataPointSet::Pos pos;
	float val;
	if ( !posFromTableRow(*table_,row,pos,val,zfac) )
	    continue;

	if ( !values_.validIdx(pickidx) )
	    break;

	const int rid = findSrcRow( *srcdps_, pos );
	if ( rid >= 0 )
	{
	    const float newval = srcdps_->value( colid, rid );
	    values_[pickidx] = newval;
	    table_->setValue( RowCol(row,5), newval );
	    any = true;
	}

	pickidx++;
    }

    if ( !any )
	return;

    updateDPS();
    changed_ = true;
    updateButtons();
    pickSetChanged();
}


void uiDataPointSetPickDlgExt::saveCB( CallBacker* )
{
    syncDPSFromTable();
    if ( !dps_ )
	return;

    doSave( false );
}


void uiDataPointSetPickDlgExt::saveasCB( CallBacker* )
{
    syncDPSFromTable();
    if ( !dps_ )
	return;

    doSave( true );
}


void uiDataPointSetPickDlgExt::valChgCB( CallBacker* )
{
    if ( dpssyncposted_ || !dps_ )
	return;

    // Paste updates every cell before this event returns. Rebuild once after.
    dpssyncposted_ = true;
    if ( !CallBack::addToMainThread(
		mCB(this,uiDataPointSetPickDlgExt,syncDPSFromTableCB)) )
    {
	dpssyncposted_ = false;
	syncDPSFromTableCB( nullptr );
    }
}


void uiDataPointSetPickDlgExt::syncDPSFromTableCB( CallBacker* )
{
    dpssyncposted_ = false;
    if ( !dps_ || !table_ )
	return;

    syncDPSFromTable();
    changed_ = true;
    updateButtons();
}


void uiDataPointSetPickDlgExt::syncDPSFromTable()
{
    if ( !dps_ || !table_ )
	return;

    const ZDomain::Info* zdom = vispartserv_->zDomainInfo( sceneid_ );
    const float zfac = zdom ? sCast(float,zdom->userFactor()) : 1.f;

    TypeSet<DataPointSet::Pos> poss;
    TypeSet<float> vals;
    const int nrrows = table_->nrRows();
    for ( int row=0; row<nrrows; row++ )
    {
	DataPointSet::Pos pos;
	float val;
	if ( !posFromTableRow(*table_,row,pos,val,zfac) )
	    continue;

	poss += pos;
	vals += val;
    }

    RefMan<Pick::Set> set = psd_ ? psd_->getSet() : nullptr;
    if ( set )
    {
	NotifyStopper nsloc( picksetmgr_.locationChanged );
	NotifyStopper nsset( picksetmgr_.setChanged );

	BoolTypeSet used( set->size(), false );
	TypeSet<Pick::Location> locs;
	for ( int idx=0; idx<poss.size(); idx++ )
	{
	    const int locidx = matchingPick( *set, used, poss[idx] );
	    if ( locidx >= 0 )
	    {
		used[locidx] = true;
		Pick::Location loc = set->get( locidx );
		if ( zChanged(loc.z(),poss[idx].z()) )
		    loc.setZ( poss[idx].z() );
		locs += loc;
	    }
	    else
	    {
		const double z = mIsUdf(poss[idx].z()) ? mUdf(double)
						       : poss[idx].z();
		Pick::Location loc( poss[idx].coord(), z );
		loc.setBinID( poss[idx].binID(), false );
		locs += loc;
	    }
	}

	set->setEmpty();
	for ( int idx=0; idx<locs.size(); idx++ )
	    set->add( locs[idx] );

	values_ = vals;
	if ( psd_ )
	    psd_->redrawAll();
    }

    dps_->clearData();
    for ( int idx=0; idx<poss.size(); idx++ )
    {
	DataPointSet::DataRow dr( poss[idx] );
	dr.data_ += vals[idx];
	dps_->addRow( dr );
    }

    dps_->dataChanged();
    pickSetChanged();
}


void uiDataPointSetPickDlgExt::locChgCB( CallBacker* cb )
{
    mDynamicCastGet(Pick::SetMgr::ChangeData*,cd,cb)
    if ( !cd || !psd_ || (cd->set_ != psd_->getSet().ptr()) )
	return;

    if ( cd->ev_ == Pick::SetMgr::ChangeData::Added )
    {
	values_ += mUdf(float);
    }
    else if ( cd->ev_ == Pick::SetMgr::ChangeData::ToBeRemoved )
    {
	if ( values_.validIdx(cd->loc_) )
	    values_.removeSingle( cd->loc_ );
    }
    else if ( cd->ev_ == Pick::SetMgr::ChangeData::Changed )
    {
	//TODO: Change Data
    }

    pickCB( cb );
}


void uiDataPointSetPickDlgExt::pickCB( CallBacker* cb )
{
    mDynamicCastGet(Pick::SetMgr::ChangeData*,cd,cb);
    if ( !cd || !cd->set_ )
	return;

    changed_ = true;
    updateDPS();
    updateTable();
    updateButtons();
    pickSetChanged();
}


void uiDataPointSetPickDlgExt::updateTable()
{
    NotifyStopper ns( table_->valueChanged );
    table_->clearTable();
    if ( !dps_ )
	return;

    if ( table_->nrRows() < dps_->size() )
	table_->setNrRows( dps_->size() );

    const ZDomain::Info* zdom = vispartserv_->zDomainInfo( sceneid_ );
    const float zfac = zdom ? sCast(float,zdom->userFactor()) : 1.f;
    const int xydec = SI().nrXYDecimals();
    const int zdec = FlatView::Viewer::nrDec( zdom ? *zdom
						   : SI().zDomainInfo() );
    for ( int idx=0; idx<dps_->size(); idx++ )
    {
	const DataPointSet::Pos pos( dps_->pos(idx) );
	const float z = pos.z();
	table_->setValue( RowCol(idx,0), pos.lineNr() );
	table_->setValue( RowCol(idx,1), pos.trcNr() );
	table_->setValue( RowCol(idx,2), pos.coord().x_, 0, 'f', xydec );
	table_->setValue( RowCol(idx,3), pos.coord().y_, 0, 'f', xydec );
	table_->setValue( RowCol(idx,4), mIsUdf(z) ? z : z*zfac,
			  0, 'f', zdec );
	table_->setValue( RowCol(idx,5), dps_->value(0,idx) );
    }
}


// uiEMDataPointSetPickDlgExt

uiEMDataPointSetPickDlgExt::uiEMDataPointSetPickDlgExt( uiParent* p,
						uiVisPartServer* vispartserv,
						const SceneID& sceneid,
						const EM::ObjectID& emid )
    : uiDataPointSetPickDlgExt(p,vispartserv,sceneid)
    , readyForDisplay(this)
    , displayUpdated(this)
    , emdps_(new DataPointSet(false,true))
{
    setCaption( toUiString("Surface data picking") );

    auto* butgrp = new uiGroup( this, "Action buttons" );

    pickbut_ = new uiToolButton( butgrp, "seedpickmode", tr("Pick"),
			mCB(this,uiEMDataPointSetPickDlgExt,pickModeCB) );
    pickbut_->setToggleButton( true );

    auto* settbut = new uiToolButton( butgrp, "settings",
				tr("Interpolation settings"),
				mCB(this,uiEMDataPointSetPickDlgExt,settCB) );
    settbut->attach( rightOf, pickbut_ );

    auto* interpolbut = new uiPushButton( butgrp, tr("Interpolate"), true );
    mAttachCB( interpolbut->activated,
	       uiEMDataPointSetPickDlgExt::interpolateCB );
    interpolbut->attach( rightOf, settbut );

    savehorbut_ = new uiPushButton( butgrp, uiStrings::sSave(), "save", true );
    savehorbut_->setToolTip( tr("Save horizon data") );
    savehorbut_->setSensitive( false );
    mAttachCB( savehorbut_->activated,
	       uiEMDataPointSetPickDlgExt::saveHorDataCB );
    savehorbut_->attach( rightOf, interpolbut );

    butgrp->attach( rightOf, valselfld_ );

    emdps_->dataSet().add( new DataColDef("Section ID") );
    emdps_->dataSet().add( new DataColDef("AuxData") );

    emobj_ = EM::EMM().getObject( emid );
}


uiEMDataPointSetPickDlgExt::~uiEMDataPointSetPickDlgExt()
{
    detachAllNotifiers();
}


void uiEMDataPointSetPickDlgExt::cleanUp()
{
    uiDataPointSetPickDlgExt::cleanUp();
    emdps_ = nullptr;
    emobj_ = nullptr;
}


int uiEMDataPointSetPickDlgExt::addSurfaceData()
{
    emdps_->clearData();
    mDynamicCastGet(EM::Horizon3D*,hor3d,emobj_.ptr())
    if ( !hor3d )
	return -1;

    float auxvals[3];
    tks_ = hor3d->range();
    auxvals[1] = EM::SectionID::def().asInt();
    PtrMan<EM::EMObjectIterator> iterator = hor3d->createIterator();
    while ( true )
    {
	const EM::PosID pid = iterator->next();
	if ( !pid.isValid() )
	    break;

	auxvals[0] = (float) hor3d->getPos( pid ).z_;
	auxvals[2] = mUdf( float );
	auto bid = BinID::fromInt64( pid.subID() );
	emdps_->bivSet().add( bid, auxvals );
    }

    emdps_->dataChanged();
    return 1;
}


void uiEMDataPointSetPickDlgExt::interpolateCB( CallBacker* )
{
    if ( !interpol_ )
	settCB( nullptr );

    if ( !interpol_ || !dps_ )
	return;

    syncDPSFromTable();
    if ( dps_->isEmpty() )
    {
	uiMSG().error( tr("The table has no positions to interpolate") );
	return;
    }

    if ( dataidx_ < 0 )
	dataidx_ = addSurfaceData();
    if ( dataidx_ < 0 )
	return;

    const int nrinl = tks_.nrInl();
    const int nrcrl = tks_.nrCrl();
    Array2DImpl<float> arr( nrinl, nrcrl );
    arr.setAll( mUdf(float) );
    int nrinside = 0;
    int nrpts = 0;
    for ( int idx=0; idx<dps_->size(); idx++ )
    {
	const DataPointSet::Pos pos = dps_->pos( idx );
	const int inlidx = tks_.inlIdx( pos.lineNr() );
	const int crlidx = tks_.crlIdx( pos.trcNr() );
	if ( inlidx<0 || inlidx>=nrinl || crlidx<0 || crlidx>=nrcrl )
	    continue;

	nrinside++;
	const float* vals = dps_->getValues( idx );
	if ( !vals || mIsUdf(vals[0]) )
	    continue;

	arr.set( inlidx, crlidx, vals[0] );
	nrpts++;
    }

    if ( nrpts == 0 )
    {
	uiMSG().error( nrinside
		? tr("The table positions have no values to interpolate")
		: tr("None of the table positions are on the horizon") );
	return;
    }

    uiTaskRunner uitr( this );
    if ( !interpol_->setArray(arr,&uitr) || !uitr.execute(*interpol_) )
	return;

    BinIDValueSet& bivs = emdps_->bivSet();
    BIDValSetArrAdapter adapter( bivs, 2, tks_.step_ );
    Array2DCopier<float> copier( arr, tks_, tks_, adapter );
    copier.executeParallel( true );

    if ( emdps_ && emdps_->validColID(1) )
    {
	if ( srcdps_ && valselfld_ )
	{
	    const int colid = valselfld_->getIntValue();
	    emdps_->colDef(1).name_ = srcdps_->validColID(colid)
				       ? srcdps_->colName(colid) : "Value";
	}
	else
	    emdps_->colDef(1).name_ = "Value";
    }

    savehorbut_->setSensitive( true );
    readyForDisplay.trigger();
}


void uiEMDataPointSetPickDlgExt::saveHorDataCB( CallBacker* )
{
    if ( !emdps_ || emdps_->isEmpty() || !emdps_->validColID(1) )
    {
	uiMSG().error( tr("Interpolate the horizon data before saving") );
	return;
    }

    mDynamicCastGet(EM::Horizon3D*,hor3d,emobj_.ptr())
    if ( !hor3d )
	return;

    const char* defnm = emdps_->colName( 1 );
    uiGenInputDlg namedlg( this, tr("Save Horizon Data"),
			   uiStrings::sAttribute(),
			   new StringInpSpec(defnm) );
    if ( !namedlg.go() )
	return;

    const BufferString attrnm = namedlg.text();
    if ( attrnm.isEmpty() )
    {
	uiMSG().error( uiStrings::phrEnter(uiStrings::sAttribute()) );
	return;
    }

    EM::IOObjInfo eminfo( hor3d->multiID() );
    BufferStringSet attrnms;
    eminfo.getAttribNames( attrnms );
    const bool overwrite = attrnms.isPresent( attrnm.buf() );
    if ( overwrite )
    {
	uiString msg = tr("This surface already has an attribute called:\n%1"
			  "\nDo you wish to overwrite this data?").arg(attrnm);
	if ( !uiMSG().askOverwrite(msg) )
	    return;
    }

    const TrcKeySampling tks = hor3d->range();
    const int nrinl = tks.nrInl();
    const int nrcrl = tks.nrCrl();
    if ( nrinl<1 || nrcrl<1 )
	return;

    Array2DImpl<float> arr( nrinl, nrcrl );
    arr.setAll( mUdf(float) );
    for ( int idx=0; idx<emdps_->size(); idx++ )
    {
	const BinID bid = emdps_->binID( idx );
	const int inlidx = tks.inlIdx( bid.inl() );
	const int crlidx = tks.crlIdx( bid.crl() );
	if ( inlidx<0 || inlidx>=nrinl || crlidx<0 || crlidx>=nrcrl )
	    continue;

	arr.set( inlidx, crlidx, emdps_->value(1,idx) );
    }

    const bool waschanged = hor3d->auxdata.isChanged( -1 );
    int auxidx = hor3d->auxdata.auxDataIndex( defnm );
    if ( auxidx < 0 )
	auxidx = hor3d->auxdata.auxDataIndex( attrnm.buf() );

    const bool renamed = auxidx>=0 && attrnm!=defnm;
    if ( auxidx < 0 )
	auxidx = hor3d->auxdata.addAuxData( attrnm.buf() );
    else if ( renamed )
	hor3d->auxdata.setAuxDataName( auxidx, attrnm.buf() );

    if ( auxidx < 0 )
    {
	uiMSG().error( tr("Cannot save horizon data") );
	return;
    }

    hor3d->auxdata.setArray2D( auxidx, arr, &tks );

    uiTaskRunner uitr( this );
    PtrMan<Executor> saver = hor3d->auxdata.auxDataSaver( auxidx, overwrite );
    if ( !saver || !uitr.execute(*saver) )
    {
	if ( renamed )
	    hor3d->auxdata.setAuxDataName( auxidx, defnm );

	const uiString errmsg = hor3d->errMsg();
	uiMSG().error( errmsg.isEmpty()
		? tr("Cannot save horizon data") : errmsg );
	return;
    }

    if ( !waschanged )
	hor3d->auxdata.resetChangedFlag();

    if ( renamed )
	prevattrnm_ = defnm;

    emdps_->colDef(1).name_ = attrnm;
    if ( renamed )
	displayUpdated.trigger();
}


void uiEMDataPointSetPickDlgExt::settCB( CallBacker* )
{
    uiSingleGroupDlg dlg( this,
		uiDialog::Setup(tr("Interpolate Horizon Data"),
				mODHelpKey(muiEMDataPointSetPickDlgHelpID)));
    auto* settings =
	new uiArray2DInterpolSel( &dlg, false, false, true, interpol_, false );
    settings->setDistanceUnit( SI().xyInFeet() ? tr("[ft]") : tr("[m]") );
    dlg.setGroup( settings );
    if ( !dlg.go() )
	return;

    delete interpol_;
    interpol_ = settings->getResult();
    if ( !interpol_ )
	return;

    interpol_->setFillType( Array2DInterpol::Full );
    interpol_->setRowStep( SI().inlDistance() * tks_.step_.inl() );
    interpol_->setColStep( SI().crlDistance() * tks_.step_.crl() );
}
