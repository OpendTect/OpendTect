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
class ui3DViewerBase;

mExpClass(uiVis) uiSceneColorbarMgr : public uiDialog
{ mODTextTranslationClass(uiSceneColorbarMgr);
public:
			uiSceneColorbarMgr(uiParent*,ui3DViewerBase&);
			~uiSceneColorbarMgr();

protected:
    ui3DViewerBase&	viewer_;
    uiSpinBox*		widthfld_;
    uiSpinBox*		heightfld_;
    uiGenInput*		posfld_;

    bool		isHorizontal() const;
    void		updateLimits();
    void		sizeChangedCB(CallBacker*);
    void		posChangedCB(CallBacker*);
};
