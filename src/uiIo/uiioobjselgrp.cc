/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiioobjselgrp.h"
#include "uiioobjinserter.h"
#include "uiioobjselwritetransl.h"

#include "ascstream.h"
#include "atomic.h"
#include "callback.h"
#include "od_istream.h"
#include "od_ostream.h"
#include "ctxtioobj.h"
#include "ioobj.h"
#include "filepath.h"
#include "keystrs.h"
#include "filesystemwatcher.h"
#include "globexpr.h"
#include "iodir.h"
#include "ioobjselectiontransl.h"
#include "iodirentry.h"
#include "ioman.h"
#include "iopar.h"
#include "settings.h"
#include "separstr.h"
#include "survinfo.h"
#include "thread.h"
#include "timefun.h"

#include "uiioobjseldlg.h"
#include "uicombobox.h"
#include "uigeninput.h"
#include "uiioobjmanip.h"
#include "uilabel.h"
#include "uilistbox.h"
#include "uilistboxchoiceio.h"
#include "uimsg.h"
#include "uistringtableviewgrp.h"
#include "uistrings.h"
#include "uitoolbutton.h"

#include "stringtablemodel.h"
#include "hiddenparam.h"

class EntryTableSource : public CallBacker
{
public:
EntryTableSource( EntryDataSet& ds )
    : dataset_(ds)
    , stringTableChanged(this)
{}

void fillStringTable( StringTableContents& contents ) const
{ dataset_.fillStringTable( contents ); }

    Notifier<EntryTableSource> stringTableChanged;
    EntryDataSet&		dataset_;
};

struct EntryDataExtra
{
    BufferString		modat_;
    BufferString		usernm_;
};

struct IOObjSelTable
{
    EntryTableSource*				source_ = nullptr;
    StringTableModel<EntryTableSource>* model_ = nullptr;
    uiStringTableViewGrp*			view_ = nullptr;
};

static HiddenParam<EntryData,EntryDataExtra*> hp_entryextra_( nullptr );
static HiddenParam<EntryDataSet,TypeSet<MultiID>*> hp_badids_( nullptr );
static HiddenParam<uiIOObjSelGrp,IOObjSelTable*> hp_iotable_( nullptr );
class uiIOObjSelFill;
static HiddenParam<uiIOObjSelGrp,uiIOObjSelFill*> hp_fill_( nullptr );


static IOObjSelTable* ioTable( const uiIOObjSelGrp* grp )
{
    return hp_iotable_.getParam( const_cast<uiIOObjSelGrp*>(grp) );
}


static uiStringTableViewGrp* tableGrp( const uiIOObjSelGrp* grp )
{
    IOObjSelTable* tbl = ioTable( grp );
    return tbl ? tbl->view_ : nullptr;
}


static BufferString modAtString( od_int64 timems )
{
    if ( timems<0 || mIsUdf(timems) )
	return BufferString::empty();

    return Time::getDateTimeString( timems, nullptr );
}


class uiIOObjSelFill : public CallBacker
{
public:
			uiIOObjSelFill(uiIOObjSelGrp&);
			~uiIOObjSelFill();

    void		start();
    void		stop();

private:

    int			columnIndex(EntryDataSet::Column) const;
    int			interpreterColumn() const;
    int			dateModifiedColumn() const;
    bool		interpreterNamesUniform() const;
    bool		interpreterResolveNeeded() const;
    bool		backgroundFillNeeded() const;
    void		hideInterpreterIfUniform();
    void		fillCB(CallBacker*);
    void		applyFilledDatesCB(CallBacker*);
    void		applyResolvedUserNamesCB(CallBacker*);
    void		applyBackgroundFill(bool dates,bool names);

    uiIOObjSelGrp&		grp_;
    Threads::Thread*		thread_			= nullptr;
    TypeSet<MultiID>		ids_;
    BufferStringSet		resolved_;
    BufferStringSet		modats_;
    Threads::Atomic<int>	generation_;
    int				workergen_		= 0;
    bool			filldates_		= false;
    bool			resolveusers_		= false;
};

static HiddenParam<uiIOObjSelGrp,int> uiioobjselgrphidpolhpmgr_(0);


static const char* NoIconNm = "empty";
static const char* NotFoundIconNm = "abort.small";
static OD::Color sNotOKColor( 200, 200, 200 );
static const char* DefaultIconNm = "makedefault";

static bool requireIcon()
{
    mDefineStaticLocalObject(const bool, icsel,
	= Settings::common().isFalse("Ui.Icons.ObjSel"));
    return !icsel;
}


// EntryData
EntryData::EntryData( const MultiID& mid )
{
    mid_ = mid;
    hp_entryextra_.setParam( this, new EntryDataExtra );
}


EntryData::EntryData( const MultiID& mid, const char* objnm,
	    const char* dispnm, const char* icnnm, bool isdef )
{
    mid_ = mid;
    objnm_ = objnm;
    dispnm_ = dispnm;
    icnnm_ = icnnm;
    isdef_ = isdef;
    hp_entryextra_.setParam( this, new EntryDataExtra );
}


EntryData::~EntryData()
{
    hp_entryextra_.removeAndDeleteParam( this );
}


const char* EntryData::getModAt() const
{
    return hp_entryextra_.getParam( this )->modat_.buf();
}


const char* EntryData::getUserNm() const
{
    return hp_entryextra_.getParam( this )->usernm_.buf();
}


void EntryData::setFromIOObj( const IOObj& ioobj )
{
    EntryDataExtra* extra = hp_entryextra_.getParam( this );
    extra->modat_ = modAtString( ioobj.timeLastModified(false) );
    extra->usernm_ = ioobj.userName( nullptr, false );
}


void EntryData::setIconName( const char* iconnm )
{
    icnnm_ = iconnm;
}


void EntryData::setDisplayName( const char* dispnm )
{
    dispnm_ = dispnm;
}


void EntryData::setObjName( const char* objnm )
{
    objnm_ = objnm;
}


// EntryDataSet
EntryDataSet::EntryDataSet()
{
    hp_badids_.setParam( this, new TypeSet<MultiID> );
}


EntryDataSet::~EntryDataSet()
{
    hp_badids_.removeAndDeleteParam( this );
}


EntryDataSet& EntryDataSet::add( const MultiID& mid, bool isdef )
{
    if ( mid.isUdf() || livemids_.isPresent(mid) )
	return *this;

    PtrMan<IOObj> ioobj = IOM().get( mid );
    if ( !ioobj )
	return *this;

    const BufferString& nm = ioobj->name();
    BufferString icnnm = NoIconNm;
    if ( requireIcon() )
    {
	PtrMan<Translator> transl = ioobj->createTranslator();
	if ( transl )
	    icnnm = transl->iconName();
    }

    auto* data = new EntryData( mid, nm, nm, icnnm, isdef );
    data->setFromIOObj( *ioobj );
    *this += data;
    livemids_.add( mid );
    if ( isdef )
	defaultidxs_.add( this->size()-1 );

    return *this;
}


EntryDataSet& EntryDataSet::add( const MultiID& mid, const BufferString& objnm,
			const BufferString& dispnm, bool isdef )
{
    if ( mid.isUdf() || livemids_.isPresent(mid) )
	return *this;

    BufferString icnnm = NoIconNm;
    if ( requireIcon() )
    {
	PtrMan<IOObj> ioobj = IOM().get( mid );
	PtrMan<Translator> transl = ioobj ? ioobj->createTranslator() : nullptr;
	if ( transl )
	    icnnm = transl->iconName();
    }

    auto* data = new EntryData( mid, objnm, dispnm, icnnm, isdef );
    PtrMan<IOObj> namedobj = IOM().get( mid );
    if ( namedobj )
	data->setFromIOObj( *namedobj );

    *this += data;
    livemids_.add( mid );
    if ( isdef )
	defaultidxs_.add( this->size() - 1 );

    return *this;
}


void EntryDataSet::erase()
{
    ManagedObjectSet::erase();
    livemids_.setEmpty();
    defaultidxs_.setEmpty();
    if ( hp_badids_.hasParam(this) )
	hp_badids_.getParam( this )->setEmpty();
}


EntryDataSet& EntryDataSet::removeMID( const MultiID & mid )
{
    if ( mid.isUdf() )
	return *this;

    const int idx = livemids_.indexOf( mid );
    if ( !livemids_.validIdx(idx) )
	return *this;

    this->removeSingle( idx );
    livemids_.removeSingle( idx );
    TypeSet<MultiID>* badids = hp_badids_.hasParam(this)
				? hp_badids_.getParam( this ) : nullptr;
    if ( badids )
    {
	const int badidx = badids->indexOf( mid );
	if ( badidx >= 0 )
	    badids->removeSingle( badidx );
    }

    return *this;
}


void EntryDataSet::setIsBad( const MultiID& mid, bool yn )
{
    TypeSet<MultiID>* badids = hp_badids_.getParam( this );
    const int idx = badids->indexOf( mid );
    if ( yn )
    {
	if ( idx < 0 )
	    *badids += mid;
    }
    else if ( idx >= 0 )
	badids->removeSingle( idx );
}


bool EntryDataSet::isBad( const MultiID& mid ) const
{
    return hp_badids_.getParam( this )->isPresent( mid );
}


void EntryDataSet::setNames( const BufferStringSet& nms )
{
    erase();
    for ( int idx=0; idx<nms.size(); idx++ )
    {
	const BufferString& nm = nms.get( idx );
	*this += new EntryData( MultiID::udf(), nm, nm, NoIconNm, false );
	livemids_ += MultiID::udf();
    }
}


mDefineEnumUtils(EntryDataSet,Column,"Object selector column")
{
    "Name",
    "DateModified",
    "Interpreter",
    nullptr
};


template <>
void EnumDefImpl<EntryDataSet::Column>::init()
{
    uistrings_ += uiStrings::sName();
    uistrings_ += tr( "Date Modified" );
    uistrings_ += tr( "Interpreter" );
}


static TableModel::CellType ioObjSelColumnType( EntryDataSet::Column col )
{
    return col == EntryDataSet::Column::DateModified ? TableModel::DateTime
					     : TableModel::Text;
}


static const char* ioObjSelColumnValue( const EntryData& ed,
					EntryDataSet::Column col )
{
    switch ( col )
    {
	case EntryDataSet::Column::Name:		return ed.getDispNm();
	case EntryDataSet::Column::DateModified:	return ed.getModAt();
	case EntryDataSet::Column::Interpreter:		return ed.getUserNm();
    }

    return nullptr;
}


using IOObjSelColumnsFn = void(*)(BufferStringSet&);
static IOObjSelColumnsFn ioobjselcolumnsfn_ = nullptr;

extern "C" { mGlobal(uiIo) void SetIOObjSelColumnsFn(IOObjSelColumnsFn); }
mExternC(uiIo) void SetIOObjSelColumnsFn( IOObjSelColumnsFn fn )
{
    ioobjselcolumnsfn_ = fn;
}


void EntryDataSet::fillStringTable( StringTableContents& contents ) const
{
    BufferStringSet keys;
    if ( ioobjselcolumnsfn_ )
	(*ioobjselcolumnsfn_)( keys );

    TypeSet<EntryDataSet::Column> cols;
    for ( int idx=0; idx<keys.size(); idx++ )
    {
	EntryDataSet::Column col;
	if ( parseEnum(keys.get(idx).buf(),col) )
	    cols += col;
    }

    if ( cols.isEmpty() )
	cols += EntryDataSet::Column::Name;

    for ( const auto& col : cols )
    {
	contents.columns_.add( ::toString(ColumnDef().toUiString(col)) );
	contents.types_ += ioObjSelColumnType( col );
    }

    for ( const EntryData* ed : *this )
    {
	auto* cells = new BufferStringSet;
	for ( const auto& col : cols )
	    cells->add( ioObjSelColumnValue(*ed,col) );

	contents.rows_.add( cells );

	BufferString icnnm;
	if ( requireIcon() )
	{
	    if ( isBad(ed->getMID()) )
		icnnm = NotFoundIconNm;
	    else
	    {
		icnnm = ed->getIcnNm();
		if ( icnnm.isEmpty() )
		    icnnm = NoIconNm;
	    }
	}

	BufferString secondaryicn;
	BufferString tooltip;
	if ( ed->isDef() )
	{
	    secondaryicn = DefaultIconNm;
	    uiString deftt = tr( "'%1' is default object" );
	    deftt.arg( ed->getDispNm() );
	    tooltip = deftt.getString();
	}

	contents.icons_.add( icnnm );
	contents.secondaryicons_.add( secondaryicn );
	contents.tooltips_.add( tooltip );
	contents.rowcolors_ += isBad(ed->getMID()) ? sNotOKColor
						   : OD::Color::NoColor();
    }
}


EntryDataSet& EntryDataSet::updateMID( const MultiID& mid, EntryData* ed )
{
    if ( mid.isUdf() )
	return *this;

    const int idx = livemids_.indexOf( mid );
    if ( !livemids_.validIdx(idx) )
	return *this;

    if ( ed != getDataFor(mid) )
	this->replace( idx, ed );

    return *this;
}


const TypeSet<MultiID>& EntryDataSet::getIOObjIds() const
{
    return livemids_;
}


const TypeSet<int>& EntryDataSet::getDefaultIdxs( bool reread ) const
{
    if ( reread )
    {
	defaultidxs_.setEmpty();
	for ( int idx=0; idx<size(); idx++ )
	{
	    const auto* ed = get( idx );
	    if ( ed->isDef() )
		defaultidxs_.add( idx );
	}
    }

    return defaultidxs_;
}


BufferStringSet EntryDataSet::getIOObjNms() const
{
    BufferStringSet objnms;
    for ( const EntryData* ed : *this )
	objnms.add( ed->getObjNm() );

    return objnms;
}


BufferStringSet EntryDataSet::getDispNms() const
{
    BufferStringSet dispnms;
    for ( const EntryData* ed : *this )
	dispnms.add( ed->getDispNm( ));

    return dispnms;
}



BufferStringSet EntryDataSet::getIconNms() const
{
    BufferStringSet iconnms;
    for (const EntryData* ed : *this)
	iconnms.add( ed->getIcnNm() );

    return iconnms;
}

int EntryDataSet::indexOfMID( const MultiID& mid ) const
{
    return livemids_.indexOf( mid );
}


int EntryDataSet::indexOfNm( const BufferString& nm, bool isdispnm ) const
{
    const BufferStringSet& nms = isdispnm ? getDispNms() : getIOObjNms();
    return nms.indexOf( nm );
}


const EntryData* EntryDataSet::getDataFor( const MultiID& mid ) const
{
    const int idx = livemids_.indexOf( mid );
    if ( mid.isUdf() || idx < 0 )
	return nullptr;

    return this->get( idx );
}


EntryData* EntryDataSet::getDataFor(const MultiID& mid)
{
    int idx = livemids_.indexOf( mid );
    if ( mid.isUdf() || idx < 0 )
    {
	return nullptr;
    }

    return this->get( idx );
}


// uiIOObjSelGrpManipSubj
static const char* dGBToDispStorageStr()    { return "OpendTect";  }

class uiIOObjSelGrpManipSubj : public uiIOObjManipGroupSubj
{ mODTextTranslationClass(uiIOObjSelGrpManipSubj);
public:

uiIOObjSelGrpManipSubj( uiIOObjSelGrp* sg )
    : uiIOObjManipGroupSubj( sg->getTableGroup()
			    ? &sg->getTableGroup()->view() : nullptr )
    , selgrp_(sg)
{
    mAttachCB( selgrp_->selectionChanged, uiIOObjSelGrpManipSubj::selChg );
    mAttachCB( selgrp_->itemChosen, uiIOObjSelGrpManipSubj::selChg );
}


~uiIOObjSelGrpManipSubj()
{
    detachAllNotifiers();
}


MultiID currentID() const override
{
    return selgrp_->currentID();
}


void getChosenIDs( TypeSet<MultiID>& mids ) const override
{
    selgrp_->getChosen( mids );
}


void getChosenNames( BufferStringSet& nms ) const override
{
    selgrp_->getChosen( nms );
}


bool isEntryOK( const MultiID& id ) const override
{
    return selgrp_->isEntryOK( id );
}


const char* defExt() const override
{
    return selgrp_->ctio_.ctxt_.trgroup_->defExtension();
}

BufferStringSet names() const override
{
    return selgrp_->dataset_.getIOObjNms();
}

void chgsOccurred() override
{
    const MultiID curid = selgrp_->currentID();
    selgrp_->fullUpdate( -1 );
    selgrp_->setCurrent( curid );
}

void itemInitRead( const IOObj* obj ) override
{
    selgrp_->itemInitRead.trigger( obj );
}

void selChg( CallBacker* )
{
    if ( manipgrp_ )
	manipgrp_->selChg();
}

void launchLocate( const MultiID& key ) override
{
    selgrp_->launchLocate.trigger( key );
}

    uiIOObjSelGrp*	selgrp_;
    uiIOObjManipGroup*	manipgrp_ = nullptr;

}; // class uiIOObjSelGrpManipSubj



// uiIOObjSelGrp
#define muiIOObjSelGrpConstructorCommons \
      uiGroup(p) \
    , selectionChanged(this) \
    , itemChosen(this) \
    , newStatusMsg(this) \
    , listUpdated(this) \
    , zDomainChanged(this) \
    , itemAdded(this) \
    , itemRemoved(this) \
    , itemInitRead(this) \
    , itemChanged(this) \
    , launchLocate(this) \
    , ctio_(*new CtxtIOObj(c))


// Note: don't combine first and second constructor making the uiString default
// that will make things compile that shouldn't

uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const IOObjContext& c )
    : muiIOObjSelGrpConstructorCommons
{ init(); }
uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const IOObjContext& c,
			      const uiString& seltxt )
    : muiIOObjSelGrpConstructorCommons
{ init( seltxt ); }
uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const IOObjContext& c,
			      const uiIOObjSelGrp::Setup& su )
    : muiIOObjSelGrpConstructorCommons
    , setup_(su)
{ init(); }
uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const IOObjContext& c,
		      const uiString& seltxt, const uiIOObjSelGrp::Setup& su )
    : muiIOObjSelGrpConstructorCommons
    , setup_(su)
{ init( seltxt ); }
uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const CtxtIOObj& c )
    : muiIOObjSelGrpConstructorCommons
{ init(); }
uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const CtxtIOObj& c,
			      const uiString& seltxt )
    : muiIOObjSelGrpConstructorCommons
{ init( seltxt ); }
uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const CtxtIOObj& c,
			      const uiIOObjSelGrp::Setup& su )
    : muiIOObjSelGrpConstructorCommons
    , setup_(su)
{ init(); }
uiIOObjSelGrp::uiIOObjSelGrp( uiParent* p, const CtxtIOObj& c,
		      const uiString& seltxt, const uiIOObjSelGrp::Setup& su )
    : muiIOObjSelGrpConstructorCommons
    , setup_(su)
{ init( seltxt ); }


void uiIOObjSelGrp::init( const uiString& seltxt )
{
    uiioobjselgrphidpolhpmgr_.setParam( this,
					(int) OD::HiddenPolicy::HideHidden );
    hp_iotable_.setParam( this, new IOObjSelTable );
    hp_fill_.setParam( this, new uiIOObjSelFill(*this) );
    ctio_.ctxt_.fillTrGroup();
    if ( !ctio_.ctxt_.forread_ )
	setup_.choicemode( OD::ChooseOnlyOne );

    IOM().to( ctio_.ctxt_.getSelKey() );
    mkTopFlds( seltxt );
    if ( !ctio_.ctxt_.forread_ )
	mkWriteFlds();
    if ( ctio_.ctxt_.maydooper_ )
	mkManipulators();

    initFSWatcher();
    setHAlignObj( topgrp_ );
    mAttachCB( preFinalize(), uiIOObjSelGrp::preInitGrpCB );
    mAttachCB( postFinalize(), uiIOObjSelGrp::initGrpCB );
}


void uiIOObjSelGrp::initFSWatcher()
{
    delete fswatcher_;
    fswatcher_ = new FileSystemWatcher;
    const FilePath fp( IOM().curDirName(), ".omf" );
    fswatcher_->addFile( fp.fullPath() );
    mAttachCB( fswatcher_->fileChanged, uiIOObjSelGrp::omfChgCB );
}


void uiIOObjSelGrp::omfChgCB( CallBacker* )
{
    if ( grpobj_->visible() )
    {
	TypeSet<MultiID> chosenmids;
	getChosen( chosenmids );
	fullUpdate( -1 );
	setChosen( chosenmids );
	/* FileSystemWatcher stops watching omf file after the first change.
	   Here is an excerpt from QFileSystemWatcher's documentation:
	    "QFileSystemWatcher stops monitoring files once they have been
	     renamed or removed from disk"
	   Everytime .omf is updated, it creates a new file that the current
	   FileSystemWatcher is not watching.*/
	initFSWatcher();
    }
}


uiObject* uiIOObjSelGrp::getFilterFieldAttachObj()
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    return tbl ? tbl->filterField().attachObj() : nullptr;
}


uiTableView* uiIOObjSelGrp::getTableField()
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    return tbl ? &tbl->view() : nullptr;
}


uiStringTableViewGrp* uiIOObjSelGrp::getTableGroup()
{
    return tableGrp( this );
}


void uiIOObjSelGrp::mkTopFlds( const uiString& seltxt )
{
    topgrp_ = new uiGroup( this, "Top group" );

    uiListBox::Setup su( setup_.choicemode_ );
    listfld_ = new uiListBox( topgrp_, su, "Objects list" );
    listfld_->display( false, true );
    filtfld_ = nullptr;
    lbchoiceio_ = nullptr;

    IOObjSelTable* tbl = ioTable( this );
    tbl->source_ = new EntryTableSource( dataset_ );
    tbl->model_ = new StringTableModel<EntryTableSource>;
    tbl->model_->hideUniformIcons( true );
    tbl->model_->setBaseData( tbl->source_ );
    tbl->model_->setRowCheckable( isMultiChoice() );

    uiStringTableViewGrp::Setup tsu;
    tsu.sorting_ = true;
    tsu.hideuniformcolumns_ = true;
    tsu.showverticalheader_ = false;
    tsu.multiselection_ = isMultiChoice();
    tsu.checkboxes_ = isMultiChoice();
    tsu.choicemode_ = setup_.choicemode_;
    tsu.compactrows_ = true;
    tbl->view_ = new uiStringTableViewGrp( topgrp_, tbl->model_, tsu,
					   "Objects" );
    tbl->view_->view().setPrefHeightInChar( 8 );
    tbl->view_->setStretch( 2, 2 );
    if ( isMultiChoice() )
	tbl->view_->offerReadWriteSelection(
			    mCB(this, uiIOObjSelGrp, readChoiceDone),
			    mCB(this, uiIOObjSelGrp, writeChoiceReq) );

    if ( !seltxt.isEmpty() )
    {
	auto* sellbl = new uiLabel( &tbl->view_->filterGroup(), seltxt );
	sellbl->attach( leftOf, &tbl->view_->view() );
    }

    uiLabeledComboBox* lastuilcb = nullptr;
    const FileMultiString withctxtfilters( setup_.withctxtfilter_ );
    for ( int ifilt=0; ifilt<withctxtfilters.size(); ifilt++ )
    {
	const bool noall = withctxtfilters[ifilt] == ZDomain::sKeyNoAll();
	const BufferString withctxtfilter = noall ? ZDomain::sKey() :
					(const char*) withctxtfilters[ifilt];
	if ( withctxtfilter.isEmpty() )
	    continue;

	const bool iszdomain = withctxtfilter == ZDomain::sKey();
	const bool istype = withctxtfilter == sKey::Type();
	const bool istransl = !iszdomain && !istype;
	const uiString lblstr( iszdomain
			? tr("Z Domain")
			: (istype ? uiStrings::sType()
			      : uiStrings::phrJoinStrings(uiStrings::sFile(),
							  uiStrings::sType())));
	const IODir iodir( ctio_.ctxt_.getSelKey() );
	const IODirEntryList entrylist( iodir, ctio_.ctxt_ );
	BufferStringSet valstrs = entrylist.getValuesFor( withctxtfilter );
	const int idx = valstrs.indexOf( mDGBKey );
	if ( idx > -1 )
	    valstrs.get(idx).set( dGBToDispStorageStr() );
	//This is strictly for display purpose without changing the key
	if ( valstrs.size()>1 )
	{
	    FileMultiString fms( withctxtfilter.str() );
	    BufferString filterval;
	    if ( istransl )
		filterval = ctio_.ctxt_.toselect_.allowtransls_;
	    else
		filterval = ctio_.ctxt_.toselect_.require_.find(withctxtfilter);

	    if ( !filterval.isEmpty() )
		fms.add( filterval.str() );

	    valstrs.sort();
	    auto* firstline = new BufferString( sKey::All() );
	    if ( !noall )
		valstrs.insertAt( firstline, 0 );

	    auto* ctxtfiltfld = new uiLabeledComboBox( topgrp_, valstrs,
						       lblstr, fms.str() );
	    uiComboBox* box = ctxtfiltfld->box();
	    box->setHSzPol( uiObject::SmallVar );
	    if ( noall )
		box->setCurrentItem( SI().zDomain().key() );

	    if ( lastuilcb )
		ctxtfiltfld->attach( rightOf, lastuilcb );
	    else if ( tbl->view_ )
		tbl->view_->attach( alignedBelow, ctxtfiltfld );

	    lastuilcb = ctxtfiltfld;
	    ctxtfiltfld_ = box;

	    if ( istransl )
		mAttachCB( box->selectionChanged,
			   uiIOObjSelGrp::ctxtFileTypeChgCB );
	    else if ( iszdomain )
	    {
		mAttachCB( box->selectionChanged,
			   uiIOObjSelGrp::ctxtZDomainChgCB );
		ctxtZDomainChgCB( box );
	    }
	    else
		mAttachCB( box->selectionChanged,
		       uiIOObjSelGrp::ctxtTypeChgCB );
	}
    }

    if ( tbl->view_ )
	topgrp_->setHAlignObj( tbl->view_ );
}


void uiIOObjSelGrp::mkWriteFlds()
{
    auto* wrgrp = new uiGroup( this, "Write group" );
    wrtrselfld_ = nullptr;
    if ( setup_.withwriteopts_ )
    {
	wrtrselfld_ = new uiIOObjSelWriteTranslator( wrgrp, ctio_,
						setup_.trsnotallwed_, true );
	mAttachCB( wrtrselfld_->suggestedNameAvailble,
						    uiIOObjSelGrp::nameAvCB );
    }

    nmfld_ = new uiGenInput( wrgrp, uiStrings::sName() );
    nmfld_->setDefaultTextValidator();
    nmfld_->setElemSzPol( uiObject::SmallMax );
    nmfld_->setStretch( 2, 0 );
    mAttachCB( nmfld_->valueChanged, uiIOObjSelGrp::newOutputNameCB );
    if ( wrtrselfld_ && !wrtrselfld_->isEmpty() )
	nmfld_->attach( alignedBelow, wrtrselfld_ );

    wrgrp->setHAlignObj( nmfld_ );
    wrgrp->attach( alignedBelow, topgrp_ );

    const StringPair ctionm( ctio_.name() );
    const BufferString& nm = ctionm.first();
    if ( !nm.isEmpty() )
    {
	nmfld_->setText( nm );
	const int listidx = dataset_.indexOfNm( nm, false );
	if ( listidx >= 0 )
	    setCurrent( listidx );
    }
}


void uiIOObjSelGrp::mkManipulators()
{
    manipgrpsubj_ = new uiIOObjSelGrpManipSubj( this );
    manipgrpsubj_->manipgrp_ = new uiIOObjManipGroup( *manipgrpsubj_,
						     setup_.allowreloc_,
						     setup_.allowremove_ );
    if ( setup_.allowsetdefault_ )
    {
	mkdefbut_ = manipgrpsubj_->manipgrp_->addButton(
	    "makedefault", uiStrings::phrSetAs(uiStrings::sDefault()),
	    mCB(this,uiIOObjSelGrp,makeDefaultCB) );
    }

    if ( !setup_.withinserters_ || uiIOObjInserter::allDisabled() )
	return;

    if ( !ctio_.ctxt_.forread_ ||
	 !uiIOObjInserter::isPresent(*ctio_.ctxt_.trgroup_) )
	return;

    const BufferStringSet nms;
    uiButton* but = uiIOObjInserter::createInsertButton( topgrp_, ctio_,
							inserters_, nms );
    for ( auto* inserter : inserters_ )
	mAttachCB( inserter->objInserterd, uiIOObjSelGrp::objInserted );

    if ( but && tableGrp(this) )
	but->attach( centeredLeftOf, tableGrp(this) );
}


uiIOObjSelGrp::~uiIOObjSelGrp()
{
    detachAllNotifiers();
    if ( hp_fill_.hasParam(this) )
    {
	uiIOObjSelFill* fill = hp_fill_.getParam( this );
	if ( fill )
	    fill->stop();

	hp_fill_.removeAndDeleteParam( this );
    }

    deepErase( inserters_ );
    if ( manipgrpsubj_ )
	delete manipgrpsubj_->manipgrp_;

    delete manipgrpsubj_;
    delete ctio_.ioobj_;
    delete &ctio_;
    delete lbchoiceio_;
    delete fswatcher_;
    IOObjSelTable* tbl = ioTable( this );
    if ( tbl )
    {
	if ( tbl->view_ )
	    tbl->view_->view().setModel( nullptr );

	delete tbl->model_;
	delete tbl->source_;
	hp_iotable_.removeAndDeleteParam( this );
    }
    uiioobjselgrphidpolhpmgr_.removeParam( this );
}


OD::HiddenPolicy uiIOObjSelGrp::hiddenPolicy() const
{
    return (OD::HiddenPolicy) uiioobjselgrphidpolhpmgr_.getParam( this );
}


void uiIOObjSelGrp::setHiddenPolicy( OD::HiddenPolicy policy )
{
    uiioobjselgrphidpolhpmgr_.setParam( this, (int) policy );
}


bool uiIOObjSelGrp::isEmpty() const
{
    return size() == 0;
}


int uiIOObjSelGrp::size() const
{
    return dataset_.size();
}


int uiIOObjSelGrp::currentItem() const
{
    return tableCurrentItem();
}


int uiIOObjSelGrp::nrChosen() const
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    return tbl ? tbl->nrChosen() : 0;
}


bool uiIOObjSelGrp::isChosen( int idx ) const
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    return tbl && tbl->isChosen( idx );
}


void uiIOObjSelGrp::setChosen( int idx, bool yn )
{
    if ( uiStringTableViewGrp* tbl = tableGrp(this) )
	tbl->setChosen( idx, yn );
    else if ( yn && !isMultiChoice() )
	setCurrent( idx );

    syncListFromTable();
}


void uiIOObjSelGrp::chooseAll( bool yn )
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    if ( tbl && tbl->hasCheckBoxes() )
    {
	TypeSet<int> rows;
	if ( yn )
	{
	    for ( int idx=0; idx<dataset_.size(); idx++ )
		rows += idx;
	}

	tbl->setCheckedRows( rows );
    }

    syncListFromTable();
}


MultiID uiIOObjSelGrp::currentID() const
{
    const int selidx = currentItem();
    if ( selidx < 0 || !dataset_.validIdx(selidx) )
	return MultiID::udf();

    const EntryData* ed = dataset_.get( selidx );
    return ed ? ed->getMID() : MultiID::udf();
}


MultiID uiIOObjSelGrp::chosenID( int objnr ) const
{
    const TypeSet<MultiID>& mids = getIOObjIds();
    for ( int idx=0; idx<size(); idx++ )
    {
	if ( isChosen(idx) )
	    objnr--;

	if ( objnr < 0 )
	    return mids.validIdx(idx) ? mids[idx] : MultiID::udf();
    }

    BufferString msg( "Should not reach. objnr=" );
    msg += objnr; msg += " nrChosen()="; msg += nrChosen();
    pErrMsg( msg );
    return MultiID::udf();
}


void uiIOObjSelGrp::getChosen( TypeSet<MultiID>& mids ) const
{
    mids.setEmpty();
    const int nrchosen = nrChosen();
    for ( int idx=0; idx<nrchosen; idx++ )
	mids += chosenID( idx );
}


void uiIOObjSelGrp::getChosen( BufferStringSet& nms ) const
{
    nms.setEmpty();
    const BufferStringSet& objnms = dataset_.getIOObjNms();
    const int nrobjs = objnms.size();
    if ( nrobjs != size() )
    {
	pErrMsg("Should not happen");
	return;
    }

    for ( int idx=0; idx<size(); idx++ )
    {
	if ( isChosen(idx) )
	    nms.add( objnms.get( idx ) );
    }
}


void uiIOObjSelGrp::setCurrent( int curidx )
{
    const int sz = dataset_.size();
    if ( curidx >= sz )
	curidx = sz - 1;

    if ( uiStringTableViewGrp* tbl = tableGrp(this) )
	tbl->setSelectedRow( curidx );

    syncListFromTable();
    selectionChanged.trigger();
}


void uiIOObjSelGrp::setIsBad( int idx )
{
    if ( !dataset_.validIdx(idx) )
	return;

    dataset_.setIsBad( dataset_.get(idx)->getMID(), true );
    syncTable();
    if ( listfld_ && listfld_->validIdx(idx) )
	listfld_->setIcon( idx, "abort" );
}


void uiIOObjSelGrp::setIsOK( int idx )
{
    if ( !dataset_.validIdx(idx) )
	return;

    dataset_.setIsBad( dataset_.get(idx)->getMID(), false );
    syncTable();
    if ( listfld_ && listfld_->validIdx(idx) )
	listfld_->setDefaultColor( idx );
}


bool uiIOObjSelGrp::isEntryOK( const MultiID& mid ) const
{
    const int idx = dataset_.indexOfMID( mid );
    return idx >= 0 && !dataset_.isBad( mid );
}


void uiIOObjSelGrp::setCurrent( const MultiID& mid )
{
    const int idx = dataset_.indexOfMID( mid );
    if ( idx >= 0 )
	setCurrent( idx );
}


void uiIOObjSelGrp::setChosen( const TypeSet<MultiID>& mids )
{
    if ( mids.isEmpty() )
	return;

    TypeSet<int> rows;
    for ( int idx=0; idx<mids.size(); idx++ )
    {
	const int selidx = dataset_.indexOfMID( mids[idx] );
	if ( selidx >= 0 )
	    rows += selidx;
    }

    setCheckedOrSelected( rows );
    selChg( nullptr );
}


void uiIOObjSelGrp::setChosen( const BufferStringSet& nms )
{
    TypeSet<int> rows;
    for ( int idx=0; idx<nms.size(); idx++ )
    {
	const int selidx = indexOf( nms.get(idx).buf() );
	if ( selidx >= 0 )
	    rows += selidx;
    }

    setCheckedOrSelected( rows );
    selChg( nullptr );
}


void uiIOObjSelGrp::setItemNames( const BufferStringSet& nms )
{
    dataset_.setNames( nms );
    syncTable();
    fillList();
    syncListFromTable();
    if ( !nms.isEmpty() )
	setCurrent( 0 );
}


int uiIOObjSelGrp::indexOf( const char* nm ) const
{
    if ( !nm || !*nm )
	return -1;

    const BufferString str( nm );
    int idx = dataset_.indexOfNm( str, false );
    if ( idx < 0 )
	idx = dataset_.indexOfNm( str, true );

    return idx;
}


bool uiIOObjSelGrp::updateCtxtIOObj()
{
    const int curitm = currentItem();
    const int sz = size();
    const char* objtypenm = ctio_.ctxt_.objectTypeName();
    if ( ctio_.ctxt_.forread_ )
    {
	if ( isMultiChoice() )
	    return true;

	if ( curitm < 0 )
	{
	    ctio_.setObj( nullptr );
	    if ( sz > 0 )
		uiMSG().error(tr("Please select the %1 "
				 "or press Cancel").arg(objtypenm));
	    return false;
	}

	PtrMan<IOObj> ioobj = getIOObj( curitm );
	if ( !ioobj )
	{
	    uiMSG().error(tr("Internal error: "
			     "Cannot retrieve %1 details from data store")
			.arg(objtypenm));
	    // TODO: Check if setting to root is OK
	    IOM().toRoot();
	    fullUpdate( -1 );
	    return false;
	}
	ctio_.setObj( ioobj->clone() );
	return true;
    }

    // from here for write only
    StringPair nm( nmfld_->text() );
    const BufferString& seltxt = nm.first();
    const int itmidx = dataset_.indexOfNm( seltxt.buf(), false );
    if ( itmidx < 0 )
	return createEntry( seltxt );

    if ( itmidx != curitm )
	setCurrent( itmidx );

    PtrMan<IOObj> ioobj = getIOObj( itmidx );
    if ( ioobj )
    {
	if ( wrtrselfld_ && !wrtrselfld_->isEmpty()
	    && !wrtrselfld_->hasSelectedTranslator(*ioobj) )
	{
	    uiMSG().error( tr("Sorry, can not change the storage type."
			    "\nIf you are sure, please remove the existing "
			    "object first") );
	    return false;
	}

	if ( ioobj->implExists(true) )
	{
	    bool allok = true;
	    if ( ioobj->implReadOnly() )
	    {
		uiMSG().error(tr("Chosen %1 is read-only").arg(objtypenm));
		allok = false;
	    }
	    else if ( setup_.confirmoverwrite_ && !asked2overwrite_ )
		allok = uiMSG().askOverwrite(
		tr("Overwrite existing %1?").arg(objtypenm));

	    if ( !allok )
		{ asked2overwrite_ = false; return false; }

	    asked2overwrite_ = true;
	}
    }

    ctio_.setObj( ioobj.release() );

    if ( ctio_.ioobj_ && wrtrselfld_ && !wrtrselfld_->isEmpty() )
    {
	wrtrselfld_->updatePars( *ctio_.ioobj_ );
	IOM().commitChanges( *ctio_.ioobj_ );
    }

    return true;
}


void uiIOObjSelGrp::setDefTranslator( const Translator* trl )
{
    if ( trl && wrtrselfld_ )
	wrtrselfld_->setTranslator( trl );
}


void uiIOObjSelGrp::setContext( const IOObjContext& c )
{
    ctio_.ctxt_ = c;
    ctio_.setObj( nullptr );
    fullUpdate( -1 );
}


const IOObjContext& uiIOObjSelGrp::getContext() const
{
    return ctio_.ctxt_;
}


uiIOObjManipGroup* uiIOObjSelGrp::getManipGroup()
{
    return manipgrpsubj_ ? manipgrpsubj_->grp_ : nullptr;
}


void uiIOObjSelGrp::displayManipGroup( bool yn, bool shrink )
{
    if ( manipgrpsubj_ && manipgrpsubj_->grp_ )
	manipgrpsubj_->grp_->display( yn, shrink );
}


bool uiIOObjSelGrp::fillPar( IOPar& iop ) const
{
    if ( !const_cast<uiIOObjSelGrp*>(this)->updateCtxtIOObj() || !ctio_.ioobj_ )
	return false;

    if ( !isMultiChoice() )
	iop.set( sKey::ID(), ctio_.ioobj_->key() );
    else
    {
	TypeSet<MultiID> mids; getChosen( mids );
	iop.set( sKey::Size(), mids.size() );
	for ( int idx=0; idx<mids.size(); idx++ )
	    iop.set( IOPar::compKey(sKey::ID(),idx), mids[idx] );
    }

    return true;
}


void uiIOObjSelGrp::usePar( const IOPar& iop )
{
    if ( !isMultiChoice() )
    {
	MultiID mid;
	iop.get( sKey::ID(), mid );
	if ( mid.isUdf() )
	    return;

	const int selidx = dataset_.indexOfMID( mid );
	if ( selidx >= 0 )
	    setCurrent( selidx );
    }
    else
    {
	int nrids;
	iop.get( sKey::Size(), nrids );
	TypeSet<MultiID> mids;
	for ( int idx=0; idx<nrids; idx++ )
	{
	    MultiID mid;
	    if ( iop.get(IOPar::compKey(sKey::ID(),idx),mid) )
		mids += mid;
	}

	setChosen( mids );
    }
}


void uiIOObjSelGrp::fullUpdate( const MultiID& ky )
{
    int selidx = dataset_.indexOfMID( ky );
    fullUpdate( selidx );
    // Maybe a new one has been added
    if ( selidx < 0 )
    {
	selidx = dataset_.indexOfMID( ky );
	if ( selidx >= 0 )
	    setCurrent( selidx );
    }
}


void uiIOObjSelGrp::addEntry( const MultiID& mid )
{
    const int selidx = dataset_.indexOfMID( mid );
    if ( dataset_.validIdx(selidx) )
	return;

    PtrMan<IOObj> ioobj = IOM().get( mid );
    if ( !ioobj )
	return;

    const bool isdef = setup_.allowsetdefault_ ? IOObj::isSurveyDefault(mid)
					       : false;
    dataset_.add( mid, isdef );
    addEntryToListBox( mid );
    itemAdded.trigger( mid );
    if ( finalized() && hp_fill_.hasParam(this) )
    {
	uiIOObjSelFill* fill = hp_fill_.getParam( this );
	if ( fill )
	    fill->start();
    }
}


void uiIOObjSelGrp::removeEntry( const MultiID& mid )
{
    dataset_.removeMID( mid );
    fillListBox();
    setCurrent( 0 );
    itemRemoved.trigger( mid );
    selChg( nullptr );
}


void uiIOObjSelGrp::updateEntry( const MultiID& mid, const BufferString& objnm,
			const BufferString& dispnm, const BufferString& icnnm )
{
    EntryData* ed = dataset_.getDataFor( mid );
    if ( !ed )
	return;

    BufferStringSet chngs;
    chngs.add( ed->getObjNm() );
    ed->setDisplayName( dispnm.buf() );
    ed->setIconName( icnnm.buf() );
    ed->setObjName( objnm.buf() );
    syncTable();
    if ( listfld_ )
    {
	const int idx = dataset_.indexOfMID( mid );
	if ( listfld_->validIdx(idx) )
	{
	    NotifyStopper ns1( listfld_->selectionChanged );
	    NotifyStopper ns2( listfld_->itemChosen );
	    listfld_->setItemText( idx, dispnm.buf() );
	    if ( requireIcon() )
	    {
		BufferString iconnm( icnnm.buf() );
		if ( iconnm.isEmpty() )
		    iconnm = NoIconNm;

		listfld_->setIcon( idx, iconnm );
	    }
	}
    }

    syncListFromTable();
    setCurrent( 0 );
    chngs.add( objnm );
    itemChanged.trigger( chngs );
}


void uiIOObjSelGrp::fullUpdate( int curidx )
{
    if ( hp_fill_.hasParam(this) )
    {
	uiIOObjSelFill* fill = hp_fill_.getParam( this );
	if ( fill )
	    fill->stop();
    }

    const IODir iodir( ctio_.ctxt_.getSelKey() );
    IODirEntryList del( iodir, ctio_.ctxt_ );
    BufferString nmflt( "*" );
    del.fill( iodir, nmflt );

    dataset_.setEmpty();
    BufferStringSet defkeys;
    TypeSet<int> curidxs;
    for ( int idx=0; idx<del.size(); idx++ )
    {
	const IOObj* ioobj = del[idx]->ioobj_;

	const bool ishidden = ioobj->isHidden();
	if ( (hiddenPolicy() == OD::HiddenPolicy::HideHidden &&
	     ishidden) ||
	    (hiddenPolicy() == OD::HiddenPolicy::ShowOnlyHidden &&
	     !ishidden) )
	    continue;

	// 'uiIOObjEntryInfo'
	BufferString dispnm( del[idx]->name() );
	BufferString ioobjnm;
	MultiID objid;
	bool isdef = false;
	bool issel = false;
	if ( ioobj )
	{
	    objid = ioobj->key();
	    issel = ctio_.ioobj_ && ctio_.ioobj_->key() == objid;
	    if ( setup_.allowsetdefault_ )
	    {
		const OD::String& grpnm = ioobj->group();
		const TranslatorGroup* trl = !grpnm.isEmpty() &&
			TranslatorGroup::hasGroup( grpnm.buf() )
		    ? &TranslatorGroup::getGroup( ioobj->group())
		    : nullptr;
		if ( trl )
		{
		    const BufferString keynm =
				trl->getSurveyDefaultKey( ioobj );
		    isdef = SI().pars().isPresent(keynm) &&
			    SI().pars().find(keynm) == objid.toString();
		    if ( isdef )
			defkeys.add( keynm.buf() );
		}
		else
		{
		    isdef = IOObj::isSurveyDefault( objid );
		    if ( isdef )
			defkeys.add( BufferString::empty() );
		}
	    }

	    ioobjnm = ioobj->name();
	    dispnm = ioobj->name();
	}
	else
	    ioobjnm = dispnm;

	//TODO cleaner is to put this into one object: uiIOObjEntryInfo
	const int newidx = dataset_.size();
	dataset_.add( objid, ioobjnm, dispnm, isdef );
	const bool added = dataset_.size() == newidx + 1;
	if ( added && curidx<0 && ioobj &&
	     (issel || (isdef && !ctio_.ioobj_ && ctio_.ctxt_.forread_)) )
	{
	    curidxs += newidx;
	    if ( defkeys.size() < curidxs.size() )
		defkeys.add( BufferString::empty() );
	}
    }

    if ( defkeys.isEmpty() )
    {
	if ( !curidxs.isEmpty() )
	    curidx = curidxs.first();
    }
    else
    {
	//Find the shortest non-empty key
	int keyidx = -1; int keysz = mUdf(int);
	for ( int idx=0; idx<defkeys.size(); idx++ )
	{
	    const BufferString& defkey = defkeys.get( idx );
	    if ( !defkey.isEmpty() && defkey.size() < keysz )
	    {
		keyidx = idx;
		keysz = defkey.size();
	    }
	}

	if ( curidxs.validIdx(keyidx) )
	    curidx = curidxs[keyidx];
	else if ( !curidxs.isEmpty() )
	    curidx = curidxs.first();
    }

    fillListBox();
    setCurrent( curidx );
    listUpdated.trigger();
    selChg( nullptr );
    if ( finalized() && hp_fill_.hasParam(this) )
    {
	uiIOObjSelFill* fill = hp_fill_.getParam( this );
	if ( fill )
	    fill->start();
    }
}


void uiIOObjSelGrp::addEntryToListBox( const MultiID& mid )
{
    const EntryData* ed = dataset_.getDataFor( mid );
    if ( !ed )
	return;

    syncTable();
    if ( listfld_ )
    {
	NotifyStopper ns1( listfld_->selectionChanged );
	NotifyStopper ns2( listfld_->itemChosen );
	const BufferString& dispnm = ed->getDispNm();
	listfld_->addItem( dispnm );
	if ( requireIcon() )
	{
	    BufferString icnm( ed->getIcnNm() );
	    if ( icnm.isEmpty() )
		icnm = NoIconNm;

	    const int idx = listfld_->size() - 1;
	    listfld_->setIcon( idx, icnm );
	    listfld_->setDefaultColor( idx );
	}
    }

    syncListFromTable();
}


void uiIOObjSelGrp::fillList()
{
    if ( !listfld_ )
	return;

    NotifyStopper ns1( listfld_->selectionChanged );
    NotifyStopper ns2( listfld_->itemChosen );

    listfld_->setEmpty();
    listfld_->addItems( dataset_.getDispNms() );
    if ( requireIcon() )
    {
	const BufferStringSet& iconnm = dataset_.getIconNms();
	for ( int idx=0; idx<iconnm.size(); idx++ )
	{
	    BufferString icnm( iconnm.get(idx) );
	    if ( icnm.isEmpty() )
		icnm = NoIconNm;

	    listfld_->setIcon( idx, icnm );
	    listfld_->setDefaultColor( idx );
	}
    }

    const TypeSet<int>& defaultidxs = dataset_.getDefaultIdxs();
    for ( const auto& idx : defaultidxs )
	listfld_->setBold( idx, true );
}


void uiIOObjSelGrp::fillListBox()
{
    syncTable();
    fillList();
    syncListFromTable();
    selectionChanged.trigger();
}


void uiIOObjSelGrp::syncListFromTable()
{
    if ( !listfld_ )
	return;

    NotifyStopper ns1( listfld_->selectionChanged );
    NotifyStopper ns2( listfld_->itemChosen );

    if ( listfld_->isMultiChoice() )
    {
	listfld_->chooseAll( false );
	for ( int idx=0; idx<dataset_.size(); idx++ )
	{
	    if ( isChosen(idx) )
		listfld_->setChosen( idx, true );
	}
    }

    listfld_->setCurrentItem( currentItem() );
}


void uiIOObjSelGrp::applyListToTable()
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    if ( !listfld_ || !tbl )
	return;

    NotifyStopper ns( tbl->selectionChanged );
    const int curidx = listfld_->currentItem();
    if ( isMultiChoice() && tbl->hasCheckBoxes() )
    {
	TypeSet<int> chosen;
	listfld_->getChosen( chosen );
	tbl->setCheckedRows( chosen );
    }

    tbl->setSelectedRow( curidx );
}


IOObj* uiIOObjSelGrp::getIOObj( int idx )
{
    if ( idx < 0 || idx >= dataset_.size() )
	return nullptr;

    const MultiID& mid = dataset_.get( idx )->getMID();
    return mid.isUdf() ? nullptr : IOM().get( mid );
}


bool uiIOObjSelGrp::createEntry( const char* seltxt )
{
    PtrMan<IOObj> ioobj = nullptr;
    if ( wrtrselfld_ )
	ioobj = wrtrselfld_->mkEntry( seltxt );
    else
    {
	CtxtIOObj ctio( ctio_.ctxt_ );
	ctio.setName( seltxt );
	ctio.fillObj( false );
	ioobj = ctio.ioobj_;
    }

    if ( !ioobj )
    {
	uiMSG().error( uiStrings::phrCannotCreate(
		tr("%1 with this name").arg(ctio_.ctxt_.objectTypeName())) );
	return false;
    }

    dataset_.add( ioobj->key(), false );
    fillListBox();
    setCurrent( dataset_.indexOfNm(BufferString(ioobj->name()),false) );
    if ( nmfld_ && ioobj->name() != seltxt )
	nmfld_->setText( ioobj->name() );

    ctio_.setObj( ioobj->clone() );
    selectionChanged.trigger();
    return true;
}


IOObj* uiIOObjSelGrp::updStatusBarInfo( bool setnmfld )
{
    BufferString info;
    const int nrchosen = nrChosen();
    const int idx = currentItem();
    IOObj* ret = getIOObj( idx );
    ctio_.setObj( ret ? ret->clone() : nullptr );
    if ( isMultiChoice() && nrchosen>1 )
    {
	info.set( nrchosen ).add( "/" ).add( size() )
			    .add( " chosen" );
    }
    else
    {
	if ( setnmfld && nmfld_ )
	    nmfld_->setText( ret ? ret->name().buf() : "" );
	info = getLimitedDisplayString( !ret ? "" :
		 ret->fullUserExpr(ctio_.ctxt_.forread_), 40, false, "..." );
    }

    triggerStatusMsg( info );
    return ret;
}


void uiIOObjSelGrp::triggerStatusMsg( const char* txt )
{
    CBCapsule<const char*> caps( txt, this );
    newStatusMsg.trigger( &caps );
}


void uiIOObjSelGrp::preInitGrpCB( CallBacker* cb )
{
    // done to set the size of list before finalizing.
    fullUpdate( -1 );
}


void uiIOObjSelGrp::initGrpCB( CallBacker* cb )
{
    setInitial( cb );
}


void uiIOObjSelGrp::setInitial( CallBacker* )
{
    if ( !ctio_.ctxt_.forread_ )
    {
	PtrMan<IOObj> ioobj = nullptr;
	if ( ctio_.ioobj_ )
	    nmfld_->setText( ctio_.ioobj_->name() );

	StringView presetnm = nmfld_->text();
	if ( !presetnm.isEmpty() && indexOf(presetnm.buf())>=0 )
	{
	    setCurrent( indexOf(presetnm.buf()) );
	    if ( wrtrselfld_ )
	    {
		if ( !ioobj )
		    ioobj = IOM().get( currentID() );
		if ( ioobj )
		    wrtrselfld_->use( *ioobj );
	    }
	}
    }

    if ( uiStringTableViewGrp* tbl = tableGrp(this) )
	mAttachCB( tbl->selectionChanged, uiIOObjSelGrp::selChg );
    if ( listfld_ )
    {
	mAttachCB( listfld_->selectionChanged, uiIOObjSelGrp::selChg );
	mAttachCB( listfld_->itemChosen, uiIOObjSelGrp::choiceChg );
	mAttachCB( listfld_->deleteButtonPressed, uiIOObjSelGrp::delPress );
    }

    if ( ctio_.ctxt_.forread_ )
    {
	selChg( nullptr );
	mAttachCB( IOM().entryAdded, uiIOObjSelGrp::objInserted );
    }

    if ( hp_fill_.hasParam(this) )
    {
	uiIOObjSelFill* fill = hp_fill_.getParam( this );
	if ( fill )
	    fill->start();
    }
}


void uiIOObjSelGrp::selChg( CallBacker* cb )
{
    if ( listfld_ && cb && cb->trueCaller() == listfld_ )
	applyListToTable();

    PtrMan<IOObj> ioobj = updStatusBarInfo( true );
    if ( mkdefbut_ )
    {
	mkdefbut_->setSensitive( size() );
	const bool isdef = ioobj && IOObj::isSurveyDefault( ioobj->key() );
	if ( ioobj && !isdef )
	{
	    uiString tt = tr( "Set '%1' as default").arg(ioobj->uiName());
	    mkdefbut_->setToolTip( tt );
	}
	else if ( isdef )
	{
	    uiString deftt = tr("'%1' is default object").arg(ioobj->uiName());
	    mkdefbut_->setToolTip( deftt );
	}
	else
	    mkdefbut_->setToolTip( uiStrings::phrSetAs(uiStrings::sDefault()) );
    }

    if ( wrtrselfld_ && ioobj )
	wrtrselfld_->use( *ioobj );

    syncListFromTable();
    selectionChanged.trigger();
}


void uiIOObjSelGrp::choiceChg( CallBacker* cb )
{
    if ( listfld_ && cb && cb->trueCaller() == listfld_ )
	applyListToTable();

    delete updStatusBarInfo( false );
    syncListFromTable();
    itemChosen.trigger();
}


void uiIOObjSelGrp::filtChg( CallBacker* )
{
    fullUpdate( 0 );
}


void uiIOObjSelGrp::objInserted( CallBacker* cb )
{
    if ( !cb || !cb->isCapsule() )
	return;

    mCBCapsuleUnpack( const MultiID&, ky, cb );
    if ( !ky.isUdf() && ctio_.ctxt_.validObj(ky) )
	addEntry( ky );
}


void uiIOObjSelGrp::objRemoved( CallBacker* cb )
{
    if ( !cb || !cb->isCapsule() )
	return;

    mCBCapsuleUnpack( const MultiID&, ky, cb );
    if ( !ky.isUdf())
	removeEntry( ky );
}


void uiIOObjSelGrp::nameAvCB( CallBacker* )
{
    if ( !nmfld_ ) return;
    const char* newnm = wrtrselfld_->suggestedName();
    if ( newnm && *newnm )
	nmfld_->setText( newnm );
}


void uiIOObjSelGrp::delPress( CallBacker* )
{
    if ( manipgrpsubj_ && manipgrpsubj_->manipgrp_ )
	manipgrpsubj_->manipgrp_->triggerButton( uiManipButGrp::Remove );
}


void uiIOObjSelGrp::makeDefaultCB(CallBacker*)
{
    PtrMan<IOObj> ioobj = IOM().get( currentID() );
    if ( !ioobj )
	return;

    ioobj->setSurveyDefault();

    const int cursel = currentItem();
    TypeSet<MultiID> chosenmids;
    getChosen( chosenmids );
    fullUpdate( 0 );
    setChosen( chosenmids );
    setCurrent( cursel );
}


void uiIOObjSelGrp::newOutputNameCB( CallBacker* )
{
}


static const char* sSelDefault() { return "Default"; }


void uiIOObjSelGrp::readChoiceDone( CallBacker* )
{
    BufferString fnm;
    BufferString filetyp;
    {
	CtxtIOObj* selctio = mMkCtxtIOObj(IOObjSelection);
	selctio->ctxt_.forread_ = true;
	const char* typenm = ctio_.ctxt_.objectTypeName();
	if ( typenm && *typenm )
	    selctio->ctxt_.requireType( typenm );

	filetyp = selctio->ctxt_.objectTypeName();
	uiIOObjSelDlg dlg( this, *selctio );
	if ( dlg.go() && dlg.ioObj() )
	    fnm = dlg.ioObj()->fullUserExpr( true );

	delete selctio->ioobj_;
	delete selctio;
    }

    if ( fnm.isEmpty() )
	return;

    od_istream strm( fnm );
    if ( !strm.isOK() )
    {
	uiMSG().error( tr("Cannot open : %1 for read").arg(fnm) );
	return;
    }

    ascistream astrm( strm, true );
    if ( !astrm.isOfFileType(filetyp) )
    {
	uiMSG().error( tr("%1 has the wrong file type: %2")
			.arg(fnm).arg(astrm.fileType()) );
	return;
    }

    TypeSet<MultiID> keys;
    while ( !atEndOfSection(astrm.next()) )
    {
	MultiID key;
	key.fromString( astrm.value() );
	keys += key;
    }

    setChosen( keys );
}


void uiIOObjSelGrp::writeChoiceReq( CallBacker* )
{
    BufferString fnm;
    BufferString filetyp;
    {
	CtxtIOObj* selctio = mMkCtxtIOObj(IOObjSelection);
	selctio->ctxt_.forread_ = false;
	const char* typenm = ctio_.ctxt_.objectTypeName();
	if ( typenm && *typenm )
	    selctio->ctxt_.requireType( typenm );

	filetyp = selctio->ctxt_.objectTypeName();
	uiIOObjSelDlg dlg( this, *selctio );
	if ( dlg.go() && dlg.ioObj() )
	    fnm = dlg.ioObj()->fullUserExpr( false );

	delete selctio->ioobj_;
	delete selctio;
    }

    if ( fnm.isEmpty() )
	return;

    od_ostream strm( fnm );
    if ( !strm.isOK() )
    {
	uiMSG().error( tr("Cannot open : %1 for write").arg(fnm) );
	return;
    }

    ascostream astrm( strm );
    astrm.putHeader( filetyp );
    const BufferStringSet nms = dataset_.getDispNms();
    for ( int idx=0; idx<size(); idx++ )
    {
	if ( !isChosen(idx) || !dataset_.validIdx(idx) )
	    continue;

	const char* nm = nms.validIdx(idx) ? nms.get(idx).buf() : "";
	astrm.put( nm, dataset_.get(idx)->getMID() );
    }

    astrm.newParagraph();
    const TypeSet<int>& defidxs = dataset_.getDefaultIdxs();
    for ( const auto& idx : defidxs )
    {
	if ( dataset_.validIdx(idx) )
	    astrm.put( sSelDefault(), dataset_.get(idx)->getMID() );
    }

    astrm.newParagraph();
}


void uiIOObjSelGrp::ctxtFileTypeChgCB( CallBacker* cb )
{
    mDynamicCastGet(uiComboBox*,ctxtfiltfld,cb);
    if ( !ctxtfiltfld )
	return;

    const FileMultiString fms( ctxtfiltfld->name() );
    const BufferString withctxtfilter( fms[0] );
    BufferString filterval;
    if ( fms.size() > 1 )
	filterval.set( fms[1] );

    const int curitm = ctxtfiltfld->currentItem();
    if ( withctxtfilter == ctio_.ctxt_.trgroup_->groupName() )
    {
	if ( curitm <= 0 )
	    ctio_.ctxt_.toselect_.allowtransls_ = filterval.buf();
	else
	{
	    BufferString currnm = ctxtfiltfld->textOfItem( curitm );
	    if ( currnm.isEqual(dGBToDispStorageStr()) )
		currnm = mDGBKey;

	    ctio_.ctxt_.toselect_.allowtransls_ = currnm;
	}
    }

    fullUpdate( -2 );
}


void uiIOObjSelGrp::ctxtZDomainChgCB( CallBacker* cb )
{
    mDynamicCastGet(uiComboBox*,ctxtfiltfld,cb);
    if ( !ctxtfiltfld )
	return;

    const FileMultiString fms( ctxtfiltfld->name() );
    const BufferString withctxtfilter( fms[0] );
    BufferString filterval;
    if ( fms.size() > 1 )
	filterval.set( fms[1] );

    const int curitm = ctxtfiltfld->currentItem();
    if ( curitm <= 0 && sKey::All()==ctxtfiltfld->textOfItem(0) )
    {
	if ( filterval.isEmpty() )
	    ctio_.ctxt_.toselect_.require_.removeWithKey( withctxtfilter );
	else
	    ctio_.ctxt_.require( withctxtfilter, filterval.str() );

	if ( withctxtfilter == ZDomain::sKey() )
	    ctio_.ctxt_.toselect_.require_.removeWithKey( ZDomain::sKeyUnit() );
    }
    else
    {
	const BufferString curzdom( ctxtfiltfld->textOfItem( curitm ));
	IOPar iop;
	iop.set( ZDomain::sKey(), curzdom );
	const ZDomain::Info* zdom = ZDomain::Info::getFrom( iop );
	if ( zdom )
	{
	    ctio_.ctxt_.requireZDomain( *zdom,
					*zdom == SI().zDomainInfo() );
	}
	else
	    ctio_.ctxt_.require( withctxtfilter, curzdom.buf() );
    }

    fullUpdate( -2 );
    zDomainChanged.trigger();
}


void uiIOObjSelGrp::ctxtTypeChgCB( CallBacker* cb )
{
    mDynamicCastGet(uiComboBox*,ctxtfiltfld,cb);
    if ( !ctxtfiltfld )
	return;

    const FileMultiString fms( ctxtfiltfld->name() );
    const BufferString withctxtfilter( fms[0] );
    BufferString filterval;
    if ( fms.size() > 1 )
	filterval.set( fms[1] );

    const int curitm = ctxtfiltfld->currentItem();
    if ( curitm <= 0 )
    {
	if ( filterval.isEmpty() )
	    ctio_.ctxt_.toselect_.require_.removeWithKey( withctxtfilter );
	else
	    ctio_.ctxt_.require( withctxtfilter, filterval.str() );
    }
    else
    {
	const BufferString curval( ctxtfiltfld->textOfItem( curitm ) );
	ctio_.ctxt_.require( withctxtfilter, curval.buf() );
    }

    fullUpdate( -2 );
}


void uiIOObjSelGrp::syncTable()
{
    IOObjSelTable* tbl = ioTable( this );
    if ( tbl && tbl->source_ )
	tbl->source_->stringTableChanged.trigger();
}


void uiIOObjSelGrp::setCheckedOrSelected( const TypeSet<int>& rows )
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    if ( !tbl )
	return;

    if ( tbl->hasCheckBoxes() )
    {
	tbl->setCheckedRows( rows );
	if ( !rows.isEmpty() )
	    setCurrent( rows[0] );
	else
	    syncListFromTable();

	return;
    }

    tbl->setSelectedRow( rows.isEmpty() ? -1 : rows[0] );
    syncListFromTable();
}


int uiIOObjSelGrp::tableCurrentItem() const
{
    uiStringTableViewGrp* tbl = tableGrp( this );
    if ( !tbl )
	return -1;

    TypeSet<int> rows;
    tbl->view().getSelectedRows( rows, true );
    return rows.isEmpty() ? -1 : rows[0];
}


const TypeSet<MultiID>& uiIOObjSelGrp::getIOObjIds() const
{
    return dataset_.getIOObjIds();
}


const TypeSet<MultiID>& uiIOObjSelGrp::getNeedsLocateIds() const
{
    return needslocateids_;
}


uiIOObjSelFill::uiIOObjSelFill( uiIOObjSelGrp& grp )
    : grp_(grp)
{}


uiIOObjSelFill::~uiIOObjSelFill()
{
    stop();
}


int uiIOObjSelFill::columnIndex( EntryDataSet::Column colid ) const
{
    TableModel* model = nullptr;
    if ( uiStringTableViewGrp* tbl = tableGrp(&grp_) )
	model = tbl->model();

    if ( !model )
	return -1;

    const BufferString want(
		toString(EntryDataSet::ColumnDef().toUiString(colid)) );
    for ( int col=0; col<model->nrCols(); col++ )
    {
	if ( want == model->headerText(col,OD::Horizontal).getString() )
	    return col;
    }

    return -1;
}


int uiIOObjSelFill::interpreterColumn() const
{
    return columnIndex( EntryDataSet::Column::Interpreter );
}


int uiIOObjSelFill::dateModifiedColumn() const
{
    return columnIndex( EntryDataSet::Column::DateModified );
}


bool uiIOObjSelFill::interpreterNamesUniform() const
{
    if ( grp_.dataset_.isEmpty() )
	return true;

    const StringView first( grp_.dataset_.get(0)->getUserNm() );
    for ( int idx=1; idx<grp_.dataset_.size(); idx++ )
    {
	if ( first != grp_.dataset_.get(idx)->getUserNm() )
	    return false;
    }

    return true;
}


bool uiIOObjSelFill::interpreterResolveNeeded() const
{
    if ( !grp_.finalized() || !tableGrp(&grp_) || interpreterColumn()<0 )
	return false;

    return !interpreterNamesUniform();
}


bool uiIOObjSelFill::backgroundFillNeeded() const
{
    if ( !grp_.finalized() || !tableGrp(&grp_) )
	return false;

    return dateModifiedColumn()>=0 || interpreterResolveNeeded();
}


void uiIOObjSelFill::hideInterpreterIfUniform()
{
    uiStringTableViewGrp* tbl = tableGrp( &grp_ );
    if ( !tbl )
	return;

    const int col = interpreterColumn();
    if ( col<0 )
	return;

    if ( interpreterNamesUniform() )
	tbl->view().setColumnHidden( col, true );
}


void uiIOObjSelFill::stop()
{
    generation_++;
    if ( thread_ )
    {
	thread_->waitForFinish();
	deleteAndNullPtr( thread_ );
    }

    CallBack::removeFromThreadCalls( this );
    ids_.setEmpty();
    resolved_.setEmpty();
    modats_.setEmpty();
    filldates_ = false;
    resolveusers_ = false;
}


void uiIOObjSelFill::start()
{
    stop();
    if ( !backgroundFillNeeded() )
    {
	hideInterpreterIfUniform();
	return;
    }

    filldates_ = dateModifiedColumn() >= 0;
    resolveusers_ = interpreterResolveNeeded();
    if ( resolveusers_ )
    {
	uiStringTableViewGrp* tbl = tableGrp( &grp_ );
	const int col = interpreterColumn();
	if ( tbl && col>=0 && tbl->view().isColumnHidden(col) )
	    tbl->view().setColumnHidden( col, false );
    }

    ids_ = grp_.dataset_.getIOObjIds();
    workergen_ = generation_.load();
    thread_ = new Threads::Thread(
		mCB(this,uiIOObjSelFill,fillCB),
		"Fill object selection details" );
}


void uiIOObjSelFill::fillCB( CallBacker* )
{
    const int gen = workergen_;
    const TypeSet<MultiID> ids( ids_ );
    const bool filldates = filldates_;
    const bool resolveusers = resolveusers_;

    if ( filldates )
    {
	BufferStringSet modats;
	for ( int idx=0; idx<ids.size(); idx++ )
	{
	    if ( gen != generation_.load() )
		return;

	    PtrMan<IOObj> ioobj = IOM().get( ids[idx] );
	    modats.add( ioobj
		? modAtString(ioobj->timeLastModified(true)).buf() : "" );
	}

	if ( gen != generation_.load() )
	    return;

	modats_ = modats;
	CallBack::addToMainThread(
		    mCB(this,uiIOObjSelFill,applyFilledDatesCB) );
    }

    if ( !resolveusers )
	return;

    BufferStringSet resolved;
    for ( int idx=0; idx<ids.size(); idx++ )
    {
	if ( gen != generation_.load() )
	    return;

	PtrMan<IOObj> ioobj = IOM().get( ids[idx] );
	resolved.add( ioobj ? ioobj->userName().buf() : "" );
    }

    if ( gen != generation_.load() )
	return;

    resolved_ = resolved;
    CallBack::addToMainThread(
		mCB(this,uiIOObjSelFill,applyResolvedUserNamesCB) );
}


void uiIOObjSelFill::applyFilledDatesCB( CallBacker* )
{
    applyBackgroundFill( true, false );
}


void uiIOObjSelFill::applyResolvedUserNamesCB( CallBacker* )
{
    applyBackgroundFill( false, true );
}


void uiIOObjSelFill::applyBackgroundFill( bool dates, bool names )
{
    if ( workergen_ != generation_.load() )
	return;

    if ( dates && modats_.size()!=ids_.size() )
	return;

    if ( names && resolved_.size()!=ids_.size() )
	return;

    TypeSet<MultiID> chosenmids;
    grp_.getChosen( chosenmids );
    const MultiID curid = grp_.currentID();

    bool changed = false;
    for ( int idx=0; idx<ids_.size(); idx++ )
    {
	EntryData* ed = grp_.dataset_.getDataFor( ids_[idx] );
	if ( !ed )
	    continue;

	EntryDataExtra* extra = hp_entryextra_.getParam( ed );
	if ( dates )
	{
	    const char* modat = modats_.get(idx).buf();
	    if ( StringView(ed->getModAt()) != modat )
	    {
		extra->modat_ = modat;
		changed = true;
	    }
	}

	if ( names )
	{
	    const char* resolved = resolved_.get(idx).buf();
	    if ( StringView(ed->getUserNm()) != resolved )
	    {
		extra->usernm_ = resolved;
		changed = true;
	    }
	}
    }

    if ( changed )
    {
	grp_.syncTable();
	grp_.setChosen( chosenmids );
	grp_.setCurrent( curid );
    }

    if ( names || !resolveusers_ )
	hideInterpreterIfUniform();
}
