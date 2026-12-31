#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiwellattribmod.h"

#include "uigroup.h"
#include "uiflatviewer.h"
#include "welltiedata.h"
#include "uistring.h"

class FlatDataPack;
class SeisTrc;
class SeisTrcBuf;
class SeisTrcBufDataPack;
class uiFuncDispBase;
class uiGroup;
class uiLabel;
class uiLineItem;
class uiPolyLineItem;
class uiTextItem;
class uiToolButton;
class uiWellDisplayControl;
class uiWellLogDisplay;

namespace Well
{
    class Data;
    class Marker;
}

namespace WellTie
{

class Setup;

mExpClass(uiWellAttrib) uiTieView : public CallBacker
{ mODTextTranslationClass(uiTieView);
public:
				uiTieView(uiParent*,uiFlatViewer*,const Data&);
				~uiTieView();

    void			fullRedraw();
    void			drawUserPicks();
    void			redrawViewer();
    void			redrawViewerAuxDatas();
    void			redrawLogsAuxDatas();

    void			setNrTrcs(int);
    int				nrTrcs() const		{ return nrtrcs_; }

    void			setSEGPositivePolarity(bool);

    void			enableCtrlNotifiers(bool);

    ObjectSet<uiWellLogDisplay>& logDisps() { return logsdisp_; }
    uiGroup* displayGroup()      { return logdispgrp_; }

    Notifier<uiTieView>		infoMsgChanged;

protected:

    uiFlatViewer*		vwr_;
    uiParent*			parent_;
    ObjectSet<uiWellLogDisplay> logsdisp_;
    uiWellDisplayControl*	wellcontrol_ = nullptr;

    const DispParams&		params_;
    const Data&			data_;
    const StepInterval<float>	zrange_;
    const TypeSet<Marker>&	seispickset_;
    const TypeSet<Marker>&	synthpickset_;
    SeisTrcBuf&			trcbuf_;
    SeisTrcBufDataPack*		seisdp_ = nullptr;
    int				nrtrcs_ = 5;
    bool			segpospolarity_ = true;
    RefMan<FlatDataPack>	fdp_;

    ObjectSet<FlatView::AuxData> userpickauxdatas_;
    ObjectSet<FlatView::AuxData> wellmarkerauxdatas_;
    ObjectSet<FlatView::AuxData> horauxdatas_;
    ObjectSet<uiTextItem>	hortxtnms_;
    ObjectSet<uiTextItem>	mrktxtnms_;
    uiPolyLineItem*		checkshotitm_ = nullptr;
    uiGroup*			logdispgrp_;

    uiLineItem*			linelog1_;
    uiLineItem*			linelog2_;
    uiLineItem*			lineseis_;

    void		drawLog(const char*,bool,int,bool);
    void		drawTraces();
    void		drawUserPicks(const TypeSet<Marker>&,bool);
    void		drawMarker(FlatView::AuxData*,bool,float);
    void		drawViewerWellMarkers();
    void		drawLogDispWellMarkers();
    void		initFlatViewer();
    void		initLogViewers();
    void		initWellControl();
    void		loadHorizons();
    void		drawHorizons();
    void		setLogsRanges(Interval<float>);
    void		setLogsParams();
    void		setUdfTrc(SeisTrc&) const;
    void		setDataPack();
    void		setInfoMsg(CallBacker*);
    void		zoomChg(CallBacker*);
    void		mouseMoveCB(CallBacker*);
};



mExpClass(uiWellAttrib) uiCrossCorrView : uiGroup
{ mODTextTranslationClass(uiCrossCorrView);
public:

			uiCrossCorrView(uiParent*,const Data&);
			~uiCrossCorrView();

    void		set(const Data::CorrelData&);
    void		draw();

protected:

    uiLabel*		lbl_;
    uiFuncDispBase*	disp_;
    uiToolButton*	fillbut_;
    TypeSet<float>	vals_;
    float		lag_;
    float		coeff_;
    const Data&		data_;

    void		fillChgCB(CallBacker*);
};

} // namespace WellTie
