/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgtexturecoords.h"


namespace visBase
{

OSGTextureCoords::OSGTextureCoords()
    : TextureCoords(sKeyOSGBackend())
    , arr_(new osg::Vec2Array)
{
}


OSGTextureCoords::~OSGTextureCoords()
{
}


int OSGTextureCoords::arraySize() const
{
    return int( arr_->size() );
}


void OSGTextureCoords::resizeArray( int sz )
{
    arr_->resize( sz );
}


void OSGTextureCoords::clearArray()
{
    arr_->clear();
}


void OSGTextureCoords::pushArray( const Coord& pos )
{
    arr_->push_back( Conv::to<osg::Vec2f>(pos) );
}


void OSGTextureCoords::setArrayCoord( int idx, const Coord& pos )
{
    if ( idx<0 || idx>=arraySize() )
	return;

    (*arr_)[idx] = Conv::to<osg::Vec2f>( pos );
}


Coord OSGTextureCoords::getArrayCoord( int idx ) const
{
    if ( idx<0 || idx>=arraySize() )
	return Coord::udf();

    return Conv::to<Coord>( (*arr_)[idx] );
}


void OSGTextureCoords::popArray()
{
    if ( !arr_->empty() )
	arr_->pop_back();
}


void OSGTextureCoords::copyArrayFrom( const TextureCoords& oth )
{
    const auto* src = dCast(const OSGTextureCoords*,&oth);
    if ( src )
	*arr_ = *src->arr_;
}


osg::Vec2Array* OSGTextureCoords::osgArray()
{
    return arr_.get();
}


const osg::Vec2Array* OSGTextureCoords::osgArray() const
{
    return arr_.get();
}

} // namespace visBase
