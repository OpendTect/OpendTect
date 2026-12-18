#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitoolsmod.h"

#include "draw.h"
#include "statdirdata.h"
#include "uigeom.h"

class NotifierAccess;
class uiObject;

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
    virtual void		setData(const Stats::DirectionalData&) = 0;
    virtual Setup&		setup() = 0;
    virtual const Stats::DirectionalData& data() const = 0;
    virtual void		setNrEquicircles(int) = 0;
    virtual void		showColTabItem(bool) = 0;
    virtual void		showScaleItem(bool) = 0;
    virtual void		setHighlighted(const TypeSet<int>&) = 0;
    virtual int			curSector() const = 0;
    virtual void		getMousePosInfo(int& count,float& angle,
						float& pos) = 0;
				//<! Info at the last mouse position
    virtual const NotifierAccess& sectorPickedNotifier() = 0;
    virtual const NotifierAccess& mouseMovedNotifier() = 0;

protected:
				uiDirectionalPlotBase();
};
