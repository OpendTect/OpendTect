/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "viscamera.h"

#include "stringview.h"
#include "visdataman.h"


mImplFactory1Param( visBase::Camera, const char*, visBase::Camera::factory )

RefMan<visBase::Camera> visBase::Camera::create( const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<Camera>( dynamic_cast<Camera*>(created) );
}


visBase::DataObject* visBase::Camera::createInternal( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Camera> ret = factory().create( backendkey, backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Camera::getStaticClassName()
{
    return "visBase::Camera";
}


const char* visBase::Camera::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Camera::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Camera::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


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


void visBase::Camera::notifyDraw( bool pre, const osg::RenderInfo& ri )
{
    renderinfo_ = &ri;
    if ( pre )
	preDraw.trigger();
    else
	postDraw.trigger();

    renderinfo_ = nullptr;
}
