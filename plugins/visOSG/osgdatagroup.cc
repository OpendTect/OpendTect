/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgdatagroup.h"

#include "visbackend.h"

#include <osg/Group>


namespace visBase
{

OSGDataObjectGroup::OSGDataObjectGroup( const char* backendkey )
    : DataObject(backendkey)
    , DataObjectGroup(backendkey)
    , OSGDataObject()
{
    setGroup( new osg::Group );
}


void OSGDataObjectGroup::setGroup( osg::Group* grp )
{
    osggroup_ = grp;
    setNode( grp );
}


OSGDataObjectGroup::~OSGDataObjectGroup()
{
}


OSGGroup::OSGGroup()
    : DataObject(sKeyOSGBackend())
    , DataObjectGroup(sKeyOSGBackend())
    , OSGDataObjectGroup(sKeyOSGBackend())
{
}


OSGGroup::~OSGGroup()
{
}


void OSGDataObjectGroup::setPixelDensity( float dpi )
{
    OSGDataObject::setPixelDensity( dpi );
    DataObjectGroup::setPixelDensity( dpi );
}


static osg::Node* childNode( DataObject* no )
{
    mDynamicCastGet(OSGDataObject*,osgobj,no)
    return osgobj ? osgobj->node() : nullptr;
}


void OSGDataObjectGroup::attachNode( DataObject* no )
{
    osg::Node* child = childNode( no );
    if ( osggroup_ && child )
	osggroup_->addChild( child );
}


void OSGDataObjectGroup::insertNode( int idx, DataObject* no )
{
    osg::Node* child = childNode( no );
    if ( osggroup_ && child )
	osggroup_->insertChild( idx, child );
}


void OSGDataObjectGroup::detachNode( DataObject* no )
{
    osg::Node* child = childNode( no );
    if ( osggroup_ && child )
	osggroup_->removeChild( child );
}


void OSGScene::setName( const char* newname )
{
    OSGDataObject::setName( newname );
    nameChanged.trigger();
}

} // namespace visBase
