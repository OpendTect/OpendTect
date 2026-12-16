/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visdragger.h"
#include "visevent.h"

mCreateBackendFactoryEntry( visBase::Dragger )

namespace visBase
{

DraggerBase::DraggerBase( const char* backendkey )
    : DataObject( backendkey )
    , started(this)
    , motion(this)
    , finished(this)
    , changed(this)
{
    setPickable( true );

    for ( int dim=0; dim<3; dim++ )
	spaceranges_[dim].setUdf();
}


DraggerBase::~DraggerBase()
{
}


void DraggerBase::setDisplayTransformation( const mVisTrans* nt )
{
    displaytrans_ = nt;
}


const mVisTrans* DraggerBase::getDisplayTransformation() const
{
    return displaytrans_.ptr();
}


void DraggerBase::setSpaceLimits( const Interval<float>& x,
				  const Interval<float>& y,
				  const Interval<float>& z )
{
    spaceranges_[0] = x; spaceranges_[1] = y; spaceranges_[2] = z;
}


Dragger::Dragger( const char* backendkey )
    : DraggerBase( backendkey )
    , rightclicknotifier_(this)
    , rotation_(0,0,0)
    , arrowcolor_(OD::Color(255,255,0))
{
    setDefaultRotation();
    turnOn( true );
}


Dragger::~Dragger()
{
}


void Dragger::setDraggerType( Type tp )
{
    createDragger( tp );
}


void Dragger::setDefaultRotation()
{
    setRotation( Coord3(0,1,0), -M_PI_2 );
}


bool Dragger::defaultRotation() const
{
    return rotation_== Coord3(0,1,0) && mIsEqual(rotangle_,-M_PI_2,1e-5);
}


bool Dragger::selectable() const
{ return isHandlingEvents(); }


static Dragger* movingdragger_ = nullptr;

bool Dragger::isMoving() const
{
    return movingdragger_==this;
}


void Dragger::notifyStart()
{
    movingdragger_ = nullptr;
    updateDragger( false );
    started.trigger();
}


void Dragger::notifyStop()
{
    movingdragger_ = nullptr;
    finished.trigger();
    updateDragger( true );
}


void Dragger::notifyMove()
{
    movingdragger_ = this;
    setScaleAndTranslation( true );
    motion.trigger();
}


void Dragger::setOwnShape( DataObject* newshape, bool )
{
    inactiveshape_ = newshape;
}


void Dragger::triggerRightClick( const EventInfo* eventinfo )
{
    rightclickeventinfo_ = eventinfo;
    rightclicknotifier_.trigger();
}


const TypeSet<VisID>* Dragger::rightClickedPath() const
{
    return rightclickeventinfo_ ? &rightclickeventinfo_->pickedobjids
				: nullptr;
}


const EventInfo* Dragger::rightClickedEventInfo() const
{
    return rightclickeventinfo_;
}


float Dragger::getSize() const
{
    return draggersizescale_;
}


void Dragger::setSize( const float markersize )
{
    draggersizescale_ = 1.6*markersize/defaultdraggergeomsize_;
}


void Dragger::setRotation( const Coord3& vec, const float rotationangle )
{
    rotation_ = vec;
    rotangle_ = rotationangle;
}


void Dragger::setDisplayTransformation( const mVisTrans* nt )
{
    if ( displaytrans_.ptr() == nt )
	return;

    Coord3 crd = getPos();
    DraggerBase::setDisplayTransformation( nt );
    setPos( crd );
}


void Dragger::setArrowColor( const OD::Color& color )
{
    arrowcolor_ = color;
}


const OD::Color& Dragger::getArrowColor() const
{ return arrowcolor_; }


void Dragger::setPos( const Coord3& pos )
{
    if ( !hasDragger() )
	return;

    Coord3 newpos;
    mVisTrans::transform( displaytrans_.ptr(), pos, newpos );
    markerpos_ = newpos;
    updateDragger( true );
}


Coord3 Dragger::getPos() const
{
    return getPosImpl();
}


void Dragger::updateDragger( bool ismarkershape )
{
    ismarkershape_ = ismarkershape;
    rebuildDragger();
}

} // namespace visBase
