/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgdatagroup.h"
#include "vsgdataobject.h"
#include "visbackend.h"

#include <algorithm>

#include <vsg/nodes/Group.h>


namespace visBase
{

VSGDataObjectGroup::VSGDataObjectGroup( const char* backendkey )
    : DataObject(backendkey)
    , DataObjectGroup(backendkey)
    , VSGDataObject()
{
    vsg::ref_ptr<vsg::Group> grp = vsg::Group::create();
    setGroup( grp.get() );
}


VSGDataObjectGroup::~VSGDataObjectGroup()
{
}


void VSGDataObjectGroup::setGroup( vsg::Group* grp )
{
    vsggroup_ = grp;
    setNode( grp );
}


void VSGDataObjectGroup::setPixelDensity( float dpi )
{
    VSGDataObject::setPixelDensity( dpi );
    DataObjectGroup::setPixelDensity( dpi );
}


static vsg::Node* childNode( DataObject* no )
{
    mDynamicCastGet(VSGDataObject*,vsgobj,no)
    return vsgobj ? vsgobj->node() : nullptr;
}


void VSGDataObjectGroup::attachNode( DataObject* no )
{
    vsg::Node* child = childNode( no );
    if ( vsggroup_ && child )
	vsggroup_->addChild( vsg::ref_ptr<vsg::Node>(child) );
}


void VSGDataObjectGroup::insertNode( int idx, DataObject* no )
{
    vsg::Node* child = childNode( no );
    if ( !vsggroup_ || !child )
	return;

    if ( idx<0 || idx>(int)vsggroup_->children.size() )
	idx = (int)vsggroup_->children.size();

    vsggroup_->children.insert( vsggroup_->children.begin()+idx,
				vsg::ref_ptr<vsg::Node>(child) );
}


void VSGDataObjectGroup::detachNode( DataObject* no )
{
    vsg::Node* child = childNode( no );
    if ( !vsggroup_ || !child )
	return;

    auto& kids = vsggroup_->children;
    const vsg::ref_ptr<vsg::Node> childref( child );
    kids.erase( std::remove(kids.begin(),kids.end(),childref), kids.end() );
}


VSGScene::VSGScene()
    : DataObject(sKeyVSGBackend())
    , DataObjectGroup(sKeyVSGBackend())
    , Scene(sKeyVSGBackend())
    , VSGDataObjectGroup(sKeyVSGBackend())
{
}


void VSGScene::setName( const char* newname )
{
    VSGDataObject::setName( newname );
    nameChanged.trigger();
}


VSGScene::~VSGScene()
{
}

} // namespace visBase
