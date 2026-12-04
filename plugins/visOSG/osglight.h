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
#include "vislight.h"

namespace osg { class Light; }


namespace visBase
{

mExpClass(visOSG) OSGLight : public Light, public OSGNodeState
{
public:
			mDefaultFactoryInstantiation1Param( Light,
				OSGLight, const char*, sKeyOSGBackend(),
				::toUiString("OSG") )

    void		attach(DataObject*) override;
    void		detach(DataObject*) override;
    void		setLightNum(int) override;
    int			getLightNum() const override;
    void		setDirection(float x,float y,float z) override;
    float		direction(int dim) const override;

protected:
			explicit OSGLight(const char* backendkey);
			~OSGLight();

    void		updateLights() override;
    void		applyAttribute(osg::StateSet*,
				       osg::StateAttribute*) override;

private:
    void		initLight();

    osg::Light*		light_		= nullptr;
};

} // namespace visBase
