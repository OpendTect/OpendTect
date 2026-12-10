/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visthumbwheel.h"

#include "stringview.h"
#include "visdataman.h"


mImplFactory( visBase::ThumbWheel, visBase::ThumbWheel::factory )


RefMan<visBase::ThumbWheel> visBase::ThumbWheel::create(
						const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<ThumbWheel>( dynamic_cast<ThumbWheel*>(created) );
}


visBase::DataObject* visBase::ThumbWheel::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<ThumbWheel> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::ThumbWheel::getStaticClassName()
{
    return "visBase::ThumbWheel";
}


const char* visBase::ThumbWheel::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::ThumbWheel::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::ThumbWheel::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


visBase::ThumbWheel::ThumbWheel( const char* backendkey )
    : DataObject(backendkey)
    , rotation(this)
{
}


visBase::ThumbWheel::~ThumbWheel()
{
}


void visBase::ThumbWheel::setPosition( bool horizontal, float x, float y,
				       float len, float width, float zval )
{
    const Coord min( horizontal ? x-len/2 : x-width/2,
		     horizontal ? y-width/2 : y-len/2 );
    const Coord max( horizontal ? x+len/2 : x+width/2,
		     horizontal ? y+width/2 : y+len/2 );
    applyShape( horizontal ? 0 : 1, min, max, zval );
}
