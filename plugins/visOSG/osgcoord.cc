/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgcoord.h"

#include "visosg.h"

#include "undefval.h"

#include <osg/Array>


namespace visBase
{

OSGCoordinates::OSGCoordinates()
    : Coordinates(sKeyOSGBackend())
    , arr_(new osg::Vec3Array)
{
    refOsgPtr( arr_ );
}


OSGCoordinates::~OSGCoordinates()
{
    unRefOsgPtr( arr_ );
}


int OSGCoordinates::arraySize() const
{
    return arr_ ? (int)arr_->size() : 0;
}


void OSGCoordinates::resizeArray( int sz )
{
    if ( arr_ )
	arr_->resize( sz );
}


void OSGCoordinates::clearArray()
{
    if ( arr_ )
	arr_->clear();
}


void OSGCoordinates::pushArray( const Coord3& pos )
{
    if ( arr_ )
	arr_->push_back( Conv::to<osg::Vec3>(pos) );
}


void OSGCoordinates::insertArray( int idx, const Coord3& pos )
{
    if ( !arr_ || idx<0 || idx>(int)arr_->size() )
	return;

    arr_->insert( arr_->begin()+idx, Conv::to<osg::Vec3f>(pos) );
    arr_->dirty();
}


void OSGCoordinates::setArrayPos( int idx, const Coord3& pos )
{
    if ( !arr_ )
	return;

    if ( idx>=(int)arr_->size() )
	arr_->resize( idx+1 );

    (*arr_)[idx] = Conv::to<osg::Vec3f>( pos );
    arr_->dirty();
}


Coord3 OSGCoordinates::getArrayPos( int idx ) const
{
    if ( !arr_ || idx<0 || idx>=(int)arr_->size() )
	return Coord3::udf();

    const osg::Vec3& v = (*arr_)[idx];
    return Coord3( v[0], v[1], v[2] );
}


bool OSGCoordinates::isArrayPosDefined( int idx ) const
{
    if ( !arr_ || idx<0 || idx>=(int)arr_->size() )
	return false;

    const osg::Vec3& v = (*arr_)[idx];
    return !mIsUdf(v[0]) && !mIsUdf(v[1]) && !mIsUdf(v[2]);
}


void OSGCoordinates::eraseArray( int idx )
{
    if ( !arr_ || idx<0 || idx>=(int)arr_->size() )
	return;

    arr_->erase( arr_->begin()+idx );
    arr_->dirty();
}


void OSGCoordinates::dirtyArray() const
{
    if ( arr_ )
	arr_->dirty();
}


void OSGCoordinates::copyArrayFrom( const Coordinates& oth )
{
    const auto* src = dynamic_cast<const OSGCoordinates*>( &oth );
    if ( arr_ && src && src->arr_ )
	*arr_ = *src->arr_;
}


void OSGCoordinates::setArrayAllZ( const float* vals, int sz, float scale,
				   float trans, bool dotransf )
{
    if ( !arr_ || !vals )
	return;

    if ( sz!=(int)arr_->size() )
	arr_->resize( sz );

    for ( int idx=0; idx<sz; idx++ )
    {
	const float z = vals[idx];
	if ( dotransf && !mIsUdf(z) )
	    (*arr_)[idx].z() = z * scale + trans;
	else
	    (*arr_)[idx].z() = z;
    }

    arr_->dirty();
}


osg::Array* OSGCoordinates::osgArray()
{
    return arr_;
}


const osg::Array* OSGCoordinates::osgArray() const
{
    return arr_;
}

} // namespace visBase
