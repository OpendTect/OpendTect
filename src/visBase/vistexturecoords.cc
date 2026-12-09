/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturecoords.h"

#include "position.h"
#include "stringview.h"
#include "thread.h"
#include "visdataman.h"


mImplFactory( visBase::TextureCoords, visBase::TextureCoords::factory )

RefMan<visBase::TextureCoords> visBase::TextureCoords::create(
						const char* backendkey )
{
    return RefMan<TextureCoords>(
		dynamic_cast<TextureCoords*>(createInternal(backendkey)) );
}


visBase::DataObject* visBase::TextureCoords::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<TextureCoords> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::TextureCoords::getStaticClassName()
{
    return "visBase::TextureCoords";
}


const char* visBase::TextureCoords::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::TextureCoords::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::TextureCoords::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


namespace visBase
{

#define mFreeTag	1e32f	// preferably different than OD undef value
#define mIsFreeTag(x)	( ((x)>9.99999e31f) && ((x)<1.00001e32f) )
#define mFreeCoord	Coord( mFreeTag, mFreeTag )


TextureCoords::TextureCoords( const char* backendkey )
    : DataObject(backendkey)
    , lock_(Threads::Lock::MultiRead)
{
}


TextureCoords::~TextureCoords()
{
}


int TextureCoords::arraySize() const
{
    return 0;
}


void TextureCoords::resizeArray( int )
{
}


void TextureCoords::clearArray()
{
}


void TextureCoords::pushArray( const Coord& )
{
}


void TextureCoords::setArrayCoord( int, const Coord& )
{
}


Coord TextureCoords::getArrayCoord( int ) const
{
    return Coord::udf();
}


void TextureCoords::popArray()
{
}


void TextureCoords::copyArrayFrom( const TextureCoords& )
{
}


bool TextureCoords::isFreeIdx( int idx ) const
{
    return mIsFreeTag( getArrayCoord(idx).x_ );
}


void TextureCoords::copyFrom( const TextureCoords& tc )
{
    Threads::Locker locker( lock_ );

    copyArrayFrom( tc );
    nrfreecoords_ = tc.nrfreecoords_;
}


int TextureCoords::size( bool includedeleted ) const
{
    Threads::Locker locker( lock_ );
    const int sz = arraySize();
    return includedeleted ? sz : sz-nrfreecoords_;
}


void TextureCoords::setPosWithoutLock( int idx, const Coord& pos )
{
    int sz = arraySize();
    while ( idx>=sz )
    {
	pushArray( mFreeCoord );
	nrfreecoords_++;
	sz++;
    }

    if ( isFreeIdx(idx) )
	nrfreecoords_--;

    setArrayCoord( idx, pos );
}


void TextureCoords::setCoord( int idx, const Coord3& pos )
{
    setCoord( idx, Coord(pos) );
}


void TextureCoords::setPositions( const Coord* pos, int sz, int start )
{
    Threads::Locker locker( lock_, Threads::Locker::WriteLock );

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
    return addCoord( Coord(pos) );
}


int TextureCoords::addCoord( const Coord& pos )
{
    const int idx = searchFreeIdx();
    setCoord( idx, pos );
    return idx;
}


Coord3 TextureCoords::getCoord( int idx ) const
{
    Threads::Locker locker( lock_ );
    const int sz = arraySize();
    if ( idx<0 || idx>=sz || isFreeIdx(idx) )
	return Coord3::udf();

    return Coord3( getArrayCoord(idx), 0.0 );
}


void TextureCoords::clear()
{
    Threads::Locker locker( lock_, Threads::Locker::WriteLock );
    clearArray();
    nrfreecoords_ = 0;
    lastsearchedidx_ = -1;
}


int TextureCoords::nextID( int previd ) const
{
    if ( previd < -1 )
	return -1;

    Threads::Locker locker( lock_ );
    const int sz = arraySize();
    for ( int idx=previd+1; idx<sz; idx++ )
    {
	if ( !isFreeIdx(idx) )
	    return idx;
    }

    return -1;
}


void TextureCoords::removeCoord( int idx )
{
    Threads::Locker locker( lock_ );
    int sz = arraySize();
    if ( idx<0 || idx>=sz || isFreeIdx(idx) )
	return;

    locker.convertToWriteLock();
    setArrayCoord( idx, mFreeCoord );
    nrfreecoords_++;

    while ( sz && isFreeIdx(sz-1) )
    {
	popArray();
	nrfreecoords_--;
	sz--;
    }
}


int TextureCoords::searchFreeIdx()
{
    Threads::Locker locker( lock_ );
    const int sz = arraySize();
    if ( nrfreecoords_ > 0 )
    {
	locker.convertToWriteLock();

	for ( int count=0; count<sz; count++ )
	{
	    lastsearchedidx_++;
	    if ( lastsearchedidx_ >= sz )
		lastsearchedidx_ = 0;

	    if ( isFreeIdx(lastsearchedidx_) )
		return lastsearchedidx_;
	}
    }

    return sz;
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
