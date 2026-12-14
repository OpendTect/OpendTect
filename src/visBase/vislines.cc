/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vislines.h"

mCreateFactoryEntry( visBase::Lines );

namespace visBase
{

Lines::Lines( const char* backendkey )
    : VertexShape( backendkey, Geometry::PrimitiveSet::Lines )
{}


Lines::~Lines()
{}

} // namespace visBase
