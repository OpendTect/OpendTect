#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "visaxespart.h"

#include <osg/ref_ptr>
#include <osgGeo/AxesNode>


namespace visBase
{

mExpClass(visOSG) OSGAxesPart : public AxesPart
{
public:
    static void			initClass();
				//!< Registers the OSG axes part creator

    void			setRadius(float) override;
    float			getRadius() const override;
    void			setLength(float) override;
    float			getLength() const override;
    void			setPosition(float,float) override;
    void			setSize(float,float) override;
    void			setAnnotationColor(const OD::Color&) override;
    void			setAnnotationTextSize(float) override;
    void			setAnnotationFont(const FontData&) override;
    void			setPrimaryCamera(Camera*) override;

protected:
				OSGAxesPart(Axes&);
				~OSGAxesPart();

private:
    static AxesPart*		createPart(Axes&);

    osg::ref_ptr<osgGeo::AxesNode>	node_;
};

} // namespace visBase
