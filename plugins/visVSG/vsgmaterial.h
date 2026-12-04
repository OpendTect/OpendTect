#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "vismaterial.h"
#include "vsgnodestate.h"
#include "visbackend.h"

#include <vsg/state/material.h>


namespace visBase
{

mExpClass(visVSG) VSGMaterial : public Material, public VSGNodeState
{
public:
			mDefaultFactoryInstantiation( Material, VSGMaterial,
				sKeyVSGBackend(), ::toUiString("VSG") )

    vsg::PhongMaterial	getPhongMaterial(ColorMode) const;

protected:
			VSGMaterial();
			~VSGMaterial();
};

} // namespace visBase
