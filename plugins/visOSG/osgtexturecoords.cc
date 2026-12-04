/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturecoords.h"
#include "position.h"
#include "thread.h"
#include <osg/Array>

mCreateFactoryEntry( visBase::TextureCoords );

namespace visBase
{
#define mFreeTag	1e32f	// preferably different than OD undef value
#define mIsFreeTag(x)	( ((x)>9.99999e31f) && ((x)<1.00001e32f) )
#define mFreeOsgVec2	osg::Vec2( mFreeTag, mFreeTag )
#define mIsFreeIdx(idx)	mIsFreeTag( (*mGetOsgVec2Arr(osgcoords_))[idx][0] )


TextureCoords::TextureCoords( const char* backendkey )
    : DataObject( backendkey )
    , lock_( Threads::Lock::MultiRead )
    , osgcoords_( new osg::Vec2Array )
{
    refOsgPtr( mGetOsgVec2Arr(osgcoords_) );
}


TextureCoords::~TextureCoords()
{
    unRefOsgPtr( mGetOsgVec2Arr(osgcoords_) );
}


void TextureCoords::copyFrom( const TextureCoords& tc )
{
    Threads::Locker locker( lock_ );

    *mGetOsgVec2Arr(osgcoords_) = *mGetOsgVec2Arr(tc.osgcoords_);

    nrfreecoords_ = tc.nrfreecoords_;
}


int TextureCoords::size( bool includedeleted ) const
{
    Threads::Locker locker( lock_ );
    const int sz = mGetOsgVec2Arr(osgcoords_)->size();
    return includedeleted ? sz : sz-nrfreecoords_;
}


void TextureCoords::setPosWithoutLock( int idx,const Coord& pos )
{
    int sz = mGetOsgVec2Arr(osgcoords_)->size();

    while(idx >= sz)
    {
	mGetOsgVec2Arr(osgcoords_)->push_back( mFreeOsgVec2 );
	nrfreecoords_++;
	sz++;
    }

    if( mIsFreeIdx(idx) )
	nrfreecoords_--;

    ( *mGetOsgVec2Arr(osgcoords_) )[idx] = Conv::to<osg::Vec2>( pos );

}


Coord3 TextureCoords::getCoord( int idx ) const
{
    Threads::Locker locker( lock_ );
    const int sz = mGetOsgVec2Arr(osgcoords_)->size();

    if ( idx<0 || idx>=sz || mIsFreeIdx(idx) )
	return Coord3::udf();

    return Coord3( Conv::to<Coord>((*mGetOsgVec2Arr(osgcoords_))[idx]), 0.0 );
}


void TextureCoords::clear()
{
    Threads::Locker locker( lock_, Threads::Locker::WriteLock );
    mGetOsgVec2Arr( osgcoords_ )->clear();
    nrfreecoords_ = 0;
    lastsearchedidx_ = -1;
}


int TextureCoords::nextID( int previd ) const
{
    if ( previd < -1 )
	return -1;

    Threads::Locker locker( lock_ );
    const int sz = mGetOsgVec2Arr(osgcoords_)->size();

    for ( int idx=previd+1; idx<sz; idx++ )
    {
	if ( !mIsFreeIdx(idx) )
	    return idx;
    }

    return -1;
}


void TextureCoords::removeCoord( int idx )
{
    Threads::Locker locker( lock_ );
    int sz = mGetOsgVec2Arr(osgcoords_)->size();

    if ( idx<0 || idx>=sz || mIsFreeIdx(idx) )
	return;

    locker.convertToWriteLock();
    (*mGetOsgVec2Arr(osgcoords_))[idx] = mFreeOsgVec2;
    nrfreecoords_++;

    while ( sz && mIsFreeIdx(sz-1) )
    {
	mGetOsgVec2Arr(osgcoords_)->pop_back();
	nrfreecoords_--;
	sz--;
    }
}


int TextureCoords::searchFreeIdx()
{
    Threads::Locker locker( lock_ );
    const int sz = mGetOsgVec2Arr(osgcoords_)->size();

    if ( nrfreecoords_ > 0 )
    {
	locker.convertToWriteLock();

	for ( int count=0; count<sz; count++ )
	{
	    lastsearchedidx_++;
	    if ( lastsearchedidx_ >= sz )
		lastsearchedidx_ = 0;

	    if ( mIsFreeIdx(lastsearchedidx_) )
		return lastsearchedidx_;
	}
    }

    return sz;
}


} // namespace visBase
