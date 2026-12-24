#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitoolsmod.h"
#include "uigraphicsview.h"
#include "uidirectionalplotbase.h"
#include "statdirdata.h"
#include "draw.h"

class uiTextItem;
class uiLineItem;
class uiCircleItem;
class uiColTabItem;
class uiCurvedItem;
class uiMarkerItem;
class uiGraphicsItem;
class uiGraphicsItemGroup;
namespace ColTab { class Sequence; }

/*!\brief creates a directional plot: Rose diagrams and more.
  See uiDirectionalPlotBase for the plot types. */

mExpClass(uiTools) uiDirectionalPlot : public uiGraphicsView
				      , public uiDirectionalPlotBase
{ mODTextTranslationClass(uiDirectionalPlot)
public:

				uiDirectionalPlot(uiParent*,const Setup&);
				~uiDirectionalPlot();

    uiObject*			uiobj() override	{ return this; }
    using uiDirectionalPlotBase::setData;
    void			setData(const float*,int);	//!< Rose dgrm
    int				size() const	{ return nrSectors(); }

    void			setColTab(const char* nm);
    void			showColTabItem(bool) override;
    void			showScaleItem(bool) override;

    using uiDirectionalPlotBase::setHighlighted;
    void			setHighlighted(int);

    const NotifierAccess&	mouseMovedNotifier() override;

protected:

    void			dataChanged() override	{ draw(); }
    void			highlightChanged() override { drawData(); }
    bool			getMousePolarPos(float& relr,
						 float& azimuth) override;

    uiPoint			center_;
    int				radius_				= 0;
    const ColTab::Sequence*	colseq_				= nullptr;

    uiGraphicsItemGroup&	sectorlines_;
    uiCircleItem*		outercircleitm_			= nullptr;
    uiCurvedItem*		selsectoritem_			= nullptr;
    uiTextItem*			hdrannotitm1_			= nullptr;
    uiTextItem*			hdrannotitm2_			= nullptr;
    ObjectSet<uiCircleItem>	equicircles_;
    ObjectSet<uiTextItem>	dirtxtitms_;
    ObjectSet<uiLineItem>	dirlnitms_;
    uiGraphicsItemGroup&	markeritems_;
    uiGraphicsItemGroup&	curveitems_;
    uiLineItem*			scalelineitm_			= nullptr;
    uiMarkerItem*		scalestartptitem_		= nullptr;
    uiCurvedItem*		scalearcitm_			= nullptr;
    uiTextItem*			scaleannotitm_			= nullptr;
    uiTextItem*			scalestartitm_			= nullptr;
    uiTextItem*			scalestopitm_			= nullptr;
    uiColTabItem*		coltabitm_			= nullptr;

    void			mouseRelease(CallBacker*);
    void			reSized(CallBacker*);

    void			draw();
    void			drawGrid();
    void			drawData();
    void			drawScatter();
    void			drawVals();
    void			drawRose();
    void			drawSelection();
    uiCurvedItem*		drawSectorPart(int,Interval<float>,OD::Color);
    void			drawSectorParts(bool);

    void			drawAnnot();
    void			drawDirAnnot();
    void			drawHeader();
    void			drawScale();
    void			drawColTab();

    uiPoint			dataUIPos(float r,float ang) const;
    uiPoint			usrUIPos(float r,float ang) const;

};
