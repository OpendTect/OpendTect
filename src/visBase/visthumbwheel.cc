/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visthumbwheel.h"

#include "stringview.h"
#include "visdataman.h"


mImplFactory( visBase::ThumbWheel, visBase::ThumbWheel::factory )
mCreateFactoryEntry( visBase::ThumbWheel )


visBase::ThumbWheel::ThumbWheel( const char* backendkey )
    : DataObject(backendkey)
    , rotation(this)
{
}


visBase::ThumbWheel::~ThumbWheel()
{
}


void visBase::ThumbWheel::setPosition( bool horizontal, float x, float y,
				       float len, float width, float zval )
{
    const Coord min( horizontal ? x-len/2 : x-width/2,
		     horizontal ? y-width/2 : y-len/2 );
    const Coord max( horizontal ? x+len/2 : x+width/2,
		     horizontal ? y+width/2 : y+len/2 );
    applyShape( horizontal ? 0 : 1, min, max, zval );
}
