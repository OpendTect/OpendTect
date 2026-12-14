#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivismod.h"

#include "uidialog.h"
#include "vissurvscene.h"
#include "vistopbotimage.h"

class uiSurvTopBotImageGrp;


/*! sets the top and/or bottom images. */

mExpClass(uiVis) uiSurvTopBotImageDlg : public uiDialog
{ mODTextTranslationClass(uiSurvTopBotImageDlg);
public:
			uiSurvTopBotImageDlg(uiParent*,visSurvey::Scene&);
			~uiSurvTopBotImageDlg();

protected:

    RefMan<visSurvey::Scene>	getScene() const;	// Composition
    WeakPtr<visBase::Scene>	scene_;	// Composition

    uiSurvTopBotImageGrp*	topfld_;
    uiSurvTopBotImageGrp*	botfld_;

    void			newImage(bool istop,const MultiID&);
    void			setOn(bool istop,bool yn);
    void			setZ(bool istop,float z);
    void			setTransparency(bool istop,float tp);
    RefMan<visBase::TopBotImage> getImage(bool istop);
    visBase::TopBotImageBase*	getImageBase(bool istop) const;

    friend class	uiSurvTopBotImageGrp;

};
