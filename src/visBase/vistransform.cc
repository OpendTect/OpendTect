/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vistransform.h"

#include "visdataman.h"


mImplFactory( visBase::Transformation, visBase::Transformation::factory )

RefMan<visBase::Transformation> visBase::Transformation::create(
						const char* backendkey )
{
    return RefMan<Transformation>(
		dynamic_cast<Transformation*>(createInternal(backendkey)) );
}


visBase::DataObject* visBase::Transformation::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Transformation> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Transformation::getStaticClassName()
{
    return "visBase::Transformation";
}


const char* visBase::Transformation::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Transformation::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Transformation::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


visBase::Transformation::Transformation( const char* backendkey )
    : DataObjectGroup( backendkey )
{
}


visBase::Transformation::~Transformation()
{
}


void visBase::Transformation::transform( const Transformation* trans,
					 Coord3& v )
{
    if ( trans )
	trans->transform( v );
}


void visBase::Transformation::transform( const Transformation* trans,
					 const Coord3& from, Coord3& to )
{
    if ( trans )
	trans->transform( from, to );
    else
	to = from;
}


void visBase::Transformation::transformBack( const Transformation* trans,
					     Coord3& v )
{
    if ( trans )
	trans->transformBack( v );
}


void visBase::Transformation::transformBack( const Transformation* trans,
					     const Coord3& from, Coord3& to )
{
    if ( trans )
	trans->transformBack( from, to );
    else
	to = from;
}


void visBase::Transformation::transformDir( const Transformation* trans,
					    Coord3& v )
{
    if ( trans )
	trans->transformDir( v );
}


void visBase::Transformation::transformDir( const Transformation* trans,
					    const Coord3& from, Coord3& to )
{
    if ( trans )
	trans->transformDir( from, to );
    else
	to = from;
}


void visBase::Transformation::transformBackDir( const Transformation* trans,
						Coord3& v )
{
    if ( trans )
	trans->transformBackDir( v );
}


void visBase::Transformation::transformBackDir( const Transformation* trans,
						const Coord3& from,
						Coord3& to )
{
    if ( trans )
	trans->transformBackDir( from, to );
    else
	to = from;
}


void visBase::Transformation::transformSize( const Transformation* trans,
					     Coord3& v )
{
    if ( trans )
	trans->transformSize( v );
}


void visBase::Transformation::transformSize( const Transformation* trans,
					     const Coord3& from, Coord3& to )
{
    if ( trans )
	trans->transformSize( from, to );
    else
	to = from;
}


void visBase::Transformation::transformBackSize( const Transformation* trans,
						 Coord3& v )
{
    if ( trans )
	trans->transformBackSize( v );
}


void visBase::Transformation::transformBackSize( const Transformation* trans,
						 const Coord3& from,
						 Coord3& to )
{
    if ( trans )
	trans->transformBackSize( from, to );
    else
	to = from;
}


void visBase::Transformation::transformNormal( const Transformation* trans,
					       Coord3& v )
{
    if ( trans )
	trans->transformNormal( v );
}


void visBase::Transformation::transformNormal( const Transformation* trans,
					       const Coord3& from, Coord3& to )
{
    if ( trans )
	trans->transformNormal( from, to );
    else
	to = from;
}


void visBase::Transformation::transformBackNormal(
					const Transformation* trans, Coord3& v )
{
    if ( trans )
	trans->transformBackNormal( v );
}


void visBase::Transformation::transformBackNormal(
					const Transformation* trans,
					const Coord3& from, Coord3& to )
{
    if ( trans )
	trans->transformBackNormal( from, to );
    else
	to = from;
}
