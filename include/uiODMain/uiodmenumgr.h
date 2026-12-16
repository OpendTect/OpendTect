#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiodmainmod.h"
#include "uiodapplmgr.h"

class DirList;
class MeasureToolMan;
class uiODFaultToolMan;
class uiODHelpMenuMgr;
class uiODLangMenuMgr;
class uiMenu;
class uiToolBar;
class uiAction;


/*!\brief The OpendTect menu manager

  The uiODMenuMgr instance can be accessed like:
  ODMainWin()->menuMgr()

  All standard menus should be reachable directly without searching for
  the text. It is easy to add your own menu items. And tool buttons, for that
  matter.

*/

mExpClass(uiODMain) uiODMenuMgr : public CallBacker
{ mODTextTranslationClass(uiODMenuMgr);

    friend class	uiODMain;
    friend class	uiODHelpMenuMgr;

public:

    uiMenu*		fileMnu()		{ return surveymnu_; }
    uiMenu*		surveyMnu()		{ return surveymnu_; }
    uiMenu*		analMnu()		{ return analmnu_; }
    uiMenu*		analWellMnu()		{ return analwellmnu_; }
    uiMenu*		procMnu()		{ return procmnu_; }
    uiMenu*		procWellMnu()		{ return procwellmnu_; }
    uiMenu*		sceneMnu()		{ return scenemnu_; }
    uiMenu*		viewMnu()		{ return viewmnu_; }
    uiMenu*		utilMnu()		{ return utilmnu_; }
    uiMenu*		helpMnu()		{ return helpmnu_; }
    uiMenu*		docMnu();
    uiMenu*		settMnu()		{ return settmnu_; }
    uiMenu*		toolsMnu()		{ return toolsmnu_; }
    uiMenu*		installMnu()		{ return installmnu_; }
    uiMenu*		preLoadMenu()		{ return preloadmnu_; }
    uiMenu*		sessionMnu()		{ return sessionmnu_; }
    uiMenu*		createSeisOutputMenu()	{ return csoitm_; }

    uiMenu*		getBaseMnu(uiODApplMgr::ActType);
			//! < Within Survey menu
    uiMenu*		getMnu(bool imp,uiODApplMgr::ObjType);
			//! < Within Survey - Import or Export

    static const uiAction* proMenuSection(const uiMenu*);
			/*!<\returns the Pro separator if present.
			     Free plugins can use it as the insert-before
			     action so their items stay above Pro. */
    static uiAction*	ensureProMenuSection(uiMenu*);
			/*!< Creates the Pro separator if missing.
			     Pro packages should call this before
			     adding Pro items. */

    uiToolBar*		dtectTB()		{ return dtecttb_; }
    uiToolBar*		viewTB()		{ return viewtb_; }
    uiToolBar*		manTB()			{ return mantb_; }
    int			manActionID(uiODApplMgr::ObjType) const;
			//! To get access to button in Manage ToolBar
    uiToolBar*		pluginTB();
    uiToolBar*		customTB(const char*);
    MeasureToolMan*	measureToolMan()	{ return measuretoolman_; }

			// Probably not needed by plugins
    void		updateStereoMenu();
    void		updateViewMode(bool);
    void		updateAxisMode(bool);
    bool		isSoloModeOn() const;
    void		enableMenuBar(bool);
    void		enableActButton(bool);
    void		setCameraPixmap(bool isperspective);
    void		insertNewSceneItem(uiAction*,int id);
    void		insertNewSceneItem(uiMenu*);
    void		updateSceneMenu();

    static int		ask2D3D(const uiString& txt,int res2d=2,int res3d=3,
				int rescncl=0);

    Notifier<uiODMenuMgr> dTectTBChanged;
    Notifier<uiODMenuMgr> dTectMnuChanged;

protected:

			uiODMenuMgr(uiODMain*);
			~uiODMenuMgr();

    void		initSceneMgrDepObjs(uiODApplMgr*,uiODSceneMgr*);

    uiODMain&		appl_;
    uiODHelpMenuMgr*	helpmgr_			= nullptr;

    uiMenu*		surveymnu_;
    uiMenu*		sessionmnu_			= nullptr;
    uiMenu*		analmnu_;
    uiMenu*		analwellmnu_;
    uiMenu*		procmnu_;
    uiMenu*		procwellmnu_;
    uiMenu*		scenemnu_;
    uiMenu*		viewmnu_;
    uiMenu*		utilmnu_;
    uiMenu*		impmnu_;
    uiMenu*		expmnu_;
    uiMenu*		manmnu_;
    uiMenu*		preloadmnu_;
    uiMenu*		helpmnu_;
    uiMenu*		settmnu_;
    uiMenu*		langmnu_			= nullptr;
    uiMenu*		toolsmnu_;
    uiMenu*		installmnu_;
    uiMenu*		csoitm_;
    uiODLangMenuMgr*	langmnumgr_ = nullptr;
    ObjectSet<uiMenu>	impmnus_;
    ObjectSet<uiMenu>	expmnus_;

    uiToolBar*		dtecttb_;
    uiToolBar*		viewtb_;
    uiToolBar*		mantb_;
    uiToolBar*		plugintb_			= nullptr;
    ObjectSet<uiToolBar>	customtbs_;

    uiODFaultToolMan*	faulttoolman_			= nullptr;
    MeasureToolMan*	measuretoolman_			= nullptr;

    void		fillSurveyMenu();
    void		fillImportMenu();
    void		fillExportMenu();
    void		fillManMenu();
    void		fillPreLoadMenu();
    void		fillAnalMenu();
    void		fillProcMenu();
    void		fillSceneMenu();
    void		fillViewMenu();
    void		fillUtilMenu();
    void		addSurveyAction(uiODApplMgr*);
    void		fillDtectTB(uiODApplMgr*);
    void		fillCoinTB(uiODSceneMgr*);
    void		fillManTB();

    void		selectionMode(CallBacker*);
    void		handleToolClick(CallBacker*);
    void		handleViewClick(CallBacker*);
    void		handleClick(CallBacker*);
    void		removeSelection(CallBacker*);
    void		dispColorBar(CallBacker*);
    void		manSeis(CallBacker*);
    void		manHor(CallBacker*);
    void		manBody(CallBacker*);
    void		manProps(CallBacker*);
    void		manFlt(CallBacker*);
    void		manWll(CallBacker*);
    void		manPick(CallBacker*);
    void		manWvlt(CallBacker*);
    void		manStrat(CallBacker*);
    void		manPDF(CallBacker*);
    void		updateDTectToolBar(CallBacker*);
    void		updateDTectMnus(CallBacker*);
    void		toggViewMode(CallBacker*);
    void		defaultTBPos(CallBacker*);
    void		toggleTreeMode(CallBacker*);
    void		keyPressCB(CallBacker*);
    void		keyReleaseCB(CallBacker*);
    void		add2D3DMenuItem(uiMenu&,const char* iconnnm,
					const uiString& menuitmtxt,
					int itmid2d,int itmid3d);
    void		insertAction(uiMenu*,const uiString& txt,int id,
				     const char* iconnm=nullptr);

    uiAction*		stereooffitm_;
    uiAction*		stereoredcyanitm_;
    uiAction*		stereoquadbufitm_;
    uiAction*		stereooffsetitm_;
    uiAction*		lastsceneitm_;
    uiAction*		showtreeitm_				= nullptr;
    int			surveyactionid_				= -1;
    int			axisid_, actviewid_, cameraid_, soloid_;
    int			coltabid_, polyselectid_,viewselectid_,curviewmode_ ;
    int			viewinlid_, viewcrlid_, viewzid_, viewnid_, viewnzid_;
    int			removeselectionid_;
    bool		inviewmode_				= false;

    inline uiODApplMgr&	applMgr()	{ return appl_.applMgr(); }
    inline uiODSceneMgr& sceneMgr()	{ return appl_.sceneMgr(); }

    void		showLogFile();
    void		showFirewallProcDlg();
    void		mkViewIconsMnu();
    void		addIconMnuItems(const BufferStringSet&,uiMenu*);

public:
    void		createFaultToolMan();

    mDeprecated("Use Global(uiTools) add2D3DToolButton")
    int			add2D3DToolButton(uiToolBar&,const char* iconnnm,
				     const uiString& tooltip,
				     const CallBack& cb2d,const CallBack& cb3d,
				     int itmid2d=-1,int itmid3d=-1);

    mDeprecated("Use Global(uiTools) add2D3DMenuItem")
    void		add2D3DMenuItem(uiMenu&,const char* iconnnm,
				     const uiString& menuitmtxt,
				     const CallBack& cb2d,const CallBack& cb3d,
				     int itmid2d=-1,int itmid3d=-1);

private:
			struct ManageActionIDSet
			{
			    int seisid_=-1, horid_=-1, fltid_=-1, wllid_=-1,
				pickid_=-1, bodyid_=-1, wvltid_=-1, stratid_=-1;
			};

    ManageActionIDSet	manids_;
};
