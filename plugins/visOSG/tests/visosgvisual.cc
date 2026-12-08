/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 visBase::VisualObjectImpl is backend-neutral: its group node, children,
 material and setGroupNode go through the node bundle. Checks the OSG graph
 it produces. No viewer, no GPU.

-*/

#include "testprog.h"

#include "osgnodebundle.h"
#include "visbackend.h"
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
    void		setTestGroupNode( visBase::DataObject* obj )
			{ setGroupNode( obj ); }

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

} // namespace


static bool testGroup( TestVisual& vis )
{
    mRunStandardTest( StringView(vis.backendKey())==visBase::sKeyOSGBackend(),
		      "The visual object has the key it was made with" );
    mRunStandardTest( vis.nodeBundle(), "The visual object has a bundle" );
    const osg::Node* node = visBase::OSGNodeBundle::node( vis, true );
    mRunStandardTest( node && node->asGroup(), "Its OSG node is a group" );
    return true;
}


static bool testChildren( TestVisual& vis, visBase::Transformation& trans )
{
    const osg::Node* group = visBase::OSGNodeBundle::node( vis, true );
    const osg::Node* transnode = visBase::OSGNodeBundle::node( trans );
    mRunStandardTest( vis.addTestChild(&trans)==0,
		      "addChild returns index 0" );
    mRunStandardTest( transnode->getNumParents()==1 &&
		      transnode->getParent(0)==group,
		      "The child is under the visual object's group" );
    mRunStandardTest( vis.testChildIndex(&trans)==0, "childIndex is 0" );

    vis.removeTestChild( &trans );
    mRunStandardTest( transnode->getNumParents()==0,
		      "The removed child has no parent" );
    mRunStandardTest( vis.testChildIndex(&trans)==-1,
		      "childIndex of a removed child is -1" );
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
    bool movedchild = false;
    for ( unsigned int idx=0; idx<childnode->getNumParents(); idx++ )
    {
	if ( childnode->getParent(idx)==rootnode )
	    movedchild = true;
    }

    mRunStandardTest( movedchild,
		      "setGroupNode moves the children into the new group" );
    mRunStandardTest( vis.testChildIndex(&child)==0,
		      "The moved child is found in the new group" );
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
    if ( !testGroup(*vis) || !testChildren(*vis,*trans) ||
	 !testMaterial(*vis) || !testOnOff(*vis) || !testScene(*vis) ||
	 !testGroupNode(*vis,*trans) )
	return 1;

    return 0;
}
