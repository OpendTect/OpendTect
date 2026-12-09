/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 visBase::VisualObjectImpl is backend-neutral: its group node, children,
 material and setGroupNode go through the node bundle, and its children live
 in a DataObjectGroup whose node is a child of the object's node. Checks the
 OSG graph it produces. No viewer, no GPU.

-*/

#include "testprog.h"

#include "osgnodebundle.h"
#include "visbackend.h"
#include "visdataman.h"
#include "visevent.h"
#include "vismaterial.h"
#include "visobject.h"
#include "visscene.h"
#include "vistransform.h"

#include "moddepmgr.h"
#include "thread.h"

#include <osg/Group>
#include <osg/StateSet>
#include <osg/Switch>


namespace
{

class TestVisual : public visBase::VisualObjectImpl
{
public:
			TestVisual( const char* key )
			    : visBase::VisualObjectImpl(key,false)
			{}

    int			addTestChild( visBase::DataObject* obj )
			{ return addChild( obj ); }
    void		removeTestChild( visBase::DataObject* obj )
			{ removeChild( obj ); }
    int			testChildIndex( const visBase::DataObject* obj ) const
			{ return childIndex( obj ); }
    void		setTestGroupNode( visBase::DataObjectGroup* grp )
			{ setGroupNode( grp ); }
    void		setTestChildGroup( visBase::DataObjectGroup& grp )
			{ setChildGroup( grp ); }

    void		setSceneEventCatcher(
				visBase::EventCatcher* ec ) override
			{ eventcatcher_ = ec; }

    visBase::EventCatcher* eventcatcher_	= nullptr;
    int			nrmaterialchanges_	= 0;

protected:

    void		materialChangeCB( CallBacker* cb ) override
			{
			    VisualObjectImpl::materialChangeCB( cb );
			    nrmaterialchanges_++;
			}
};


const osg::Node* parentOf( const osg::Node* node )
{
    return node && node->getNumParents()==1 ? node->getParent(0) : nullptr;
}


//! The node of the visual object's children group
const osg::Node* childGroupNode( const TestVisual& vis )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( vis, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    return grp && grp->getNumChildren()==1 ? grp->getChild(0) : nullptr;
}

} // namespace


static bool testCreateGroup()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::DataObjectGroup> grp =
				visBase::DataObjectGroup::create( key );
    mRunStandardTest( grp, "DataObjectGroup::create makes a group" );
    mRunStandardTest( visBase::NodeBundleGroup::get(*grp),
		      "Its bundle has the child operations" );
    const osg::Node* node = visBase::OSGNodeBundle::node( *grp, true );
    mRunStandardTest( node && node->asGroup(), "Its OSG node is a group" );
    mRunStandardTest( grp->passesSettingsDown(),
		      "A group passes settings down by default" );
    mRunStandardTest( !visBase::DataObjectGroup::create(""),
		      "No group without a backend key" );

    RefMan<visBase::Transformation> trans =
				visBase::Transformation::create( key );
    mRunStandardTest( visBase::NodeBundleGroup::get(*trans),
		      "A Transformation's bundle has the child operations" );
    return true;
}


static bool testGroup( TestVisual& vis )
{
    mRunStandardTest( StringView(vis.backendKey())==visBase::sKeyOSGBackend(),
		      "The visual object has the key it was made with" );
    mRunStandardTest( vis.nodeBundle(), "The visual object has a bundle" );
    const osg::Node* node = visBase::OSGNodeBundle::node( vis, true );
    mRunStandardTest( node && node->asGroup(), "Its OSG node is a group" );
    mRunStandardTest( visBase::NodeBundleGroup::get(vis),
		      "Its bundle has the child operations" );

    const osg::Node* childgrpnode = childGroupNode( vis );
    mRunStandardTest( childgrpnode && childgrpnode->asGroup(),
		      "Its only child node is the children group" );
    const VisID grpid = visBase::OSGNodeBundle::getID( childgrpnode );
    auto* childgrp = dCast(visBase::DataObjectGroup*,
			   visBase::DM().getObject(grpid));
    mRunStandardTest( childgrp && grpid!=vis.id(),
		      "The children group is a DataObjectGroup of its own" );
    mRunStandardTest( !childgrp->passesSettingsDown(),
		      "The children group does not pass settings down" );
    return true;
}


static bool testChildren( TestVisual& vis, visBase::Transformation& trans )
{
    const osg::Node* group = visBase::OSGNodeBundle::node( vis, true );
    const osg::Node* transnode = visBase::OSGNodeBundle::node( trans );
    mRunStandardTest( vis.addTestChild(&trans)==0,
		      "addChild returns index 0" );
    mRunStandardTest( parentOf(transnode)==childGroupNode(vis) &&
		      parentOf(parentOf(transnode))==group,
		      "The child is under the children group, under the "
		      "visual object's group" );
    mRunStandardTest( vis.testChildIndex(&trans)==0, "childIndex is 0" );

    vis.removeTestChild( &trans );
    mRunStandardTest( transnode->getNumParents()==0,
		      "The removed child has no parent" );
    mRunStandardTest( vis.testChildIndex(&trans)==-1,
		      "childIndex of a removed child is -1" );
    return true;
}


static bool testOrderAndLifetime( TestVisual& vis )
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Transformation> t0 = visBase::Transformation::create(key);
    RefMan<visBase::Transformation> t1 = visBase::Transformation::create(key);
    RefMan<visBase::Transformation> t2 = visBase::Transformation::create(key);
    vis.addTestChild( t0.ptr() );
    vis.addTestChild( t1.ptr() );
    vis.addTestChild( t2.ptr() );
    mRunStandardTest( vis.testChildIndex(t0.ptr())==0 &&
		      vis.testChildIndex(t1.ptr())==1 &&
		      vis.testChildIndex(t2.ptr())==2,
		      "Children keep the order they were added in" );
    mRunStandardTest( vis.addTestChild(t1.ptr())==1 &&
		      vis.testChildIndex(t2.ptr())==2,
		      "Adding a child twice keeps it once" );

    vis.removeTestChild( t1.ptr() );
    mRunStandardTest( vis.testChildIndex(t0.ptr())==0 &&
		      vis.testChildIndex(t1.ptr())==-1 &&
		      vis.testChildIndex(t2.ptr())==1,
		      "Removing a child keeps the order of the others" );

    const VisID id2 = t2->id();
    t2 = nullptr;
    visBase::DataObject* kept = visBase::DM().getObject( id2 );
    mRunStandardTest( kept && vis.testChildIndex(kept)==1,
		      "A child stays alive while it is a child" );
    vis.removeTestChild( kept );
    mRunStandardTest( !visBase::DM().getObject(id2),
		      "A removed child without other owners is deleted" );

    vis.removeTestChild( t0.ptr() );
    return true;
}


static bool testPickPath( TestVisual& vis, visBase::Transformation& child )
{
    // The IDs the event catcher collects, from the picked node upwards
    vis.addTestChild( &child );
    TypeSet<VisID> ids;
    const osg::Node* node = visBase::OSGNodeBundle::node( child, true );
    while ( node )
    {
	const VisID id = visBase::OSGNodeBundle::getID( node );
	if ( id.isValid() )
	    ids += id;

	node = parentOf( node );
    }

    const VisID grpid =
		visBase::OSGNodeBundle::getID( childGroupNode(vis) );
    mRunStandardTest( ids.size()==3 && ids[0]==child.id() &&
		      ids[1]==grpid && ids[2]==vis.id(),
		      "Pick path: the child, the children group, the object" );
    vis.removeTestChild( &child );
    return true;
}


static bool testMaterial( TestVisual& vis )
{
    visBase::Material* mat = vis.getMaterial();
    mRunStandardTest( mat, "getMaterial creates a material" );

    const osg::StateSet* ss = visBase::OSGNodeBundle::stateSet( vis );
    mRunStandardTest( ss && ss->getAttribute(osg::StateAttribute::MATERIAL),
		      "The group's state set has the material" );

    const int nrchanges = vis.nrmaterialchanges_;
    mat->setTransparency( 0.5f );
    mRunStandardTest( vis.nrmaterialchanges_ > nrchanges,
		      "materialChangeCB is called on a material change" );
    mRunStandardTest(
	ss->getRenderingHint()==osg::StateSet::TRANSPARENT_BIN &&
	ss->getAttribute(osg::StateAttribute::BLENDFUNC),
	"A transparent material gives blending and the transparent bin" );

    mat->setTransparency( 0.f );
    mRunStandardTest( ss->getRenderingHint()==osg::StateSet::OPAQUE_BIN &&
		      !ss->getAttribute(osg::StateAttribute::BLENDFUNC),
		      "An opaque material gives no blending and the opaque bin" );
    return true;
}


static bool testOnOff( TestVisual& vis )
{
    const osg::Node* content = visBase::OSGNodeBundle::node( vis, true );
    vis.turnOn( false );
    const osg::Node* shown = visBase::OSGNodeBundle::node( vis );
    mRunStandardTest( shown && shown!=content &&
		      dynamic_cast<const osg::Switch*>(shown),
		      "Turned off, the visible node is the off-switch" );
    vis.turnOn( true );
    mRunStandardTest( visBase::OSGNodeBundle::node(vis)==content,
		      "Turned on, the visible node is the group again" );
    return true;
}


static bool testScene( TestVisual& vis )
{
    RefMan<visBase::Scene> scene =
		visBase::Scene::create( visBase::sKeyOSGBackend() );
    mRunStandardTest( scene, "The scene is made" );
    scene->addObject( &vis );
    mRunStandardTest( vis.eventcatcher_==&scene->eventCatcher(),
		      "addObject hands the scene's event catcher over" );
    scene->removeObject( scene->getFirstIdx(&vis) );
    return true;
}


static bool testGroupNode( TestVisual& vis, visBase::Transformation& child )
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Transformation> newroot =
				visBase::Transformation::create( key );
    vis.addTestChild( &child );
    vis.setTestGroupNode( newroot.ptr() );

    const osg::Node* rootnode = visBase::OSGNodeBundle::node( *newroot, true );
    mRunStandardTest( visBase::OSGNodeBundle::node(vis,true)==rootnode,
		      "setGroupNode makes the other object's node its node" );

    const osg::Node* childnode = visBase::OSGNodeBundle::node( child );
    const osg::Node* childgrpnode = parentOf( childnode );
    bool movedgroup = false;
    for ( unsigned int idx=0; childgrpnode &&
			      idx<childgrpnode->getNumParents(); idx++ )
    {
	if ( childgrpnode->getParent(idx)==rootnode )
	    movedgroup = true;
    }

    mRunStandardTest( movedgroup,
	"setGroupNode moves the children group into the new group" );
    mRunStandardTest( vis.testChildIndex(&child)==0,
		      "The moved child is still a child" );

    RefMan<visBase::Transformation> later =
				visBase::Transformation::create( key );
    vis.addTestChild( later.ptr() );
    mRunStandardTest(
	parentOf(visBase::OSGNodeBundle::node(*later))==childgrpnode,
	"A child added later lands in the moved children group" );
    return true;
}


static bool testSetChildGroup()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<TestVisual> vis = new TestVisual( key );
    RefMan<visBase::Transformation> first =
				visBase::Transformation::create( key );
    RefMan<visBase::Transformation> second =
				visBase::Transformation::create( key );
    vis->addTestChild( first.ptr() );

    RefMan<visBase::Transformation> grp =
				visBase::Transformation::create( key );
    vis->setTestChildGroup( *grp );
    mRunStandardTest( childGroupNode(*vis)==
			visBase::OSGNodeBundle::node(*grp,true),
		      "setChildGroup puts the new group under the object" );
    mRunStandardTest( grp->getFirstIdx(first.ptr())==0 &&
		      vis->testChildIndex(first.ptr())==0,
		      "setChildGroup moves the existing children" );
    mRunStandardTest( !grp->passesSettingsDown(),
		      "The new children group does not pass settings down" );

    vis->addTestChild( second.ptr() );
    mRunStandardTest( grp->getFirstIdx(second.ptr())==1,
		      "A child added later lands in the new group" );
    return true;
}


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    const char* key = visBase::sKeyOSGBackend();
    RefMan<TestVisual> vis = new TestVisual( key );
    RefMan<visBase::Transformation> trans =
				visBase::Transformation::create( key );
    if ( !testCreateGroup() || !testGroup(*vis) ||
	 !testChildren(*vis,*trans) || !testOrderAndLifetime(*vis) ||
	 !testPickPath(*vis,*trans) || !testMaterial(*vis) ||
	 !testOnOff(*vis) || !testScene(*vis) ||
	 !testGroupNode(*vis,*trans) || !testSetChildGroup() )
	return 1;

    return 0;
}
