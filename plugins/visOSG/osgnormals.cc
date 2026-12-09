/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgnormals.h"


namespace visBase
{

OSGNormals::OSGNormals()
    : Normals(sKeyOSGBackend())
    , arr_(new osg::Vec3Array)
{
}


OSGNormals::~OSGNormals()
{
}


int OSGNormals::arraySize() const
{
    return int( arr_->size() );
}


void OSGNormals::resizeArray( int sz )
{
    arr_->resize( sz );
}


void OSGNormals::clearArray()
{
    arr_->clear();
}


void OSGNormals::pushArray( const Coord3& normal )
{
    arr_->push_back( Conv::to<osg::Vec3f>(normal) );
}


void OSGNormals::setArrayNormal( int idx, const Coord3& normal )
{
    if ( idx<0 || idx>=arraySize() )
	return;

    (*arr_)[idx] = Conv::to<osg::Vec3f>( normal );
}


Coord3 OSGNormals::getArrayNormal( int idx ) const
{
    if ( idx<0 || idx>=arraySize() )
	return Coord3::udf();

    return Conv::to<Coord3>( (*arr_)[idx] );
}


void OSGNormals::popArray()
{
    if ( !arr_->empty() )
	arr_->pop_back();
}


osg::Vec3Array* OSGNormals::osgArray()
{
    return arr_.get();
}


const osg::Vec3Array* OSGNormals::osgArray() const
{
    return arr_.get();
}

} // namespace visBase
