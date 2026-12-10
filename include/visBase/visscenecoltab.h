#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "coltabsequence.h"
#include "geometry.h"
#include "ranges.h"

class FontData;

namespace ColTab { class MapperSetup; }


struct ColorBarBounds {
    // Horizontal constraints
    static constexpr int minHorWidth()	    { return 350; }
    static constexpr int maxHorWidth()	    { return 1000; }
    static constexpr int minHorHeight()     { return 20; }
    static constexpr int maxHorHeight()     { return 35; }

    // Vertical constraints
    static constexpr int minVertWidth()     { return 20; }
    static constexpr int maxVertWidth()     { return 80; }
    static constexpr int minVertHeight()    { return 350; }
    static constexpr int maxVertHeight()    { return 800; }
};


namespace visBase
{

/*!\brief What OpendTect needs from a scene color bar. Implemented by
  visBase::SceneColTab (OSG) and ODVsg::SceneColTab (VSG). Each viewer owns
  its own bar; the scene holds it through this class.
  Not reference counted itself: both implementations are SharedObjects. */

mExpClass(visBase) SceneColTabBase
{
public:
				SceneColTabBase();
    virtual			~SceneColTabBase();

    enum Pos			{ Left, Top, Right, Bottom };
    virtual void		setPos(Pos)				= 0;
    virtual Pos			getPos() const				= 0;
    virtual bool		getOrientation() const			= 0;
				//!< True for a bar at the top or the bottom

    virtual void		setSize(int width,int height)		= 0;
    virtual Geom::Size2D<int>	getSize() const				= 0;
    virtual void		getSizeLimits(bool horizontal,
					      Interval<int>& width,
					      Interval<int>& height) const = 0;

    virtual bool		turnOn(bool)				= 0;
    virtual bool		isOn() const				= 0;

    virtual void		setColTabSequence(const ColTab::Sequence&) = 0;
    virtual void		setColTabMapperSetup(
					const ColTab::MapperSetup&)	= 0;
    virtual void		setLegendColor(const OD::Color&)	= 0;
    virtual void		setAnnotFont(const FontData&)		= 0;

    virtual const ColTab::Sequence& getColTabSequence() const	= 0;
    virtual bool		isSeqFlipped() const			= 0;
    virtual const Interval<float>& getRange() const			= 0;
};

} // namespace visBase
