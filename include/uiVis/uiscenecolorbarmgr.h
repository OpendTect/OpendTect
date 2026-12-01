#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivismod.h"
#include "uidialog.h"

class uiGenInput;
class uiSpinBox;
namespace visBase{ class SceneColTabBase; }

mExpClass(uiVis) uiSceneColorbarMgr : public uiDialog
{ mODTextTranslationClass(uiSceneColorbarMgr);
public:
			uiSceneColorbarMgr(uiParent*,visBase::SceneColTabBase*);
			~uiSceneColorbarMgr();

protected:
    visBase::SceneColTabBase* scenecoltab_;
    uiSpinBox*		widthfld_;
    uiSpinBox*		heightfld_;
    uiGenInput*		posfld_;

    void		updateLimits();
    void		sizeChangedCB(CallBacker*);
    void		posChangedCB(CallBacker*);
};
