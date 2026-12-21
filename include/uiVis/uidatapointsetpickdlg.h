#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivismod.h"

#include "datapointset.h"
#include "emobject.h"
#include "emposid.h"
#include "uidialog.h"
#include "vispicksetdisplay.h"

class IOObj;
class uiGenInput;
class uiImpPVDS;
class uiPushButton;
class uiTable;
class uiToolBar;
class uiToolButton;
class Array2DInterpol;
class uiVisPartServer;

namespace Pick { class SetMgr; }

mExpClass(uiVis) uiDataPointSetPickDlg : public uiDialog
{
mODTextTranslationClass(uiDataPointSetPickDlg)
public:
			~uiDataPointSetPickDlg();

protected:
			uiDataPointSetPickDlg(uiParent*,uiVisPartServer*,
					      const SceneID&);

    void		initPickSet();
    void		updateDPS();
    void		updateTable();
    void		updateButtons();
    virtual void	cleanUp();

    void		valChgCB(CallBacker*);
    void		rowClickCB(CallBacker*);
    void		pickModeCB(CallBacker*);
    void		openCB(CallBacker*);
    void		saveCB(CallBacker*);
    void		saveasCB(CallBacker*);
    void		doSave(bool saveas);
    void		pickCB(CallBacker*);
    void		locChgCB(CallBacker*);
    bool		acceptOK(CallBacker*) override;
    void		winCloseCB(CallBacker*);
    void		objSelCB(CallBacker*);

    uiVisPartServer*	vispartserv_;
    SceneID		sceneid_;
    uiTable*		table_;
    uiToolBar*		tb_;
    RefMan<DataPointSet> dps_;
    TypeSet<float>	values_;
    RefMan<visSurvey::PickSetDisplay> psd_;
    Pick::SetMgr&	picksetmgr_;
    int			pickbutid_;
    int			savebutid_;
    bool		changed_	= false;
};


mExpClass(uiVis) uiEMDataPointSetPickDlg : public uiDataPointSetPickDlg
{
mODTextTranslationClass(uiEMDataPointSetPickDlg)
public:
			uiEMDataPointSetPickDlg(uiParent*,uiVisPartServer*,
						const SceneID&,
						const EM::ObjectID&);
			~uiEMDataPointSetPickDlg();

    const DataPointSet* getData() const		{ return emdps_.ptr(); }
    Notifier<uiEMDataPointSetPickDlg> readyForDisplay;

protected:

    RefMan<DataPointSet> emdps_;
    RefMan<EM::EMObject> emobj_;
    Array2DInterpol*	interpol_				= nullptr;

    int			addSurfaceData();
    int			dataidx_				= -1;

    void		cleanUp() override;
    void		interpolateCB(CallBacker*);
    void		settCB(CallBacker*);

    TrcKeySampling	tks_;
};


/* New members live here so uiDataPointSetPickDlg keeps its released layout. */

mExpClass(uiVis) uiDataPointSetPickDlgExt : public uiDataPointSetPickDlg
{
mODTextTranslationClass(uiDataPointSetPickDlgExt)
friend class uiDataPointSetPickDlg;
public:
			~uiDataPointSetPickDlgExt();

protected:
			uiDataPointSetPickDlgExt(uiParent*,uiVisPartServer*,
						 const SceneID&);

    void		updateTable();
    void		syncDPSFromTable();
    void		syncDPSFromTableCB(CallBacker*);
    virtual void	doPostFinalize();
    void		cleanUp() override;

    void		postFinalizeCB(CallBacker*);
    void		valChgCB(CallBacker*);
    virtual void	pickModeCB(CallBacker*);
    virtual void	pickSetChanged();
    void		clearCB(CallBacker*);
    void		openCB(CallBacker*);
    void		importCB(CallBacker*);
    void		importClosedCB(CallBacker*);
    bool		loadDataSet(const IOObj&);
    void		setValueChoice();
    void		valueSelCB(CallBacker*);
    void		saveCB(CallBacker*);
    void		saveasCB(CallBacker*);
    void		pickCB(CallBacker*);
    void		locChgCB(CallBacker*);
    virtual void	objSelCB(CallBacker*);

    uiToolButton*	pickbut_			= nullptr;
    uiGenInput*		valselfld_			= nullptr;
    uiImpPVDS*		imppvdsdlg_			= nullptr;
    RefMan<DataPointSet> srcdps_;
    bool		dpssyncposted_			= false;
};


mExpClass(uiVis) uiEMDataPointSetPickDlgExt : public uiDataPointSetPickDlgExt
{
mODTextTranslationClass(uiEMDataPointSetPickDlgExt)
public:
			uiEMDataPointSetPickDlgExt(uiParent*,uiVisPartServer*,
						   const SceneID&,
						   const EM::ObjectID&);
			~uiEMDataPointSetPickDlgExt();

    const DataPointSet* getData() const		{ return emdps_.ptr(); }
    const char*		previousAttribName() const
			{ return prevattrnm_.buf(); }
    EM::ObjectID	emObjectID() const
			{ return emobj_ ? emobj_->id() : EM::ObjectID::udf(); }
    Notifier<uiEMDataPointSetPickDlgExt> readyForDisplay;
    Notifier<uiEMDataPointSetPickDlgExt> displayUpdated;

protected:

    RefMan<DataPointSet> emdps_;
    RefMan<EM::EMObject> emobj_;
    BufferString	prevattrnm_;
    Array2DInterpol*	interpol_				= nullptr;

    int			addSurfaceData();
    int			dataidx_				= -1;

    void		cleanUp() override;
    void		interpolateCB(CallBacker*);
    void		saveHorDataCB(CallBacker*);
    void		settCB(CallBacker*);

    uiPushButton*	savehorbut_				= nullptr;

    TrcKeySampling	tks_;
};
