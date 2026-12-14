/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "viscamera.h"

#include "stringview.h"
#include "visdataman.h"


mImplFactory( visBase::Camera, visBase::Camera::factory )
mCreateFactoryEntry( visBase::Camera )


visBase::Camera::Camera( const char* backendkey )
    : DataObject(backendkey)
    , preDraw(this)
    , postDraw(this)
{
}


visBase::Camera::~Camera()
{
}


OD::Color visBase::Camera::getBackgroundColor() const
{
    return OD::Color::NoColor();
}


Coord3 visBase::Camera::getTranslation() const
{
    return Coord3::udf();
}


Coord3 visBase::Camera::getScale() const
{
    return Coord3::udf();
}


void visBase::Camera::getRotation( Coord3&, double& ) const
{
}


void visBase::Camera::getLookAtMatrix( Coord3&, Coord3&, Coord3& ) const
{
}


void visBase::Camera::setBackgroundColor( const OD::Color& )
{
}

