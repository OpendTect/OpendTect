/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visvolorthoslice.h"
#include "iopar.h"
#include "visdepthtabplanedragger.h"
#include "vistexturechannels.h"
#include "vistexturerect.h"

mCreateBackendFactoryEntry( visBase::OrthogonalSlice );

namespace visBase
{
OrthogonalSlice::OrthogonalSlice( const char* backendkey )
    : VisualObjectImpl( backendkey, false )
    , motion(this)
{
    ref();
    slice_ = TextureRectangle::create( backendKey() );
    dragger_ = DepthTabPlaneDragger::create( backendKey() );
    dragger_->setMaterial( nullptr );
    dragger_->removeScaleTabs();
    mAttachCB( dragger_->motion, OrthogonalSlice::draggerMovementCB );
    addChild( dragger_.ptr() );
    addChild( slice_.ptr() );

    slice_->swapTextureAxes();
    slice_->setPickable( false );

    for ( int dim=0; dim<3; dim++ )
	slicenr_[dim] = 0;

    unRefNoDelete();
}


OrthogonalSlice::~OrthogonalSlice()
{
    detachAllNotifiers();
}


void OrthogonalSlice::setVolumeDataSize(int xsz, int ysz, int zsz)
{
    xdatasz_ = xsz; ydatasz_ = ysz; zdatasz_ = zsz;
    draggerMovementCB(0);
}


void OrthogonalSlice::setSpaceLimits( const Interval<float>& x,
				      const Interval<float>& y,
				      const Interval<float>& z )
{
    dragger_->setSpaceLimits( x, y, z );
    dragger_->setCenter( Coord3(x.center(),y.center(),z.center()) );
    dragger_->setSize( Coord3(x.width(),y.width(),z.width()) );
    draggerMovementCB(0);
}


void OrthogonalSlice::setCenter( const Coord3& newcenter, bool alldims )
{
    dragger_->setCenter( newcenter, alldims );
    draggerMovementCB(0);
}


DepthTabPlaneDragger* OrthogonalSlice::getDragger()
{
    return dragger_.ptr();
}


const DepthTabPlaneDragger* OrthogonalSlice::getDragger() const
{
    return dragger_.ptr();
}


int OrthogonalSlice::getDim() const
{ return curdim_; }


void OrthogonalSlice::setDim( int dim )
{
    if ( dim<0 || dim>2 )
	return;

    applyDim( dim );

    curdim_ = dim;

    dragger_->setDim( dim );
    draggerMovementCB( nullptr );
}


void OrthogonalSlice::setSliceNr( int nr, int dim )
{
    if ( dim<0 || dim>2 )
	dim = curdim_;

    if ( dim==curdim_ )
	applySliceNr( nr );

    slicenr_[dim] = nr;
}


float OrthogonalSlice::getPosition() const
{
    int nrslices;
    Interval<float> range;
    getSliceInfo( nrslices, range );

    if ( !nrslices ) return range.center();
    return (float)getSliceNr()/nrslices*range.width()+range.start_;
}


int OrthogonalSlice::getSliceNr( int dim ) const
{ return dim<0 || dim>2 ? slicenr_[dim] : slicenr_[curdim_]; }


NotifierAccess& OrthogonalSlice::dragStart()
{ return dragger_->started; }


NotifierAccess& OrthogonalSlice::dragFinished()
{ return dragger_->finished; }


void OrthogonalSlice::draggerMovementCB( CallBacker* cb )
{
    float draggerpos = (float) dragger_->center()[curdim_];

    int nrslices;
    Interval<float> range;
    getSliceInfo( nrslices, range );
    if ( !nrslices ) return;

    float slicenrf = (draggerpos-range.start_)/range.width()*(nrslices-1);
    int slicenr = mNINT32(slicenrf);
    if ( slicenr>=nrslices ) slicenr=nrslices-1;
    else if ( slicenr<0 ) slicenr=0;

    if ( slicenr != getSliceNr() )
	setSliceNr( slicenr );

    slice_->setCenter( dragger_->center() );
    Coord3 width = dragger_->size();
    width[curdim_] = 0.0;
    slice_->setWidth( width );

    if ( cb )
	motion.trigger();
}


void OrthogonalSlice::getSliceInfo( int& nrslices, Interval<float>& range) const
{
    Interval<float> xrange, yrange, zrange;
    dragger_->getSpaceLimits( xrange, yrange, zrange );

    const int dim = getDim();
    if ( dim == 0 )
    {
	nrslices = xdatasz_;
	range = xrange;
    }
    else if ( dim == 1 )
    {
	nrslices = ydatasz_;
	range = yrange;
    }
    else
    {
	nrslices = zdatasz_;
	range = zrange;
    }
}


void OrthogonalSlice::removeDragger()
{
    if ( dragger_ )
    {
	mDetachCB( dragger_->motion, OrthogonalSlice::draggerMovementCB );
	removeChild( dragger_.ptr() );
	dragger_ = nullptr;
    }
}


void OrthogonalSlice::enablePicking( bool yn )
{
    slice_->setPickable( yn );
}


bool OrthogonalSlice::isPickingEnabled() const
{ return slice_->isPickable(); }


void OrthogonalSlice::setTextureChannels( TextureChannels* channels )
{
    slice_->setTextureChannels( channels );
    setDim( curdim_ );
    setSliceNr( slicenr_[curdim_], curdim_ );
}


TextureChannels* OrthogonalSlice::getTextureChannels()
{
    return slice_->getTextureChannels();
}


void OrthogonalSlice::setDisplayTransformation( const mVisTrans* trans )
{
    slice_->setDisplayTransformation( trans );
    if ( dragger_ )
	dragger_->setDisplayTransformation( trans );
}


const mVisTrans* OrthogonalSlice::getDisplayTransformation() const
{
    return slice_->getDisplayTransformation();
}


} // namespace visBase
