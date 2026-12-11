/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgthumbwheel.h"

#include "osgnodebundle.h"

#include <osg/Vec2>
#include <osg/Vec4>


#define col2f(rgb) float(col.rgb())/255

namespace visBase
{

ThumbWheelMessenger::ThumbWheelMessenger( ThumbWheel* t )
    : visthumbwheel_(t)
{
}


void ThumbWheelMessenger::operator()( osg::Node*, osg::NodeVisitor* nv )
{
    RefMan<ThumbWheel> visthumbwheel = visthumbwheel_.get();
    auto* thnv = dCast(osgGeo::ThumbWheelEventNodeVisitor*,nv);
    if ( visthumbwheel && thnv )
    {
	visthumbwheel->rotation.trigger(
		thnv->getDeltaAngle(), visthumbwheel.ptr() );
    }
}


OSGThumbWheel::OSGThumbWheel()
    : ThumbWheel(sKeyOSGBackend())
{
    ref();
    thumbwheel_ = new osgGeo::ThumbWheel;
    OSGNodeBundle::setNode( *this, thumbwheel_ );
    messenger_ = new ThumbWheelMessenger( this );
    thumbwheel_->addRotateCallback( messenger_ );
    unRefNoDelete();
}


OSGThumbWheel::~OSGThumbWheel()
{
    if ( thumbwheel_ && messenger_ )
	thumbwheel_->removeRotateCallback( messenger_ );
}


void OSGThumbWheel::applyShape( int dim, const Coord& min, const Coord& max,
				float z )
{
    if ( !thumbwheel_ )
	return;

    thumbwheel_->setShape( sCast(short,dim),
	    osg::Vec2(sCast(float,min.x_),sCast(float,min.y_)),
	    osg::Vec2(sCast(float,max.x_),sCast(float,max.y_)), z );
}


void OSGThumbWheel::enableFadeInOut( bool yn )
{
    if ( thumbwheel_ )
	thumbwheel_->enableFadeInOut( yn );
}


bool OSGThumbWheel::isFadeInOutEnabled() const
{
    return thumbwheel_ ? thumbwheel_->isFadeInOutEnabled() : false;
}


void OSGThumbWheel::setAnnotationColor( const OD::Color& col )
{
    if ( !thumbwheel_ )
	return;

    osg::Vec4 osgcol( col2f(r), col2f(g), col2f(b), 0.2 );
    thumbwheel_->setBorderColor( osgcol );
}


float OSGThumbWheel::getAngle() const
{
    return thumbwheel_ ? thumbwheel_->getAngle() : 0.f;
}


void OSGThumbWheel::setAngle( float angle, float rotationtime )
{
    if ( thumbwheel_ )
	thumbwheel_->setAngle( angle, rotationtime );
}

} // namespace visBase
