/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 visBase::OSGNodeBundleGroup raw-node statics: attach a backend node that
 has no DataObject to an object's group. Checks the OSG graph they produce.
 No viewer, no GPU.

-*/

#include "testprog.h"

#include "osgnodebundle.h"
#include "visbackend.h"
#include "viscamera.h"
#include "visobject.h"

#include "moddepmgr.h"
#include "thread.h"

#include <osg/Group>
#include <osg/StateSet>


namespace
{

class TestVisual : public visBase::VisualObjectImpl
{
public:
			TestVisual( const char* key )
			    : visBase::VisualObjectImpl(key,false)
			{}
};


const osg::Node* parentOf( const osg::Node* node )
{
    return node && node->getNumParents()==1 ? node->getParent(0) : nullptr;
}


//! The node of the visual object's children group
const osg::Node* childGroupNode( const visBase::VisualObjectImpl& vis )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( vis, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    return grp && grp->getNumChildren()==1 ? grp->getChild(0) : nullptr;
}

} // namespace


static bool testRawNodeStatics()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<TestVisual> vis = new TestVisual( key );
    const osg::Node* groupnode = visBase::OSGNodeBundle::node( *vis, true );
    const osg::Group* group = groupnode ? groupnode->asGroup() : nullptr;
    const osg::Node* childgrp = childGroupNode( *vis );
    mRunStandardTest( group && childgrp,
		      "The visual has a group with a children group" );

    osg::ref_ptr<osg::Node> raw = new osg::Group;
    mRunStandardTest(
	visBase::OSGNodeBundleGroup::addChildNode(*vis,raw.get()),
	"addChildNode adds the node" );
    mRunStandardTest( parentOf(raw.get())==groupnode &&
		      group->getNumChildren()==2 &&
		      group->getChild(0)==childgrp &&
		      group->getChild(1)==raw.get(),
		      "The raw node sits in the visual's group next to the "
		      "children group" );
    mRunStandardTest(
	visBase::OSGNodeBundleGroup::childNodeIndex(*vis,raw.get())==1,
	"childNodeIndex finds the raw node" );

    vis->getMaterial();
    const osg::StateSet* ss = visBase::OSGNodeBundle::stateSet( *vis );
    mRunStandardTest( ss && ss==group->getStateSet() &&
		      ss->getAttribute(osg::StateAttribute::MATERIAL),
		      "Node states on the group reach the raw node" );

    mRunStandardTest(
	visBase::OSGNodeBundleGroup::removeChildNode(*vis,raw.get()),
	"removeChildNode removes the node" );
    mRunStandardTest(
	visBase::OSGNodeBundleGroup::childNodeIndex(*vis,raw.get())==-1 &&
	raw->getNumParents()==0,
	"childNodeIndex is -1 after removeChildNode" );

    RefMan<visBase::Camera> cam = visBase::Camera::create( key );
    mRunStandardTest( cam.ptr() &&
	!visBase::OSGNodeBundleGroup::addChildNode(*cam,raw.get()) &&
	visBase::OSGNodeBundleGroup::childNodeIndex(*cam,raw.get())==-1 &&
	!visBase::OSGNodeBundleGroup::removeChildNode(*cam,raw.get()),
	"On a non-group object the statics return false/-1" );
    return true;
}


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    if ( !testRawNodeStatics() )
	return 1;

    return 0;
}
