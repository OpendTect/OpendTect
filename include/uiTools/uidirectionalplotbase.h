#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitoolsmod.h"

#include "draw.h"
#include "notify.h"
#include "statdirdata.h"
#include "uigeom.h"

class uiObject;
namespace ColTab { class Sequence; }

/*!\brief Base class for directional plots: Rose diagrams and more.

  * For Type Rose, the sector part count_ will be used only
  * For Type Scatter, (pos_,val_) are the polar coordinates.
  * For Type Vals, the pos_ will be used as the 'R' of a polar coordinate. The
    'val_' will be used for a color table lookup. If setup_.docount_ the
    coloring will be on count_.

 */

mExpClass(uiTools) uiDirectionalPlotBase
{
public:

    mStruct(uiTools) Setup
    {
	enum Type		{ Rose, Scatter, Vals };
			Setup( Type t=Rose )
			    : type_(t)
			    , circlels_(OD::LineStyle::Solid)
			    , sectorls_(OD::LineStyle::Solid)
			    , equils_(OD::LineStyle::Dot)
			    , markstyle_(MarkerStyle2D::Circle)
			    , hlmarkstyle_(MarkerStyle2D::Square,4,
					   OD::Color::Green())
			    , docount_(false)
			    , curissel_(true)
			    , valcolor_(true)
			    , clipratio_(0.02)
			    , prefsize_(400,400)
			{}
			~Setup()
			{}

	mDefSetupMemb(Type,type)
	mDefSetupMemb(OD::LineStyle,circlels)
	mDefSetupMemb(OD::LineStyle,sectorls)
	mDefSetupMemb(OD::LineStyle,equils)
	mDefSetupMemb(MarkerStyle2D,markstyle)
	mDefSetupMemb(MarkerStyle2D,hlmarkstyle) // Highlight marker style
	mDefSetupMemb(bool,curissel)	// Must clicked sector become selected?
	mDefSetupMemb(bool,docount)	// Show count rather than val_ (Vals)
	mDefSetupMemb(bool,valcolor)	// Use val_ to color (Rose)
	mDefSetupMemb(float,clipratio)	// Vals
	mDefSetupMemb(BufferString,hdrannot)
	mDefSetupMemb(BufferString,nameforpos)
	mDefSetupMemb(BufferString,nameforval)
	mDefSetupMemb(uiSize,prefsize)
    };

    virtual			~uiDirectionalPlotBase();

    virtual uiObject*		uiobj() = 0;
    virtual void		showColTabItem(bool) = 0;
    virtual void		showScaleItem(bool) = 0;
    virtual const NotifierAccess& mouseMovedNotifier() = 0;

    void			setData(const Stats::DirectionalData&);
    void			setNrEquicircles(int);
    void			setHighlighted(const TypeSet<int>&);
    void			setColTab(const ColTab::Sequence& colseq,
					  const Interval<float>& valrg);
    const ColTab::Sequence&	colTabSequence() const	{ return colseq_; }
    const Interval<float>&	colTabRange() const	{ return valrg_; }
    void			getMousePosInfo(int& count,float& angle,
						float& pos);

    Setup&			setup()		{ return setup_; }
    const Stats::DirectionalData& data() const	{ return data_; }
    Stats::DirectionalData::Setup& dataSetup()	{ return data_.setup_; }
    int				nrSectors() const { return data_.size(); }
    float			angle( int s ) const { return data_.angle(s); }
    int				curSector() const { return cursector_; }
    int				selSector() const { return selsector_; }
    void			setSelectedSector( int s )
				{ selsector_ = s; }

    Notifier<CallBacker>	sectorPicked;

protected:
				uiDirectionalPlotBase(CallBacker*,
						      const Setup&);

    virtual void		dataChanged() = 0;
    virtual void		highlightChanged() = 0;
    virtual void		nrEquicirclesChanged()		{}
    virtual bool		getMousePolarPos(float& relr,
						 float& azimuth) = 0;

    void			gatherInfo();
    OD::Color			valColor(float val) const;

    ColTab::Sequence&		colseq_;
    Setup			setup_;
    Stats::DirectionalData	data_;
    TypeSet<int>		highlightidxs_;
    bool			isempty_	= true;
    Interval<float>		posrg_;
    Interval<float>		valrg_;
    int				maxcount_	= 0;
    int				nrequicircles_	= 3;
    int				cursector_	= -1;
    int				selsector_	= -1;
};
