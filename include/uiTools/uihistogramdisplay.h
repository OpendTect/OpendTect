#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitoolsmod.h"

#include "datapack.h"
#include "uifunctiondisplay.h"

class uiObjectItem;
class uiPixmapItem;
class uiToolButton;
template <class T> class Array2D;
template <class T> class Array3D;
namespace ColTab { class Sequence; }
namespace Stats { template <class T> class ParallelCalc; }

class DataPointSet;

/*!\brief Base class for histogram displays. Calculates the histogram and the
  statistics of the data, subclasses do the drawing. All positions along the
  horizontal axis are data values. */

mExpClass(uiTools) uiHistogramDisplayBase
{ mODTextTranslationClass(uiHistogramDisplayBase);
public:
    virtual			~uiHistogramDisplayBase();

    uiFuncDispBase&		plot()			{ return plot_; }
    const uiFuncDispBase&	plot() const		{ return plot_; }

    void			setEmpty();
    bool			setDataPack(const DataPack&,int version=0);
    mDeprecated("Use setDataPack")
    bool			setDataPackID(const DataPackID&,
					      const DataPackMgr::MgrID&,
					      int version=0);
    void			setData(const float*,od_int64 sz);
    void			setData(const Array2D<float>*);
    void			setData(const Array3D<float>*);
    void			setData(const LargeValVec<float>&);

    void			useDrawRange(bool yn);
    const Interval<float>&	getDrawRange() const	{ return mydrawrg_; }
    void			setDrawRange(const Interval<float>&);

    void			setHistogram(const TypeSet<float>&,
					     Interval<float>,int N=-1);

    const Stats::ParallelCalc<float>&	getStatCalc()	{ return rc_; }
    od_int64			nrInpVals() const	{ return nrinpvals_; }
    int				nrClasses() const	{ return nrclasses_; }
    void			setNrClasses(int);
    Geom::PointF		getValueAndCount(const Geom::PointF& pos) const;
    bool			isNearLine(const Geom::PointF& pos,
					   float lineval) const;
    void			putN();

    virtual int			addVerticalLine(const OD::LineStyle&,
						bool draggable=false) = 0;
    virtual void		setVerticalLine(int lineidx,float value) = 0;
    virtual void		setVerticalLineText(int lineidx,
						    const uiString& text,
						    Alignment::HPos) = 0;
    virtual void		setShadedRanges(
				    const TypeSet<Interval<float>>&) = 0;
    virtual void		setColorBar(const ColTab::Sequence&,
					    const Interval<float>& colorrg) = 0;
    virtual void		addButton(uiToolButton*) = 0;

    Notifier<CallBacker>	drawRangeChanged;
    Notifier<CallBacker>	doubleClicked;
    CNotifier<CallBacker,const Geom::PointF&>	mousePressed;
    CNotifier<CallBacker,const Geom::PointF&>	mouseReleased;

protected:
				uiHistogramDisplayBase(CallBacker*,
						       uiFuncDispBase& plot,
						       bool withheader);

    static uiFuncDispBase::Setup getHistogramSetup(
					const uiFuncDispBase::Setup&);

    virtual void		setCornerText(const uiString&) = 0;

    uiFuncDispBase&		plot_;
    Stats::ParallelCalc<float>&	rc_;
    od_int64			nrinpvals_ = 0;
    int				nrclasses_ = 100;
    bool			withheader_;

    Interval<float>		mydrawrg_;
    bool			usemydrawrg_ = false;
    LargeValVec<float>		originaldata_;

    void			updateAndDraw();
    void			updateHistogram();
    void			fillHistogram();
    void			setDataDPS(const DataPointSet&,int dpsidx);
};


mExpClass(uiTools) uiHistogramDisplay : public uiFunctionDisplay
				      , public uiHistogramDisplayBase
{
public:

				uiHistogramDisplay(uiParent*,const Setup&,
						   bool withheader=false);
				~uiHistogramDisplay();

    int				addVerticalLine(const OD::LineStyle&,
						bool draggable=false) override;
    void			setVerticalLine(int lineidx,
						float value) override;
    void			setVerticalLineText(int lineidx,
						    const uiString& text,
						    Alignment::HPos) override;
    void			setShadedRanges(
				    const TypeSet<Interval<float>>&) override;
    void			setColorBar(const ColTab::Sequence&,
				    const Interval<float>& colorrg) override;
    void			addButton(uiToolButton*) override;

    void			draw() override;

protected:

    struct VerticalLine
    {
	uiLineItem*		lineitem_ = nullptr;
	uiTextItem*		textitem_ = nullptr;
	Alignment::HPos		textside_ = Alignment::Left;
	float			value_ = mUdf(float);
    };

    ObjectSet<uiRectItem>	baritems_;
    ObjectSet<uiRectItem>	shadeitems_;
    ObjectSet<uiPixmapItem>	colbaritems_;
    ObjectSet<uiLineItem>	colbarlines_;
    ObjectSet<VerticalLine>	verticallines_;
    uiTextItem*			corneritem_ = nullptr;
    uiObjectItem*		buttonitem_ = nullptr;

    TypeSet<Interval<float>>	shadedrgs_;
    ColTab::Sequence&		colbarseq_;
    Interval<float>		colbarcolorrg_ = Interval<float>::udf();

    void			setCornerText(const uiString&) override;
    void			drawData() override;
    void			drawVerticalLine(VerticalLine&);
    void			drawShadedRanges();
    void			drawColorBar();
    void			drawButton();

    void			mousePressedCB(CallBacker*);
    void			mouseReleasedCB(CallBacker*);
    void			doubleClickedCB(CallBacker*);
};
