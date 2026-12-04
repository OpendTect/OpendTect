/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturecoords.h"
#include "position.h"
#include "thread.h"

namespace visBase
{

void TextureCoords::setCoord( int idx, const Coord3& pos )
{
    setCoord( idx, sCast(Coord,pos) );
}


void TextureCoords::setPositions( const Coord* pos, int sz, int start )
{
    Threads::Locker locker( lock_,Threads::Locker::WriteLock );

    for( int idx=0; idx<sz; idx++ )
	 setPosWithoutLock( idx+start, pos[idx] );
}


void TextureCoords::setCoord( int idx, const Coord& pos )
{
    if ( idx<0 )
	return;

    Threads::Locker locker( lock_, Threads::Locker::WriteLock );
    setPosWithoutLock( idx, pos );

}


int TextureCoords::addCoord( const Coord3& pos )
{
    return addCoord( sCast(Coord,pos) );
}


int TextureCoords::addCoord( const Coord& pos )
{
    const int idx = searchFreeIdx();
    setCoord( idx, pos );
    return idx;
}


//==========================================================================


TextureCoordListAdapter::TextureCoordListAdapter( TextureCoords& c )
    : texturecoords_(&c)
{
}


TextureCoordListAdapter::~TextureCoordListAdapter()
{
}

int TextureCoordListAdapter::nextID( int previd ) const
{ return texturecoords_->nextID( previd ); }


int TextureCoordListAdapter::add( const Coord3& p )
{ return texturecoords_->addCoord( p ); }


void TextureCoordListAdapter::addValue( int, const Coord3& p )
{
    pErrMsg("Not implemented");
}


Coord3 TextureCoordListAdapter::get( int idx ) const
{ return texturecoords_->getCoord( idx ); }


bool TextureCoordListAdapter::isDefined( int idx ) const
{ return texturecoords_->getCoord( idx ).isDefined(); }


void TextureCoordListAdapter::set( int idx, const Coord3& p )
{ texturecoords_->setCoord( idx, p ); }


void TextureCoordListAdapter::remove( int idx )
{ texturecoords_->removeCoord( idx ); }


void TextureCoordListAdapter::remove( const TypeSet<int>& idxs )
{
    for ( int idx=idxs.size()-1; idx>=0; idx-- )
	texturecoords_->removeCoord( idxs[idx] );
}

} // namespace visBase
