/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vislight.h"
#include "iopar.h"
#include "keystrs.h"
#include "stringview.h"
#include "visbackend.h"

mImplFactory1Param( visBase::Light, const char*, visBase::Light::factory )

namespace visBase
{
const char* Light::sKeyIsOn()	{ return "Is on"; }
const char* Light::sKeyAmbient()  { return "Ambient"; }
const char* Light::sKeyDiffuse()  { return "Diffuse"; }
const char* Light::sKeyLightNum() { return "Light num"; }
const char* Light::sKeyDirection() { return "Direction"; }


RefMan<Light> Light::create( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    return factory().create( backendkey, backendkey );
}


Light::Light( const char* backendkey )
    : backendkey_(backendkey)
{
}


Light::~Light()
{
}


const char* Light::backendKey() const
{
    return backendkey_.buf();
}


void Light::attach( DataObject* obj )
{
    if ( obj )
	obj->addNodeState( this );
}


void Light::detach( DataObject* obj )
{
    if ( obj )
	obj->removeNodeState( this );
}


void Light::setAmbient( float n )
{
    ambient_ = n;
    updateLights();
}


float Light::getAmbient() const
{
    return ambient_;
}


void Light::setDiffuse( float n )
{
    diffuse_ = n;
    updateLights();
}


float Light::getDiffuse() const
{
    return diffuse_;
}


void Light::fillPar( IOPar& par ) const
{
    par.setYN( sKeyIsOn(), isOn() );
    par.set( sKeyAmbient(), getAmbient() );
    par.set( sKeyDiffuse(), getDiffuse() );
    par.set( sKeyLightNum(), getLightNum() );
    par.set( sKeyDirection(), direction(0), direction(1), direction(2) );
}


bool Light::usePar( const IOPar& par )
{
    bool yn;
    if ( !par.getYN( sKeyIsOn(), yn ))
	return false;

    float diffuse;
    if ( !par.get( sKeyDiffuse(), diffuse ))
	return false;

    float ambient;
    if ( !par.get( sKeyAmbient(), ambient ))
	return false;

    int lightnum;
    if ( !par.get( sKeyLightNum(), lightnum ))
	return false;

    float dirx, diry, dirz;
    if ( !par.get( sKeyDirection(), dirx, diry, dirz ) )
	return false;

    setLightNum( lightnum );
    setDiffuse( diffuse );
    setAmbient( ambient );
    turnOn( yn );
    setDirection( dirx, diry, dirz );

    return true;
}


} // namespace visBase
