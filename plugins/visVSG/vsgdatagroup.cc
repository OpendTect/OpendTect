/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgdatagroup.h"

#include "vsgnodebundle.h"

#include <vsg/nodes/Group.h>


namespace visBase
{

VSGScene::VSGScene()
    : DataObject(sKeyVSGBackend())
    , DataObjectGroup(sKeyVSGBackend())
    , Scene(sKeyVSGBackend())
{
    vsg::ref_ptr<vsg::Group> grp = vsg::Group::create();
    root_ = grp.get();
    VSGNodeBundle::setNode( *this, root_ );
}


VSGScene::~VSGScene()
{
}

} // namespace visBase
