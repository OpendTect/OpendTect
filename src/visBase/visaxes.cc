/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visaxes.h"
#include "color.h"
#include "vistext.h"

namespace visBase
{
Axes::~Axes()
{
}


void Axes::setPixelDensity( float dpi )
{
    if ( dpi==pixeldensity_ )
	return;

    DataObject::setPixelDensity( dpi );
    pixeldensity_ = dpi;
    setAnnotationTextSize( annottextsize_ );
}


void Axes::setMasterCamera( Camera* camera )
{ setPrimaryCamera( camera ); }

} // namespace visBase
