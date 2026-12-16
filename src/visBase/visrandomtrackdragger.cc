/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visrandomtrackdragger.h"
#include "dragcontroller.h"
#include "visbackend.h"
#include "linerectangleclipper.h"
#include "mouseevent.h"
#include "survinfo.h"
#include "visevent.h"
#include "vismaterial.h"
#include "vispolyline.h"

mCreateBackendFactoryEntry( visBase::RandomTrackDragger )

namespace visBase
{
//============================================================================

#define mZValue(idx) ( (idx%4)<2 ? zrange_.start_ : zrange_.stop_ )


RandomTrackDragger::RandomTrackDragger( const char* backendkey )
    : VisualObjectImpl( backendkey, true )
    , motion(this)
    , movefinished(this)
    , zrange_(SI().zRange(true))
    , horborder_(-mUdf(double),-mUdf(double),mUdf(double),mUdf(double))
    , zborder_(-mUdf(float),mUdf(float))
    , rightclicknotifier_(this)
{
    for ( int dim=0; dim<3; dim++ )
	limits_[dim].setUdf();

    setMaterial( nullptr );
}


RandomTrackDragger::~RandomTrackDragger()
{
}


void RandomTrackDragger::setTransDragKeys( bool trans1d, int keys,
					   int groupidx )
{
    applyTransDragKeys( trans1d, keys, groupidx );
}


int RandomTrackDragger::getTransDragKeys( bool trans1d, int groupidx ) const
{
    return transDragKeys( trans1d, groupidx );
}


void RandomTrackDragger::setDisplayTransformation( const mVisTrans* trans )
{
    displaytrans_ = trans;
    for ( int idx=0; idx<draggers_.size(); idx++ )
	draggers_[idx]->setDisplayTransformation( trans );

    updatePlaneDraggers();
}


const mVisTrans* RandomTrackDragger::getDisplayTransformation() const
{
    return displaytrans_.ptr();
}


void RandomTrackDragger::triggerRightClick( const EventInfo* eventinfo )
{
    rightclickeventinfo_ = eventinfo;
    rightclicknotifier_.trigger();
}


const TypeSet<VisID>* RandomTrackDragger::rightClickedPath() const
{ return rightclickeventinfo_ ? &rightclickeventinfo_->pickedobjids : 0; }


const EventInfo* RandomTrackDragger::rightClickedEventInfo() const
{ return rightclickeventinfo_; }


void RandomTrackDragger::followActiveDragger( int activeidx )
{
    if ( !draggers_.validIdx(activeidx) )
	return;

    const Coord3 newpos = draggers_[activeidx]->getPos();
    if ( activeidx%2 )
    {
	const int subdraggeridx = activeidx%4;
	if ( subdraggeridx < 2 )
            zrange_.start_ = newpos.z_;
	else
            zrange_.stop_ = newpos.z_;

	for ( int idx=subdraggeridx; idx<draggers_.size(); idx+=4 )
	{
	    Coord3 pos = draggers_[idx]->getPos();
            pos.z_ = mZValue( idx );

	    draggers_[idx-1]->setPos( pos );
	    if ( idx != activeidx )
		draggers_[idx]->setPos( pos );
	}
    }
    else
    {
	const int knotidx = activeidx/4;
	for ( int idx=4*knotidx; idx<=4*knotidx+3; idx++ )
	{
	    if ( idx != activeidx )
		draggers_[idx]->setPos( Coord3(newpos, mZValue(idx)) );
	}

    }
    updatePanels();
}


void RandomTrackDragger::startCB( CallBacker* cb )
{
    for ( int idx=0; idx<draggers_.size(); idx++ )
    {
	if ( cb == draggers_[idx] )
	{
	    setPanelsPolygonOffset( idx%2 );
	    draggers_[idx-2*(idx%2)+1]->turnOn( false );
	    return;
	}
    }
}


void RandomTrackDragger::moveCB( CallBacker* cb )
{
    for ( int idx=0; idx<draggers_.size(); idx++ )
    {
	if ( cb == draggers_[idx] )
	{
	    followActiveDragger( idx );

	    const int knotidx = idx/4;
	    motion.trigger( knotidx );
	    return;
	}
    }
}


void RandomTrackDragger::snapToLimits( Coord3& pos ) const
{
    for ( int dim=0; dim<3; dim++ )
    {
	if ( !mIsUdf(limits_[dim].start_) && !mIsUdf(limits_[dim].step_) )
	    pos[dim] = limits_[dim].snap( pos[dim] );
    }
}


void RandomTrackDragger::finishCB( CallBacker* cb )
{
    for ( int idx=0; idx<draggers_.size(); idx++ )
    {
	if ( cb == draggers_[idx] )
	{
	    setPanelsPolygonOffset( true );

	    Coord3 newpos = draggers_[idx]->getPos();
	    snapToLimits( newpos );
	    draggers_[idx]->setPos( newpos );

	    followActiveDragger( idx );
	    draggers_[idx-2*(idx%2)+1]->turnOn( true );
	    movefinished.trigger();
	    return;
	}
    }
}


int RandomTrackDragger::nrKnots() const
{
    return draggers_.size()/4;
}


Coord RandomTrackDragger::getKnot( int knotidx ) const
{
    if ( !draggers_.validIdx(4*knotidx) )
	return Coord::udf();

    return draggers_[4*knotidx]->getPos();
}


int RandomTrackDragger::getKnotIdx( const TypeSet<VisID>& pickpath ) const
{
    for ( int idx=0; idx<draggers_.size(); idx++ )
    {
	if ( pickpath.isPresent(draggers_[idx]->id()) )
	    return idx/4;
    }

    return -1;
}


void RandomTrackDragger::doSetKnot( int knotidx, const Coord& pos )
{
    if ( !draggers_.validIdx(4*knotidx) )
	return;

    for ( int idx=4*knotidx; idx<=4*knotidx+3; idx++ )
	draggers_[idx]->setPos( Coord3(pos, mZValue(idx)) );

    updatePanels();
}


void RandomTrackDragger::setKnot( int knotidx, const Coord& pos )
{
    for ( int idx=knotidx-1; idx<=knotidx; idx++ )
    {
	if ( isPlaneDraggerMoving(idx) )
	    return;
    }

    doSetKnot( knotidx, pos );
}


void RandomTrackDragger::insertKnot( int knotidx, const Coord& pos )
{
    if ( knotidx<0 || 4*knotidx>draggers_.size() )
	return;

    for ( int idx=4*knotidx; idx<=4*knotidx+3; idx++ )
    {
	RefMan<Dragger> dragger = Dragger::create( backendKey() );
	dragger->setSize( 20 );
	dragger->setDisplayTransformation( displaytrans_.ptr() );
	dragger->setSpaceLimits( limits_[0], limits_[1], limits_[2] );
	dragger->handleEvents( isHandlingEvents() );
	mAttachCB( dragger->started, RandomTrackDragger::startCB );
	mAttachCB( dragger->motion, RandomTrackDragger::moveCB );
	mAttachCB( dragger->finished, RandomTrackDragger::finishCB );

	RefMan<MarkerSet> marker = MarkerSet::create( backendKey() );
	MarkerStyle3D markerstyle;

	marker->setMinimumScale( 0 );
	marker->setAutoRotateMode( MarkerSet::NO_ROTATION );
	marker->addPos( Coord3( 0, 0, 0 ) );
	marker->setMarkerResolution( 0.8f );

	if ( idx%2 )
	{
	    dragger->setDraggerType( Dragger::Translate1D );
	    dragger->setRotation( Coord3(0,1,0), M_PI_2 ); // confirms default
	    markerstyle = MarkerStyle3D::Cylinder;
	    markerstyle.size_ = 4;
	    marker->setMarkerHeightRatio( 3 );
	    marker->setRotationForAllMarkers( Coord3(0,1,0), M_PI_2 );
	}
	else
	{
	    dragger->setDraggerType( Dragger::Translate2D );
	    dragger->setRotation( Coord3(1,0,0), 0 );	  // nullifies default
	    markerstyle = MarkerStyle3D::Cube;
	    markerstyle.size_ = 12;
	    marker->setMarkerHeightRatio( 0.1 );
	    marker->setRotationForAllMarkers( Coord3(1,0,0), M_PI_2 );
	}

	marker->setMarkerStyle( markerstyle );
	dragger->setOwnShape( marker.ptr(), false );
	dragger->setPos( Coord3(pos, mZValue(idx)) );	// Must be set last
	draggers_.insertAt( dragger.ptr(), idx );
	draggermarkers_.insertAt( marker.ptr(), idx );

	addChild( dragger.ptr() );
    }

    updateKnotColor( knotidx, false );
    showadjacents_.insert( knotidx, false );
    updatePanels();
}


void RandomTrackDragger::removeKnot( int knotidx )
{
    if ( !draggers_.validIdx(4*knotidx) )
	return;

    for ( int idx=4*knotidx+3; idx>=4*knotidx; idx-- )
    {
	removeChild( draggers_[idx] );
	mDetachCB( draggers_[idx]->started, RandomTrackDragger::startCB );
	mDetachCB( draggers_[idx]->motion, RandomTrackDragger::moveCB );
	mDetachCB( draggers_[idx]->finished, RandomTrackDragger::finishCB );
	draggers_.removeSingle( idx );
	draggermarkers_.removeSingle( idx );
    }

    showadjacents_.removeSingle( knotidx );
    updatePanels();
}


void RandomTrackDragger::removeAllKnots()
{
    for ( auto* dragger : draggers_ )
    {
	removeChild( dragger );
	mDetachCB( dragger->started, RandomTrackDragger::startCB );
	mDetachCB( dragger->motion, RandomTrackDragger::moveCB );
	mDetachCB( dragger->finished, RandomTrackDragger::finishCB );
    }

    draggers_.erase();
    draggermarkers_.erase();
    showadjacents_.erase();
    updatePanels();
}


void RandomTrackDragger::setLimits( const Coord3& start, const Coord3& stop,
				    const Coord3& step )
{
    for ( int dim=0; dim<3; dim++ )
	limits_[dim] = StepInterval<float>( start[dim], stop[dim], step[dim] );

    for ( int idx=0; idx<draggers_.size(); idx ++ )
	draggers_[idx]->setSpaceLimits( limits_[0], limits_[1], limits_[2] );

    // Handle undefined borders as incredibly far borders
    horborder_.setTopLeft( start.coord() );
    horborder_.setBottomRight( stop.coord() );
    if ( limits_[0].step_ < 0.0 )
	horborder_.swapHor();
    if ( limits_[1].step_ < 0.0 )
	horborder_.swapVer();
    if ( mIsUdf(horborder_.left()) )
	horborder_.setLeft( -mUdf(double) );
    if ( mIsUdf(horborder_.top()) )
	horborder_.setTop( -mUdf(double) );
    zborder_.set( start.z_, stop.z_ );
    if ( limits_[2].step_ < 0.0 )
        zborder_.set( stop.z_, start.z_ );
    if ( mIsUdf(zborder_.start_) )
	zborder_.start_ = -mUdf(float);


    // Correct meaningless zero-width intervals
    horborder_.sortCorners();
    zborder_.sort();
}

void RandomTrackDragger::updateZLimit( const Interval<float>& zborder )
{
    zborder_ = zborder;
}


void RandomTrackDragger::setDepthRange( const Interval<float>& rg )
{
    zrange_ = rg.isRev()==zrange_.isRev() ? rg :
					    Interval<float>(rg.stop_,rg.start_);

    for ( int idx=0; idx<draggers_.size(); idx++ )
    {
	Coord3 pos = draggers_[idx]->getPos();
        pos.z_ = mZValue( idx );
	draggers_[idx]->setPos( pos );
    }

    updatePanels();
}


Interval<float> RandomTrackDragger::getDepthRange() const
{
    Interval<float> zrg = zrange_;
    zrg.sort();
    return zrg;
}


void RandomTrackDragger::showAdjacentPanels( int knotidx, bool yn )
{
    if ( showadjacents_.validIdx(knotidx) && showadjacents_[knotidx]!=yn )
    {
	if ( knotidx>0 )
	{
	    if ( yn || (!showallpanels_ && !showadjacents_[knotidx-1]) )
		turnPanelOn( knotidx-1, yn );
	}

	if ( knotidx<showadjacents_.size()-1 )
	{
	    if ( yn || (!showallpanels_ && !showadjacents_[knotidx+1]) )
		turnPanelOn( knotidx, yn );
	}

	showadjacents_[knotidx] = yn;
    }
}


bool RandomTrackDragger::areAdjacentPanelsShown( int knotidx ) const
{
    if ( showadjacents_.validIdx(knotidx) )
	return showadjacents_[knotidx];

    return false;
}


void RandomTrackDragger::showAllPanels( bool yn )
{
    if ( showallpanels_ != yn )
    {
	for ( int idx=0; idx<showadjacents_.size()-1; idx++ )
	{
	    if ( yn || (!showadjacents_[idx] && !showadjacents_[idx+1]) )
		turnPanelOn( idx, yn );
	}

	showallpanels_ = yn;
    }
}


bool RandomTrackDragger::areAllPanelsShown() const
{ return showallpanels_; }


void RandomTrackDragger::postponePanelUpdate( bool yn )
{
    postponepanelupdate_ = yn;
    if ( !yn )
	updatePanels();
}


void RandomTrackDragger::showPlaneDraggers( bool yn, int minsteps )
{
    showplanedraggers_ = yn;
    planedraggerminsizeinsteps_ = abs( minsteps );
    updatePlaneDraggers();
}


bool RandomTrackDragger::canShowPlaneDragger( int planeidx,
					      bool& horoverlap ) const
{
    const Coord3 planeboxsteps = getPlaneBoundingBoxInSteps( planeidx );
    if ( mIsUdf(planeboxsteps) )
	return false;

    const float threshold = mMAX( 0.0, planedraggerminsizeinsteps_-0.5 );

    if ( planeboxsteps.coord().sqAbs() <= threshold*threshold )
	horoverlap = true;

    if ( !showplanedraggers_ )
	return false;
    if ( !planedraggerminsizeinsteps_  )
	return true;
    if ( horoverlap )
	return false;

    return planeboxsteps.z_ > threshold;
}


void RandomTrackDragger::updateKnotColor( int knotidx, bool horoverlap )
{
    if ( !draggermarkers_.validIdx(4*knotidx) )
	return;

    for ( int idx=4*knotidx+3; idx>=4*knotidx; idx-- )
    {
	OD::Color markercol( 0, 153, 0 );
	if ( idx%2==0 )
	    markercol = horoverlap ? OD::Color(255,0,0) : OD::Color(0,204,0);

	draggermarkers_[idx]->setMarkersSingleColor( markercol );
	draggers_[idx]->setArrowColor( OD::Color(0,255,0) );
    }
}


bool RandomTrackDragger::doesKnotStickToBorder( int knotidx ) const
{
    if ( nrKnots()<2 || (knotidx>0 && knotidx<nrKnots()-1) )
	return false;

    const char firstflags  = getOnBorderFlags( knotidx ? nrKnots()-1 : 0 );
    const char secondflags = getOnBorderFlags( knotidx ? nrKnots()-2 : 1 );

    if ( firstflags==1 || firstflags==2 || firstflags==4 || firstflags==8 )
	return !(firstflags & secondflags);

    return firstflags;
}


unsigned char RandomTrackDragger::getOnBorderFlags( int knotidx ) const
{
    unsigned char flags = 0;
    if ( !draggers_.validIdx(4*knotidx) )
	return flags;

    Coord3 pos = draggers_[4*knotidx]->getPos();
    snapToLimits( pos );

    const float eps = 1e-6;
    const float threshold0 = mIsUdf(limits_[0].step_) ?
		eps : 0.5*fabs(limits_[0].step_);
    const float threshold1 = mIsUdf(limits_[1].step_) ?
		eps : 0.5*fabs(limits_[1].step_);

    if ( fabs(horborder_.left()  -pos.x_) < threshold0 ) flags += 1;
    if ( fabs(horborder_.top()	 -pos.y_) < threshold1 ) flags += 2;
    if ( fabs(horborder_.right() -pos.x_) < threshold0 ) flags += 4;
    if ( fabs(horborder_.bottom()-pos.y_) < threshold1 ) flags += 8;

    return flags;
}


Coord3 RandomTrackDragger::getPlaneBoundingBoxInSteps( int planeidx ) const
{
    Coord3 res( Coord3::udf() );
    if ( !draggers_.validIdx(4*planeidx+6) )
	return res;

    Coord3 topleft = draggers_[planeidx*4]->getPos();
    snapToLimits( topleft );
    Coord3 botright = draggers_[planeidx*4+6]->getPos();
    snapToLimits( botright );

    for ( int dim=0; dim<3; dim++ )
    {
	const float eps = 1e-6;
	float step = limits_[dim].step_;
	if ( mIsUdf(step) || !step )
	    step = eps;

	res[dim] = fabs( botright[dim]-topleft[dim] ) / fabs(step);
    }
    return res;
}


void RandomTrackDragger::handleEvents( bool yn )
{
    for ( int idx=0; idx<draggers_.size(); idx++ )
	draggers_[idx]->handleEvents( yn );

    handlePlaneDraggerEvents( yn );
}


bool RandomTrackDragger::isHandlingEvents() const
{
    return draggers_.isEmpty() ? true : draggers_[0]->isHandlingEvents();
}


} // namespace visBase
