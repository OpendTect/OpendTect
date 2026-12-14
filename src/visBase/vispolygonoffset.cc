/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vispolygonoffset.h"
#include "stringview.h"
#include "visbackend.h"

mCreateNodeStateEntry( visBase::PolygonOffset )

namespace visBase
{

PolygonOffset::PolygonOffset( const char* backendkey )
    : backendkey_(backendkey)
{
    mode_ = (unsigned int)On;
}


PolygonOffset::~PolygonOffset()
{
}


const char* PolygonOffset::backendKey() const
{
    return backendkey_.buf();
}


void PolygonOffset::setMode( unsigned int modevalue )
{
    mode_ =  modevalue;
}

} // namespace visBase
