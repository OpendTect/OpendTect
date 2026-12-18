#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "uistring.h"
#include "visbackend.h"
#include "visvolorthoslice.h"

namespace visBase
{

mExpClass(visOSG) OSGOrthogonalSlice : public OrthogonalSlice
{
public:
			mDefaultFactoryInstantiation( OrthogonalSlice,
				OSGOrthogonalSlice, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGOrthogonalSlice();
			~OSGOrthogonalSlice();

    void		applyDim(int dim) override;
    void		applySliceNr(int nr) override;
};

} // namespace visBase
