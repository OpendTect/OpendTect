/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vispolygonoffset.h"
#include "visbackend.h"

namespace visBase
{
PolygonOffset::PolygonOffset()
{
    mode_ = (unsigned int)On;
}


const char* PolygonOffset::backendKey() const
{
    return sKeyOSGBackend();
}


void PolygonOffset::setMode( unsigned int modevalue )
{
    mode_ =  modevalue;
}

} // namespace visBase
