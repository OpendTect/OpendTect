#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiemattribmod.h"
#include "uidialog.h"
#include "emposid.h"

namespace EM { class EMObject; class Horizon2D; }
class uiSeis2DMultiLineSel;
class uiHorizonParSel;
class uiGenInput;
class uiCheckBox;

mExpClass(uiEMAttrib) uiHor2DFrom3DDlg : public uiDialog
{ mODTextTranslationClass(uiHor2DFrom3DDlg);
public:
    				uiHor2DFrom3DDlg(uiParent*);
				~uiHor2DFrom3DDlg();

    bool			doDisplay() const;
    const TypeSet<EM::ObjectID>& getEMObjIDs() const	  { return emobjids_; }

protected:
    uiSeis2DMultiLineSel*	linesetinpsel_;
    uiHorizonParSel*		hor3dselfld_;
    uiGenInput*			hor2dnmfld_;
    uiCheckBox*			displayfld_;
    TypeSet<EM::ObjectID>	emobjids_;
    RefObjectSet<EM::EMObject>	emobjs_;

    bool			checkOutNames(BufferStringSet&) const;
    bool			checkFlds();
    bool			acceptOK(CallBacker*) override;

};
