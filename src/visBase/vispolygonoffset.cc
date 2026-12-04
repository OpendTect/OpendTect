/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vispolygonoffset.h"
#include "stringview.h"
#include "visbackend.h"
#include "visdata.h"

mImplFactory1Param( visBase::PolygonOffset, const char*,
		    visBase::PolygonOffset::factory )

namespace visBase
{

RefMan<PolygonOffset> PolygonOffset::create( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    return factory().create( backendkey, backendkey );
}


PolygonOffset::PolygonOffset( const char* backendkey )
    : backendkey_(backendkey)
{
    mode_ = (unsigned int)On;
}


PolygonOffset::~PolygonOffset()
{
}


const char* PolygonOffset::backendKey() const
{
    return backendkey_.buf();
}


void PolygonOffset::attach( DataObject* obj )
{
    if ( obj )
	obj->addNodeState( this );
}


void PolygonOffset::detach( DataObject* obj )
{
    if ( obj )
	obj->removeNodeState( this );
}


void PolygonOffset::setMode( unsigned int modevalue )
{
    mode_ =  modevalue;
}

} // namespace visBase
