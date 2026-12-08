#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "osgnodestate.h"
#include "visbackend.h"
#include "vispolygonoffset.h"

namespace osg { class PolygonOffset; }


namespace visBase
{

mExpClass(visOSG) OSGPolygonOffset : public PolygonOffset, public OSGNodeState
{
public:
			mDefaultFactoryInstantiation1Param( PolygonOffset,
				OSGPolygonOffset, const char*,
				sKeyOSGBackend(), ::toUiString("OSG") )

    void		attach(DataObject*) override;
    void		detach(DataObject*) override;

    void		setFactor(float) override;
    float		getFactor() const override;
    void		setUnits(float) override;
    float		getUnits() const override;

    osg::PolygonOffset*	osgPolygonOffset()		{ return offset_; }

protected:
			explicit OSGPolygonOffset(const char* backendkey);
			~OSGPolygonOffset();

    void		applyAttribute(osg::StateSet*,
				       osg::StateAttribute*) override;

private:
    osg::PolygonOffset*	offset_		= nullptr;
};

} // namespace visBase
