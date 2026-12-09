/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visshapepart.h"


mImplFactory1Param( visBase::ShapePart, visBase::VertexShape&,
		    visBase::ShapePart::factory )


visBase::ShapePart::ShapePart( VertexShape& owner )
    : owner_(owner)
{
}


visBase::ShapePart::~ShapePart()
{
}


visBase::ShapePart* visBase::ShapePart::create( VertexShape& shape,
						const char* backendkey )
{
    return factory().create( backendkey, shape );
}
