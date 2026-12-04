#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivismod.h"
#include "uidialog.h"

class uiSlider;
class ui3DViewerBase;

/*!
\brief Dialog for stereo.
*/

mExpClass(uiVis) uiStereoDlg : public uiDialog
{ mODTextTranslationClass(uiStereoDlg);
public:
			uiStereoDlg(uiParent*,ObjectSet<ui3DViewerBase>&);
			~uiStereoDlg();

protected:

    uiSlider*		sliderfld_;
    ObjectSet<ui3DViewerBase> vwrs_;

    bool		acceptOK(CallBacker*) override;
    void		sliderMove(CallBacker*);
    void		doFinalize(CallBacker*);
};
