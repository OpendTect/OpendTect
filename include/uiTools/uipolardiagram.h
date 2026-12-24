#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitoolsmod.h"
#include "uigraphicsview.h"

class uiCircleItem;
class uiLineItem;
class uiMarkerItem;
class uiTextItem;

/*!\brief Base class for polar diagrams setting an azimuth and a dip */

mExpClass(uiTools) uiPolarDiagramBase
{
public:
    virtual			~uiPolarDiagramBase();

    void			setValues(float azimuth,float dip);
				//<! Angles in user degrees
    void			getValues(float* azimuth,float* dip) const;
    virtual uiObject*		uiobj() = 0;

    Notifier<CallBacker>	valueChanged;

protected:
				uiPolarDiagramBase(CallBacker*);

    virtual void		showValues() = 0;
				//<! Show azimuth_ and dip_ on screen

    float			azimuth_	= 0.f;
				//<! User degrees
    float			dip_		= 90.f;
				//<! Degrees
};


/*!
\brief Displays a polar diagram which can be used to set the azimuth and the dip
by gyrating the pointer. Azimuth is set by circular motion while dip is set
by linear motion towards or away from the center.
*/

mExpClass(uiTools) uiPolarDiagram : public uiGraphicsView
				   , public uiPolarDiagramBase
{ mODTextTranslationClass(uiPolarDiagram);
public:

				uiPolarDiagram(uiParent*);
				~uiPolarDiagram();

    uiObject*			uiobj() override	{ return this; }

protected:

    void			showValues() override	{ updatePointer(); }

    void			draw();
    void			drawCircles();
    void			drawSegments();
    void			drawPointer();
    void			updatePointer();
    void            	    	mouseEventCB(CallBacker*);
    void            	    	reSizedCB(CallBacker*);

    uiPoint			center_;
    int				radius_;

    ObjectSet<uiCircleItem>	circleitms_;
    ObjectSet<uiLineItem>	segmentitms_;
    uiMarkerItem*		pointeritm_;
    ObjectSet<uiTextItem>	azimuthtextitms_;
    ObjectSet<uiTextItem>	diptextitms_;

};
