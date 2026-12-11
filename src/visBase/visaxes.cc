/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visaxes.h"

#include "fontdata.h"
#include "stringview.h"
#include "visdataman.h"


mCreateFactoryEntry( visBase::Axes )


namespace visBase
{

Axes::Axes( const char* backendkey )
    : DataObject(backendkey)
    , pixeldensity_(getDefaultPixelDensity())
{
    part_ = AxesPart::create( *this, backendkey );
}


Axes::~Axes()
{
}


void Axes::setRadius( float rad )
{
    if ( part_ )
	part_->setRadius( rad );
}


float Axes::getRadius() const
{
    return part_ ? part_->getRadius() : 0.f;
}


void Axes::setLength( float len )
{
    if ( part_ )
	part_->setLength( len );
}


float Axes::getLength() const
{
    return part_ ? part_->getLength() : 0.f;
}


void Axes::setPosition( float x, float y )
{
    if ( part_ )
	part_->setPosition( x, y );
}


void Axes::setSize( float rad, float len )
{
    if ( part_ )
	part_->setSize( rad, len );
}


void Axes::setAnnotationColor( const OD::Color& annotcolor )
{
    if ( part_ )
	part_->setAnnotationColor( annotcolor );
}


void Axes::setAnnotationTextSize( int size )
{
    annottextsize_ = size;
    if ( part_ )
    {
	const float sizefactor = pixeldensity_/getDefaultPixelDensity();
	part_->setAnnotationTextSize( size*sizefactor );
    }
}


void Axes::setAnnotationFont( const FontData& fd )
{
    if ( part_ )
	part_->setAnnotationFont( fd );

    setAnnotationTextSize( fd.pointSize() );
    requestSingleRedraw();
}


void Axes::setPrimaryCamera( Camera* camera )
{
    primarycamera_ = camera;
    if ( part_ )
	part_->setPrimaryCamera( camera );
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
{
    setPrimaryCamera( camera );
}

} // namespace visBase
