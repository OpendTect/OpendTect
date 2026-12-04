/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vismarkerset.h"
#include "iopar.h"
#include "survinfo.h"
#include "vistransform.h"
#include "vismaterial.h"
#include <math.h>

namespace visBase
{
void MarkerSet::setMarkerStyle( const MarkerStyle3D& ms )
{
    setType( ms.type_ );
    setScreenSize( (float) ms.size_ );
}


MarkerStyle3D::Type MarkerSet::getType() const
{
    return markerstyle_.type_;
}


void MarkerSet::setPixelDensity( float dpi )
{
    VisualObjectImpl::setPixelDensity( dpi );

    if ( dpi==pixeldensity_ )
	return;

    pixeldensity_ = dpi;
    setScreenSize( markerstyle_.size_ ); //Force update
}


void MarkerSet::doFaceCamera(bool yn)
{
    setAutoRotateMode( yn ? ROTATE_TO_CAMERA : NO_ROTATION );
}


const mVisTrans* MarkerSet::getDisplayTransformation() const
{
    return displaytrans_.ptr();
}


int MarkerSet::findClosestMarker( const Coord3& tofindpos,
				  const bool scenespace ) const
{
    double minsqdist = mUdf(double);
    int minidx = -1;
    for ( int idx=0; idx<coords_->size(); idx++ )
    {
	const double sqdist = tofindpos.sqDistTo(
				    coords_->getPos( idx,scenespace ) );
	if ( sqdist<minsqdist )
	{
	    minsqdist = sqdist;
	    minidx = idx;
	}
    }
    return minidx;
}


int MarkerSet::findMarker( const Coord3& tofindpos, const Coord3& eps,
			   const bool scenespace ) const
{
    int minidx = findClosestMarker( tofindpos, scenespace );
    if( minidx == -1 )
	return minidx;

    const Coord3 findedpos = coords_->getPos( minidx, scenespace );
    if ( findedpos.isSameAs(tofindpos,eps) )
	return minidx;

    return -1;
}


int MarkerSet::size() const
{
    if ( coords_ )
	return coords_->size();

    return 0;
}


} // namespace visBase
