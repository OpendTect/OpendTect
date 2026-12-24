#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiiomod.h"

#include "uigroup.h"
#include "atomic.h"
#include "bufstringset.h"
#include "multiid.h"
//#include "notify.h"
#include "odcommonenums.h"


class CtxtIOObj;
class FileSystemWatcher;
class IOObj;
class IOObjContext;
class Translator;

namespace Threads { class Thread; }

class uiButton;
class uiComboBox;
class uiGenInput;
class uiIOObjInserter;
class uiIOObjManipGroup;
class uiIOObjSelGrp;
class uiIOObjSelGrpManipSubj;
class uiIOObjSelWriteTranslator;
class uiStringTableViewGrp;
class uiTableView;
class uiToolButton;
class StringTableContents;
class TableModel;


/*!\brief Basic group for letting the user select an object.

  For write, you always need to call updateCtxtIOObj(). as a new IOObj may need
  to be created. In any case, if you want to have the CtxtIOObj updated,
  updateCtxtIOObj() is required. Otherwise, this is not needed.

*/


mExpClass(uiIo) EntryData
{
public:
			EntryData(const MultiID&);
			EntryData(const MultiID&,const char* objnm,
				    const char* dispnm,
				    const char* icnnm,bool isdef);
			~EntryData();

    void		setIconName(const char*);
    void		setDisplayName(const char*);
    void		setObjName(const char*);
    void		setIsDef(bool isdef)	{ isdef_ = isdef; }

    const MultiID&	getMID() const		{ return mid_; }
    const char*		getDispNm() const	{ return dispnm_.buf(); }
    const char*		getObjNm() const	{ return objnm_.buf(); }
    const char*		getIcnNm() const	{ return icnnm_.buf(); }
    const char*		getModAt() const	{ return modat_.buf(); }
    const char*		getUserNm() const	{ return usernm_.buf(); }
    bool		isDef() const		{ return isdef_; }

    void		setFromIOObj(const IOObj&);
    void		setUserName(const char*);
    void		setModAt(const char*);

protected:
    static BufferString modAtString(od_int64 timeinms);

    MultiID		mid_		= MultiID::udf();
    BufferString	icnnm_		= "empty";
    BufferString	dispnm_		= "NONE";
    BufferString	objnm_		= "NONE";
    BufferString	modat_;
    BufferString	usernm_;
    bool		isdef_		= false;

    friend class	uiIOObjSelGrp;
};


mExpClass(uiIo) EntryDataSet : public ManagedObjectSet<EntryData>
			       , public CallBacker
{ mODTextTranslationClass(EntryDataSet);
public:
				EntryDataSet();
				~EntryDataSet();

    const EntryData*		getDataFor(const MultiID&) const;
    EntryData*			getDataFor(const MultiID&);
    EntryDataSet&		add(const MultiID&,bool isdef=false);
    EntryDataSet&		add(const MultiID&,const BufferString&,
				    const BufferString&,bool isdef=false);
    EntryDataSet&		removeMID(const MultiID&);
    EntryDataSet&		updateMID(const MultiID&, EntryData*);

    const TypeSet<MultiID>&	getIOObjIds() const;
    const TypeSet<int>&		getDefaultIdxs(bool reread=false) const;
    BufferStringSet		getIOObjNms() const;
    BufferStringSet		getDispNms() const;
    BufferStringSet		getIconNms() const;
    int				indexOfMID(const MultiID& mid) const;
    int				indexOfNm(const BufferString&,
					  bool isdispnm) const;
    void			setIsBad(const MultiID&,bool yn);
    bool			isBad(const MultiID&) const;
    void			setNames(const BufferStringSet&);

    enum class Column		{ Name, DateModified, Interpreter };
    mDeclareEnumUtils(Column);

    void			fillStringTable(StringTableContents&) const;

    Notifier<EntryDataSet>	stringTableChanged;

    void			erase() override;

protected:

    TypeSet<MultiID>		livemids_;
    TypeSet<MultiID>		badids_;
    mutable TypeSet<int>	defaultidxs_;
};


mExpClass(uiIo) uiIOObjSelGrp : public uiGroup
{ mODTextTranslationClass(uiIOObjSelGrp);
public:

    mExpClass(uiIo) Setup
    {
    public:
			Setup(OD::ChoiceMode =OD::ChooseOnlyOne);
			~Setup();

	mDefSetupMemb(OD::ChoiceMode,choicemode);
	mDefSetupMembInit(bool,allowreloc,false);
	mDefSetupMembInit(bool,allowremove,true);
	mDefSetupMembInit(bool,allowsetdefault,false);
	mDefSetupMembInit(bool,withinserters,true);
	mDefSetupMembInit(bool,withwriteopts,true);
	mDefSetupMembInit(bool,confirmoverwrite,true);
	mDefSetupMembInit(bool,allowxobj,true);
	mDefSetupMemb(BufferString,withctxtfilter);
	mDefSetupMemb(BufferStringSet,trsnotallwed);
	//!<key can be either a translator group name or omf metadata key
	mDefSetupMembInit(OD::HiddenPolicy,hiddenpolicy,
			  OD::HiddenPolicy::HideHidden);

	bool		isMultiChoice() const;
    };

#   define		mDefuiIOObjSelGrpConstructors(ctxtclss) \
			uiIOObjSelGrp(uiParent*,const ctxtclss&); \
			uiIOObjSelGrp(uiParent*,const ctxtclss&, \
					const uiString& seltxt); \
			uiIOObjSelGrp(uiParent*,const ctxtclss&, \
					const Setup&); \
			uiIOObjSelGrp(uiParent*,const ctxtclss&, \
					const uiString& seltxt,const Setup&)

			mDefuiIOObjSelGrpConstructors(IOObjContext);
			mDefuiIOObjSelGrpConstructors(CtxtIOObj);
			~uiIOObjSelGrp();

    bool		isEmpty() const;
    int			size() const;
    inline bool		isMultiChoice() const { return setup_.isMultiChoice(); }

			// mostly interesting for read
    int			currentItem() const;
    MultiID		currentID() const;
    int			nrChosen() const;
    bool		isChosen(int) const;
    MultiID		chosenID(int idx=0) const;
    void		getChosen(TypeSet<MultiID>&) const;
    void		getChosen(BufferStringSet&) const;
    void		setCurrent(int);
    void		setCurrent(const MultiID&);
    void		setChosen(int,bool yn=true);
    void		setChosen(const TypeSet<MultiID>&);
    void		setChosen(const BufferStringSet&);
    void		setItemNames(const BufferStringSet&);
    int			indexOf(const char*) const;
    void		setIsBad(int,bool yn=true);
    bool		isEntryOK(const MultiID&) const;
    void		chooseAll(bool yn=true);
    const TypeSet<MultiID>&	getIOObjIds() const;
    const TypeSet<MultiID>&	getNeedsLocateIds() const;

    bool		updateCtxtIOObj(); //!< mostly interesting for write
    const CtxtIOObj&	getCtxtIOObj() const		{ return ctio_; }
    const IOObjContext& getContext() const;
    void		setContext(const IOObjContext&);
    void		setDefTranslator(const Translator*);

    uiGroup*		getTopGroup()			{ return topgrp_; }
    uiGenInput*		getNameField()			{ return nmfld_; }
    uiObject*		getFilterFieldAttachObj();
    uiTableView*	getTableField();
    uiStringTableViewGrp* getTableGroup()		{ return tablegrp_; }
    uiIOObjManipGroup*	getManipGroup();
    void		displayManipGroup(bool yn,bool shrink=false);

    void		setConfirmOverwrite( bool yn )
				{ setup_.confirmoverwrite_ = yn; }
    void		setAskedToOverwrite( bool yn )
				{ asked2overwrite_ = yn; }
    bool		askedToOverwrite() const { return asked2overwrite_; }

    virtual bool	fillPar(IOPar&) const;
    virtual void	usePar(const IOPar&);

    Notifier<uiIOObjSelGrp> selectionChanged;
    Notifier<uiIOObjSelGrp> itemChosen;
    Notifier<uiIOObjSelGrp> newStatusMsg;
				/*!< Triggers when there is a new message for
				     statusbars and similar */
    Notifier<uiIOObjSelGrp> listUpdated;
    Notifier<uiIOObjSelGrp> zDomainChanged;

    CNotifier<uiIOObjSelGrp,const MultiID&> itemAdded;
    CNotifier<uiIOObjSelGrp,const MultiID&> itemRemoved;
    CNotifier<uiIOObjSelGrp,const IOObj*>   itemInitRead;
    CNotifier<uiIOObjSelGrp,const BufferStringSet&> itemChanged;
    CNotifier<uiIOObjSelGrp,const MultiID&> launchLocate;

    void		fullUpdate(const MultiID& kpselected);
    void		fullUpdate(int);
    void		addEntry(const MultiID&);
    void		removeEntry(const MultiID&);
    void		updateEntry(const MultiID&,const BufferString& objnm,
				    const BufferString& dispnm,
				    const BufferString& icnnm);

protected:

    CtxtIOObj&			ctio_;
    Setup			setup_;
    EntryDataSet		dataset_;
    bool			asked2overwrite_		= false;

    uiStringTableViewGrp*	tablegrp_			= nullptr;
    TableModel*			tablemodel_			= nullptr;
    uiGenInput*			nmfld_				= nullptr;
    uiIOObjSelGrpManipSubj*	manipgrpsubj_			= nullptr;
    uiIOObjSelWriteTranslator*	wrtrselfld_			= nullptr;
    uiToolButton*		mkdefbut_			= nullptr;
    ObjectSet<uiButton>		insertbuts_;
    ObjectSet<uiIOObjInserter>	inserters_;
    uiGroup*			topgrp_;
    uiComboBox*			ctxtfiltfld_			= nullptr;
    FileSystemWatcher*		fswatcher_			= nullptr;
    TypeSet<MultiID>		needslocateids_;
    Threads::Thread*		usernmthread_			= nullptr;
    TypeSet<MultiID>		usernmids_;
    BufferStringSet		usernmresolved_;
    BufferStringSet		fillmodats_;
    Threads::Atomic<int>	usernmgeneration_;
    int				usernmworkergen_		= 0;
    bool			filldates_			= false;
    bool			resolveusers_			= false;

    void		fillListBox();
    void		addEntryToListBox(const MultiID&);
    void		syncTable();
    void		setCheckedOrSelected(const TypeSet<int>&);
    int			tableCurrentItem() const;
    IOObj*		getIOObj(int);
    virtual bool	createEntry(const char*);
    IOObj*		updStatusBarInfo(bool);
    void		triggerStatusMsg(const char*);

    void		initGrpCB(CallBacker*);
    void		preInitGrpCB(CallBacker*);
    void		setInitial(CallBacker*);
    void		selChg(CallBacker*);
    void		objInserted(CallBacker*);
    void		objRemoved(CallBacker*);
    void		nameAvCB(CallBacker*);
    void		delPress(CallBacker*);
    void		makeDefaultCB(CallBacker*);
    void		readChoiceDone(CallBacker*);
    void		writeChoiceReq(CallBacker*);
    void		ctxtFileTypeChgCB(CallBacker*);
    void		ctxtZDomainChgCB(CallBacker*);
    void		ctxtTypeChgCB(CallBacker*);
    void		omfChgCB(CallBacker*);
    void		resolveUserNamesCB(CallBacker*);
    void		applyFilledDatesCB(CallBacker*);
    void		applyResolvedUserNamesCB(CallBacker*);

private:

    void		init(const uiString& st=uiString::emptyString());
    void		initFSWatcher();
    void		mkTopFlds(const uiString&);
    void		mkWriteFlds();
    void		mkManipulators();

    void		newOutputNameCB(CallBacker*);
    int			columnIndex(EntryDataSet::Column) const;
    int			interpreterColumn() const;
    int			dateModifiedColumn() const;
    bool		interpreterNamesUniform() const;
    bool		interpreterResolveNeeded() const;
    bool		backgroundFillNeeded() const;
    void		startUserNameResolve();
    void		stopUserNameResolve();
    void		applyBackgroundFill(bool dates,bool names);
    void		hideInterpreterIfUniform();

    friend class	uiIOObjSelDlg;
    friend class	uiIOObjSelGrpManipSubj;

};
