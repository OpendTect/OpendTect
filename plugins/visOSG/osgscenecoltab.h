#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "visbackend.h"
#include "visobject.h"
#include "visscenecoltab.h"

namespace osgGeo { class ScalarBar; }


namespace visBase
{

/*!\brief OSG scene color bar. */

mExpClass(visOSG) OSGSceneColTab : public VisualObjectImpl
				 , public SceneColTabBase
{ mODTextTranslationClass(OSGSceneColTab);
public:
    static RefMan<OSGSceneColTab>	create();

    const char*		getClassName() const override;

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
			OSGSceneColTab();
			~OSGSceneColTab();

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

private:
			mOD_DisableCopy(OSGSceneColTab)
};

} // namespace visBase
