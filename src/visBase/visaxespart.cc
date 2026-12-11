/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visaxespart.h"

#include "visaxes.h"


mImplFactory1Param( visBase::AxesPart, visBase::Axes&,
		    visBase::AxesPart::factory )


visBase::AxesPart::AxesPart( Axes& owner )
    : owner_(owner)
{
}


visBase::AxesPart::~AxesPart()
{
}


visBase::AxesPart* visBase::AxesPart::create( Axes& axes,
					      const char* backendkey )
{
    return factory().create( backendkey, axes );
}
