/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visdepthtabplanedragger.h"
#include "dragcontroller.h"
#include "vistransform.h"
#include "position.h"
#include "ranges.h"
#include "iopar.h"
#include "keyenum.h"
#include "mouseevent.h"
#include "survinfo.h"

mCreateFactoryEntry( visBase::DepthTabPlaneDragger );

namespace visBase
{
//=============================================================================


DepthTabPlaneDragger::DepthTabPlaneDragger( const char* backendkey )
    : VisualObjectImpl( backendkey, false )
    , started( this )
    , motion( this )
    , changed( this )
    , finished( this )
{
    ref();
    initOsgDragger();

    centers_ += center(); centers_ += center(); centers_ += center();
    sizes_ += size(); sizes_ += size(); sizes_ += size();

    setDim(dim_);

    for ( int dim=0; dim<3; dim++ )
	dragctrlspacing_[dim].setUdf();

    unRefNoDelete();
}


void DepthTabPlaneDragger::setCenter( const Coord3& newcenter, bool alldims )
{
    centers_[dim_] = newcenter;

    if ( alldims )
    {
	centers_[0] = newcenter;
	centers_[1] = newcenter;
	centers_[2] = newcenter;
    }

    setOsgMatrix( size(), newcenter );
}


void DepthTabPlaneDragger::setSize( const Coord3& scale, bool alldims )
{
    const float abs = scale.abs();
    Coord3 newscale( scale[0] ? scale[0] : abs,
		     scale[1] ? scale[1] : abs,
		     scale[2] ? scale[2] : abs );
    sizes_[dim_] = newscale;

    if ( alldims )
    {
	sizes_[0] = newscale; sizes_[1] = newscale; sizes_[2] = newscale;
    }

    setOsgMatrix( newscale, center() );
}


void DepthTabPlaneDragger::setDim( int newdim )
{
    centers_[dim_] = center();
    sizes_[dim_] = size();

    dim_ = newdim;

    NotifyStopper stopper( changed );
    setSize( sizes_[dim_], false );
    setCenter( centers_[dim_], false );
}


int DepthTabPlaneDragger::getDim() const
{
    return dim_;
}


void DepthTabPlaneDragger::setSpaceLimits( const Interval<float>& x,
					   const Interval<float>& y,
					   const Interval<float>& z )
{
    spaceranges_[0] = x; spaceranges_[1] = y; spaceranges_[2] = z;
}


void DepthTabPlaneDragger::getSpaceLimits( Interval<float>& x,
					   Interval<float>& y,
					   Interval<float>& z ) const
{
    x = spaceranges_[0]; y = spaceranges_[1]; z = spaceranges_[2];
}


void DepthTabPlaneDragger::setWidthLimits( const Interval<float>& x,
					   const Interval<float>& y,
					   const Interval<float>& z )
{
    widthranges_[0] = x; widthranges_[1] = y; widthranges_[2] = z;
}


void DepthTabPlaneDragger::getWidthLimits( Interval<float>& x,
					   Interval<float>& y,
					   Interval<float>& z ) const
{
    x = widthranges_[0]; y = widthranges_[1]; z = widthranges_[2];
}


void DepthTabPlaneDragger::setDisplayTransformation( const mVisTrans* nt )
{
    if ( transform_.ptr() == nt )
	return;

    const Coord3 centerpos = center();
    const Coord3 savedsize = size();

    transform_ = nt;

    setSize( savedsize );
    setCenter( centerpos );
}


const mVisTrans* DepthTabPlaneDragger::getDisplayTransformation() const
{
    return transform_.ptr();
}


void DepthTabPlaneDragger::setDragCtrlSpacing( const StepInterval<float>& x,
		 const StepInterval<float>& y, const StepInterval<float>& z )
{
    dragctrlspacing_[0] = x;
    dragctrlspacing_[1] = y;
    dragctrlspacing_[2]= z;
}


} // namespace visBase
