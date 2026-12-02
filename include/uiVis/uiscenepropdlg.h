#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivismod.h"

#include "ui3dviewerbase.h"
#include "uidialog.h"
#include "uiosgutil.h"
#include "uistring.h"

#include "color.h"
#include "fontdata.h"
#include "trckeyzsampling.h"
#include "vissurvscene.h"

class uiCheckBox;
class uiColorInput;
class uiGenInput;
class uiGenInputDlg;
class uiSlider;

namespace visSurvey { class Scene; }

/*! Dialog for scene properties. */

mExpClass(uiVis) uiScenePropertyDlg : public uiDialog
{ mODTextTranslationClass(uiScenePropertyDlg);
public:
			uiScenePropertyDlg(uiParent*,
				const ObjectSet<ui3DViewerBase>&,int);
			~uiScenePropertyDlg();

private:

    void		updateScene(visSurvey::Scene*);
    void		updateCB(CallBacker*);
    void		updateExtras(ui3DViewerBase&);
    void		updateSensitivity();
    void		setOffsetCB(CallBacker*);
    void		selAnnotFontCB(CallBacker*);
    void		setAnnotScaleCB(CallBacker*);
    bool		rejectOK(CallBacker*) override;
    bool		acceptOK(CallBacker*) override;

    const ObjectSet<ui3DViewerBase>& viewers_;
    int				curvwridx_;
    WeakPtr<visSurvey::Scene>	scene_;
    bool			hadsurveybox_	= true;
    bool			hadannot_	= true;
    bool			hadannotscale_	= true;
    bool			hadannotgrid_	= true;
    bool			hadanimation_	= true;
    OD::WheelMode		wheeldisplaymode_;
    bool			hadgradient_	= false;
    OD::AxesStyle		hadaxesstyle_	= OD::AxesStyle::Classic;
    bool			hadwheelgrow_	= false;
    OD::WheelStyle		hadwheelstyle_	= OD::WheelStyle::Classic;
    OD::Color			oldbgcolor_	= OD::Color::Anthracite();
    float			oldmarkersize_	= 5;
    OD::Color			oldmarkercolor_ = OD::Color::White();
    OD::Color			annotcolor_	= OD::Color::White();
    float			oldfactor_;
    float			oldunits_;
    FontData			oldfont_;
    TrcKeyZSampling		oldscale_;
    bool			scalechanged_	= false;
    static bool			savestatus_;

    uiCheckBox*			annotfld_;
    uiCheckBox*			annotscalefld_;
    uiCheckBox*			annotgridfld_;
    uiCheckBox*			survboxfld_;
    uiColorInput*		bgcolfld_;
    uiSlider*			markersizefld_;
    uiColorInput*		markercolfld_;
    uiColorInput*		annotcolfld_;
    uiGenInputDlg*		separationdlg_	= nullptr;
    uiCheckBox*			animationfld_	= nullptr;
    uiGenInput*			wheelmodefld_;
    uiCheckBox*			gradientfld_	= nullptr;
    uiGenInput*			axesstylefld_	= nullptr;
    uiCheckBox*			wheelgrowfld_	= nullptr;
    uiGenInput*			wheelstylefld_	= nullptr;
};
