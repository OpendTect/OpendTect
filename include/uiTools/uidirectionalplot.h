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
    void			setData(const Stats::DirectionalData&) override;
    void			setData(const float*,int);	//!< Rose dgrm
    Stats::DirectionalData::Setup& dataSetup()	{ return data_.setup_; }

    Setup&			setup() override	{ return setup_; }
    const Stats::DirectionalData& data() const override	{ return data_; }

    int				nrSectors() const { return data().size(); }
    int				size() const	{ return nrSectors(); }
    float			angle( int s ) const { return data_.angle(s); }

    Notifier<uiDirectionalPlot>	sectorPicked;
    int				curSector() const override
				{ return cursector_; }
    int				selSector() const { return selsector_; }
    void			setSelectedSector( int i )
						{ selsector_ = i; }

    void			setColTab(const char* nm);
    void			showColTabItem(bool) override;
    void			showScaleItem(bool) override;

    void			setNrEquicircles(int) override;
    void			getMousePosInfo(int& count,float& angle,
						float& pos) override;

    void			setHighlighted(const TypeSet<int>&) override;
    void			setHighlighted(int);

    const NotifierAccess&	sectorPickedNotifier() override
				{ return sectorPicked; }
    const NotifierAccess&	mouseMovedNotifier() override;

protected:

    Setup			setup_;
    Stats::DirectionalData	data_;
    TypeSet<int>		highlightidxs_;

    bool			isempty_			= true;
    Interval<float>		posrg_;
    Interval<float>		valrg_;
    int				maxcount_			= 0;
    int				nrequicircles_			= 3;
    uiPoint			center_;
    int				radius_;
    int				cursector_			= -1;
    int				selsector_			= -1;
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

    void			gatherInfo();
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
