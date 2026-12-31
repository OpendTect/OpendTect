#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitoolsmod.h"
#include "uidialog.h"
#include "uistring.h"

template <class T> class Array2D;
class BufferStringSet;
class uiFuncDispBase;
class uiGenInput;
class uiSlider;
class uiSpinBox;

mExpClass(uiTools) uiVariogramDlg : public uiDialog
{ mODTextTranslationClass(uiVariogramDlg);
public:
				uiVariogramDlg(uiParent*,bool);
				~uiVariogramDlg();

    int				getMaxRg() const;
    int				getStep() const;
    int				getFold() const;

protected:

    uiSpinBox*			maxrgfld_;
    uiSpinBox*			stepfld_;
    uiSpinBox*			foldfld_;
    void			stepChgCB(CallBacker*);

};


mExpClass(uiTools) uiVariogramDisplay : public uiDialog
{ mODTextTranslationClass(uiVariogramDisplay);
public:
				uiVariogramDisplay(
					uiParent*,
					const Array2D<float>& data,
					const Array2D<float>& axes,
					const BufferStringSet& labels,
					int maxrg,bool ishor);
				~uiVariogramDisplay();

protected:

    const Array2D<float>&	data_;
    const Array2D<float>&	axes_;
    const float			maxrg_;

    uiFuncDispBase*		disp_;
    uiGenInput*			labelfld_;
    uiGenInput*			typefld_;
    uiSlider*			rangefld_;
    uiSlider*			sillfld_;

    float			getMaxValue(int icomp) const;

    void			labelChangedCB(CallBacker*);
    void			modelChangedCB(CallBacker*);
};
