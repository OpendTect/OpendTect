/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visboxdragger.h"
#include "dragcontroller.h"
#include "vistransform.h"
#include "ranges.h"
#include "iopar.h"
#include "mouseevent.h"
#include "survinfo.h"

namespace visBase
{
void BoxDragger::setCenter( const Coord3& pos )
{
    setOsgMatrix( width(), pos );
}


void BoxDragger::setWidth( const Coord3& scale )
{
    setOsgMatrix( scale, center() );
}


void BoxDragger::setSpaceLimits( const Interval<float>& x,
				 const Interval<float>& y,
				 const Interval<float>& z )
{
    spaceranges_[0] = x; spaceranges_[1] = y; spaceranges_[2] = z;

}


void BoxDragger::setWidthLimits( const Interval<float>& x,
				 const Interval<float>& y,
				 const Interval<float>& z )
{
    widthranges_[0] = x; widthranges_[1] = y; widthranges_[2] = z;
}


void BoxDragger::setDisplayTransformation( const mVisTrans* nt )
{
    if ( transform_.ptr() == nt )
	return;

    const Coord3 oldcenter = center();
    const Coord3 oldwidth = width();

    transform_ = nt;

    setWidth( oldwidth );
    setCenter( oldcenter );
}


const mVisTrans* BoxDragger::getDisplayTransformation() const
{
    return transform_.ptr();
}


void BoxDragger::useInDepthTranslationForResize( bool yn )
{ useindepthtransforresize_ = yn; }


bool BoxDragger::isInDepthTranslationUsedForResize() const
{ return useindepthtransforresize_; }


void BoxDragger::setDragCtrlSpacing( const StepInterval<float>& x,
	const StepInterval<float>& y, const StepInterval<float>& z )
{
    dragctrlspacing_[0] = x;
    dragctrlspacing_[1] = y;
    dragctrlspacing_[2] = z;
}

} // namespace visBase
