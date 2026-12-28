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
    void		syncDPSFromTable();
    virtual void	doPostFinalize();
    virtual void	cleanUp();

    void		postFinalizeCB(CallBacker*);
    void		valChgCB(CallBacker*);
    void		rowClickCB(CallBacker*);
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
    void		doSave(bool saveas);
    void		pickCB(CallBacker*);
    void		locChgCB(CallBacker*);
    void		syncDPSFromTableCB(CallBacker*);
    void		winCloseCB(CallBacker*);
    virtual void	objSelCB(CallBacker*);
    bool		acceptOK(CallBacker*) override;

    uiVisPartServer*	vispartserv_;
    SceneID		sceneid_;
    uiTable*		table_;
    uiToolBar*		tb_;
    uiToolButton*	pickbut_		= nullptr;
    uiGenInput*		valselfld_		= nullptr;
    uiImpPVDS*		imppvdsdlg_		= nullptr;
    RefMan<DataPointSet> srcdps_;
    RefMan<DataPointSet> dps_;
    TypeSet<float>	values_;
    RefMan<visSurvey::PickSetDisplay> psd_;
    Pick::SetMgr&	picksetmgr_;
    int			savebutid_;
    bool		changed_		= false;
    bool		dpssyncposted_		= false;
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
    const char*		previousAttribName() const
			{ return prevattrnm_.buf(); }
    EM::ObjectID	emObjectID() const
			{ return emobj_ ? emobj_->id() : EM::ObjectID::udf(); }
    Notifier<uiEMDataPointSetPickDlg> readyForDisplay;
    Notifier<uiEMDataPointSetPickDlg> displayUpdated;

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
