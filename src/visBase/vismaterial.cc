/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vismaterial.h"

#include "iopar.h"
#include "stringview.h"

#include <cmath>


mImplFactory( visBase::Material, visBase::Material::factory )

static const char* sKeyColor()			{ return "Color"; }
static const char* sKeyAmbience()		{ return "Ambient Intensity"; }
static const char* sKeyDiffIntensity()		{ return "Diffuse Intensity"; }
static const char* sKeySpectralIntensity()	{ return "Specular Intensity"; }
static const char* sKeyEmmissiveIntensity()	{ return "Emmissive Intensity";}
static const char* sKeyShininess()		{ return "Shininess"; }
static const char* sKeyTransparency()		{ return "Transparency"; }

#define mGetWriteLock(nm) \
    Threads::Locker nm( lock_, Threads::Locker::WriteLock )

#define mGetReadLock(nm) \
    Threads::Locker nm( lock_, Threads::Locker::ReadLock )


RefMan<visBase::Material> visBase::Material::create( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    return factory().create( backendkey );
}


visBase::Material::Material()
    : NodeState()
    , change(this)
{}


visBase::Material::~Material()
{}


#define mSetProp( prop ) prop = mat.prop
void visBase::Material::setFrom( const Material& mat, bool trigger )
{
    setPropertiesFrom( mat, trigger );
}


void visBase::Material::setPropertiesFrom( const Material& mat, bool trigger )
{
    mGetWriteLock( lckr );
    mSetProp( diffuseintensity_ );
    mSetProp( ambience_ );
    mSetProp( specularintensity_ );
    mSetProp( emmissiveintensity_ );
    mSetProp( shininess_ );
    mSetProp( color_ );
    mSetProp( colormode_ );
    updateMaterial();
    lckr.unlockNow();

    if ( trigger )
	change.trigger();
}


void visBase::Material::setColors( const TypeSet<OD::Color>& colors,
				   bool trigger )
{
    for ( int idx=colors.size()-1; idx>=0; idx-- )
	setColor( colors[idx], idx, trigger );
}


void visBase::Material::setColor( const OD::Color& ncol, int idx, bool trigger )
{
    mGetWriteLock( lckr );

    if ( idx < 0 )
    {
	color_ = ncol;
	updateMaterial();
	lckr.unlockNow();
	if ( trigger )
	    change.trigger();
	return;
    }

    lckr.unlockNow();
    if ( trigger )
	change.trigger();
}


OD::Color visBase::Material::getColor( int ) const
{
    mGetReadLock( lckr );
    return color_;
}


void visBase::Material::removeColor( int )
{
    pErrMsg( "Removing invalid index or last color." );
}


void visBase::Material::setTransparency( float n, int, bool )
{
    mGetWriteLock( lckr );
    color_.setTransparencyF( n );
    updateMaterial();
    lckr.unlockNow();
    change.trigger();
}


void visBase::Material::setAllTransparencies( float n )
{
    setTransparency( n );
}


void visBase::Material::setTransparencies( float n, const Interval<int>& range )
{
    for ( int idx=range.start_; idx<=range.stop_; idx++ )
	setTransparency( n, idx, true );
}


float visBase::Material::getTransparency( int ) const
{
    return color_.tF();
}


const TypeSet<OD::Color> visBase::Material::getColors()
{
    mGetReadLock( lckr );
    TypeSet<OD::Color> colors;
    colors += color_;
    return colors;
}


#define mSetGetProperty( Type, func, var ) \
void visBase::Material::set##func( Type n ) \
{ \
    mGetWriteLock( lck ); \
    var = n; \
    updateMaterial(); \
    lck.unlockNow(); \
    change.trigger(); \
} \
Type visBase::Material::get##func() const \
{ \
    return var; \
}

mSetGetProperty( float, Ambience, ambience_ );
mSetGetProperty( float, DiffIntensity, diffuseintensity_ );
mSetGetProperty( float, SpecIntensity, specularintensity_ );
mSetGetProperty( float, EmmIntensity, emmissiveintensity_ );
mSetGetProperty( float, Shininess, shininess_ );


void visBase::Material::rescaleTransparency( float bendpower )
{
    transparencybendpower_ = fabs( bendpower );
}


float visBase::Material::getRescaledTransparency() const
{
    const float res = getTransparency( 0 );
    if ( transparencybendpower_ == 1.0 )
	return res;

    return pow( res, transparencybendpower_ );
}


int visBase::Material::nrOfMaterial() const
{
    return 1;
}


void visBase::Material::setColorBindType( unsigned int type )
{
    colorbindtype_ = type;
}


int visBase::Material::usePar( const IOPar& iopar )
{
    int red, green, blue;
    if ( iopar.get(sKeyColor(),red,green,blue) )
	setColor( OD::Color(red,green,blue) );

    float val;
    if ( iopar.get(sKeyAmbience(),val) )
	setAmbience( val );

    if ( iopar.get(sKeyDiffIntensity(),val) )
	setDiffIntensity( val );

    if ( iopar.get(sKeySpectralIntensity(),val) )
	setSpecIntensity( val );

    if ( iopar.get(sKeyEmmissiveIntensity(),val) )
	setEmmIntensity( val );

    if ( iopar.get(sKeyShininess(),val) )
	setShininess( val );

    if ( iopar.get(sKeyTransparency(),val) )
	setTransparency( val );

    return 1;
}


void visBase::Material::fillPar( IOPar& iopar ) const
{
    const OD::Color tmpcolor = getColor();
    iopar.set( sKeyColor(), tmpcolor.r(), tmpcolor.g(), tmpcolor.b() );
    iopar.set( sKeyAmbience(), getAmbience() );
    iopar.set( sKeyDiffIntensity(), getDiffIntensity() );
    iopar.set( sKeySpectralIntensity(), getSpecIntensity() );
    iopar.set( sKeyEmmissiveIntensity(), getEmmIntensity() );
    iopar.set( sKeyShininess(), getShininess() );
    iopar.set( sKeyTransparency(), getTransparency() );
}


void visBase::Material::setColorMode( ColorMode mode )
{
    colormode_ = mode;
    updateMaterial();
}


visBase::Material::ColorMode visBase::Material::getColorMode() const
{
    return colormode_;
}


void visBase::Material::clear()
{}
