#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visobject.h"
#include "coltabsequence.h"

class FontData;
class VisColorTab;

namespace ColTab { class MapperSetup; }

namespace osg { class Geode; }
namespace osgGeo { class ScalarBar; }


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
    virtual			~SceneColTabBase()			{}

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


mExpClass(visBase) SceneColTab : public VisualObjectImpl
			       , public SceneColTabBase
{ mODTextTranslationClass(SceneColTab);
public:
    static RefMan<SceneColTab> create();
			mCreateDataObj(SceneColTab);

    void		setPos(Pos) override;
    Pos			getPos() const override		{ return pos_; }

    void		setWindowSize(int winx, int winy);

    void		setOrientation(bool horizontal);
    bool		getOrientation() const override	{ return horizontal_; }

    void		setAnnotFont(const FontData&) override;

    void		setColTabSequence(const ColTab::Sequence&) override;
    void		setColTabMapperSetup(
				const ColTab::MapperSetup&) override;
    void		setLegendColor(const OD::Color&) override;

    bool		turnOn(bool) override;
    bool		isOn() const override;
    void		setSize(int width,int height) override;
    Geom::Size2D<int>	getSize() const override;
    void		getSizeLimits(bool horizontal,Interval<int>& width,
				      Interval<int>& height) const override;

    int			getLabelCharSize();

    int			getMinLabelWidth();
    int			getMinLabelHeight();

    void		setPixelDensity(float dpi) override;

    const ColTab::Sequence& getColTabSequence() const override
							{ return sequence_; }
    bool		isSeqFlipped() const override	{ return flipseq_; }
    const Interval<float>& getRange() const override	{ return rg_; }
    int			getNumLabels();

protected:
			~SceneColTab();
    void		updateSequence();
    void		setPos(float x, float y);
    void		setNumLabels(int numoflbls);

    osgGeo::ScalarBar*	osgcolorbar_;
    ColTab::Sequence	sequence_;
    Interval<float>	rg_;
    Pos			pos_		= Pos::Bottom;
    bool		flipseq_	= false;
    bool		horizontal_	= false;
    int			width_		= 20;
    int			height_		= 500;
    float		aspratio_	= 1.f;
    int			winx_		= 100;
    int			winy_		= 100;
    float		pixeldensity_;
    int			fontsize_	= 18;
};

} // namespace visBase
