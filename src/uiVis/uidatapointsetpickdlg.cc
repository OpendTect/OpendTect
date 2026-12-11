/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uidatapointsetpickdlg.h"

#include "uiarray2dinterpol.h"
#include "uidatapointsetman.h"
#include "uiimppvds.h"
#include "uiioobjseldlg.h"
#include "uigeninput.h"
#include "uigeninputdlg.h"
#include "uigroup.h"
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
#include "bufstringset.h"
#include "arrayndalgo.h"
#include "arrayndimpl.h"
#include "bidvsetarrayadapter.h"
#include "callback.h"
#include "ctxtioobj.h"
#include "datacoldef.h"
#include "datapointset.h"
#include "emhorizon3d.h"
#include "emioobjinfo.h"
#include "emmanager.h"
#include "emsurfaceauxdata.h"
#include "flatview.h"
#include "ioman.h"
#include "math2.h"
#include "pickset.h"
#include "posvecdataset.h"
#include "posvecdatasettr.h"
#include "survinfo.h"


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
    tb_->addButton( "new", tr("Empty table"),
		    mCB(this,uiDataPointSetPickDlg,clearCB) );
    tb_->addButton( "open", tr("Open DataPointSet"),
	mCB(this,uiDataPointSetPickDlg,openCB) );
    tb_->addButton( "import", uiStrings::phrImport(tr("Cross-plot Data")),
	mCB(this,uiDataPointSetPickDlg,importCB) );
    savebutid_ = tb_->addButton( "save", tr("Save DataPointSet"),
	mCB(this,uiDataPointSetPickDlg,saveCB) );
    tb_->addButton( "saveas", tr("Save DataPointSet As"),
	mCB(this,uiDataPointSetPickDlg,saveasCB) );

    table_ = new uiTable( this, uiTable::Setup(10,6), "Position table" );
    table_->setPrefWidth( 500 );
    const ZDomain::Info* zdom = vispartserv_->zDomainInfo( sceneid_ );
    uiStringSet lbls;
    lbls.add( uiStrings::sInline() ).add( uiStrings::sCrossline() )
	.add( uiStrings::sX().withSurvXYUnit() )
	.add( uiStrings::sY().withSurvXYUnit() )
	.add( zdom ? zdom->getLabel() : uiStrings::sZ() )
	.add( uiStrings::sValue() );
    table_->setColumnLabels( lbls );
    mAttachCB( table_->valueChanged, uiDataPointSetPickDlg::valChgCB );
    mAttachCB( table_->rowClicked, uiDataPointSetPickDlg::rowClickCB );

    valselfld_ = new uiGenInput( this, uiStrings::sValue(),
				 StringListInpSpec(BufferStringSet()) );
    valselfld_->setElemSzPol( uiObject::MedVar );
    valselfld_->setToolTip( tr("Attribute used as the Value column") );
    valselfld_->retainSizeWhenHidden( true );
    mAttachCB( valselfld_->valueChanged, uiDataPointSetPickDlg::valueSelCB );
    valselfld_->attach( leftAlignedBelow, table_ );

    dps_->dataSet().add( new DataColDef("Value") );
    initPickSet();
    updateButtons();

    mAttachCB( windowClosed, uiDataPointSetPickDlg::winCloseCB );
    mAttachCB( visBase::DM().selMan().selnotifier,
	       uiDataPointSetPickDlg::objSelCB );

    mAttachCB( postFinalize(), uiDataPointSetPickDlg::postFinalizeCB );
}


uiDataPointSetPickDlg::~uiDataPointSetPickDlg()
{
    detachAllNotifiers();
    delete imppvdsdlg_;
    if ( psd_ )
	cleanUp();
}


void uiDataPointSetPickDlg::postFinalizeCB( CallBacker* )
{
    doPostFinalize();
}


void uiDataPointSetPickDlg::doPostFinalize()
{
    valselfld_->display( false );
}


void uiDataPointSetPickDlg::winCloseCB( CallBacker* )
{
    cleanUp();
}


void uiDataPointSetPickDlg::objSelCB( CallBacker* cb )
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
    ps->disp3d().markerstyle_.color_ = OD::Color( 255, 0, 0 );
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

    if ( pickbut_ && pickbut_->isOn() )
	visBase::DM().selMan().select( psd_->id() );
    else
	visBase::DM().selMan().deSelect( psd_->id() );
}


void uiDataPointSetPickDlg::pickSetChanged()
{
}


void uiDataPointSetPickDlg::clearCB( CallBacker* )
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


void uiDataPointSetPickDlg::openCB( CallBacker* )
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


void uiDataPointSetPickDlg::importCB( CallBacker* )
{
    if ( !imppvdsdlg_ )
    {
	imppvdsdlg_ = new uiImpPVDS( this );
	mAttachCB( imppvdsdlg_->windowClosed,
		   uiDataPointSetPickDlg::importClosedCB );
    }

    imppvdsdlg_->show();
}


void uiDataPointSetPickDlg::importClosedCB( CallBacker* )
{
    if ( !imppvdsdlg_ || !imppvdsdlg_->accepted() )
	return;

    PtrMan<IOObj> ioobj = IOM().get( imppvdsdlg_->multiID() );
    if ( !ioobj )
	return;

    const uiString msg =
	tr("Load imported cross-plot data '%1' into the table?")
	.arg( ioobj->uiName() );
    if ( !uiMSG().askGoOn(msg,uiStrings::sYes(),uiStrings::sNo()) )
	return;

    loadDataSet( *ioobj );
}


bool uiDataPointSetPickDlg::loadDataSet( const IOObj& ioobj )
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
    return true;
}


void uiDataPointSetPickDlg::setValueChoice()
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


static bool posFromTableRow( const uiTable&, int row,
			     DataPointSet::Pos&, float& val, float zfac );

void uiDataPointSetPickDlg::valueSelCB( CallBacker* )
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
    syncDPSFromTable();
    if ( !dps_ )
	return;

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


void uiDataPointSetPickDlg::valChgCB( CallBacker* )
{
    if ( dpssyncposted_ || !dps_ )
	return;

    // Paste updates every cell before this event returns. Rebuild once after.
    dpssyncposted_ = true;
    if ( !CallBack::addToMainThread(
		mCB(this,uiDataPointSetPickDlg,syncDPSFromTableCB)) )
    {
	dpssyncposted_ = false;
	syncDPSFromTableCB( nullptr );
    }
}


void uiDataPointSetPickDlg::syncDPSFromTableCB( CallBacker* )
{
    dpssyncposted_ = false;
    if ( !dps_ || !table_ )
	return;

    syncDPSFromTable();
    changed_ = true;
    updateButtons();
}


void uiDataPointSetPickDlg::syncDPSFromTable()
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


void uiDataPointSetPickDlg::rowClickCB( CallBacker* cb )
{
//    mCBCapsuleUnpack(int,row,cb);
//    const DataPointSet::Pos pos( dps_->pos(row) );
//    TODO: Highlight this pick in 3D scene
}


void uiDataPointSetPickDlg::locChgCB( CallBacker* cb )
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


void uiDataPointSetPickDlg::pickCB( CallBacker* cb )
{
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
	pickSetChanged();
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
    pickSetChanged();
}


void uiDataPointSetPickDlg::updateTable()
{
    NotifyStopper ns( table_->valueChanged );
    table_->clearTable();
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
    , displayUpdated(this)
    , emdps_(new DataPointSet(false,true))
{
    setCaption( toUiString("Surface data picking") );

    auto* butgrp = new uiGroup( this, "Action buttons" );

    pickbut_ = new uiToolButton( butgrp, "seedpickmode", tr("Pick"),
				 mCB(this,uiEMDataPointSetPickDlg,pickModeCB) );
    pickbut_->setToggleButton( true );

    auto* settbut = new uiToolButton( butgrp, "settings",
				tr("Interpolation settings"),
				mCB(this,uiEMDataPointSetPickDlg,settCB) );
    settbut->attach( rightOf, pickbut_ );

    auto* interpolbut = new uiPushButton( butgrp, tr("Interpolate"), true );
    mAttachCB( interpolbut->activated, uiEMDataPointSetPickDlg::interpolateCB );
    interpolbut->attach( rightOf, settbut );

    savehorbut_ = new uiPushButton( butgrp, uiStrings::sSave(), "save", true );
    savehorbut_->setToolTip( tr("Save horizon data") );
    savehorbut_->setSensitive( false );
    mAttachCB( savehorbut_->activated, uiEMDataPointSetPickDlg::saveHorDataCB );
    savehorbut_->attach( rightOf, interpolbut );

    butgrp->attach( rightOf, valselfld_ );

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


void uiEMDataPointSetPickDlg::saveHorDataCB( CallBacker* )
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
    PtrMan<Task> saver = hor3d->auxdata.auxDataSaver( auxidx, overwrite );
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
