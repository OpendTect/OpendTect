/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visscene.h"

#include "stringview.h"
#include "visdataman.h"


mImplFactory( visBase::Scene, visBase::Scene::factory )

RefMan<visBase::Scene> visBase::Scene::create( const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<Scene>( dynamic_cast<Scene*>(created) );
}


visBase::DataObject* visBase::Scene::createInternal( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Scene> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Scene::getStaticClassName()
{
    return "visBase::Scene";
}


const char* visBase::Scene::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Scene::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Scene::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}
