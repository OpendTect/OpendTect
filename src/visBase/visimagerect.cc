/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visimagerect.h"
#include "pickset.h"
#include "odimage.h"
#include "viscoord.h"
#include "vismaterial.h"

mCreateBackendFactoryEntry( visBase::ImageRect )

namespace visBase
{

ImageRect::ImageRect( const char* backendkey )
    : VisualObjectImpl( backendkey, true )
{
}


ImageRect::~ImageRect()
{
}


void ImageRect::setPick( const Pick::Location& loc )
{
    setCenterPos( loc.pos() );
    setPlaneRotation( loc.dir().phi );
}


void ImageRect::setCenterPos( const Coord3& pos )
{
    Coord3 newpos;
    Transformation::transform( trans_.ptr(), pos, newpos );
    setPlaneCenter( newpos );
}


void ImageRect::setCornerPos( const Coord3& tl, const Coord3& br )
{
    const Coord3 diff = tl - br;
    setPlaneWidth( diff );
}


void ImageRect::setDisplayTransformation( const mVisTrans* trans )
{
    trans_ = trans;
}


void ImageRect::setRGBImage( const OD::RGBImage& rgbimg )
{
    if ( !rgbimg.getData() )
	return;

    setImage( rgbimg );
}


} // namespace visBase
