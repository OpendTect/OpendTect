/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 The OSG graph of a visBase::Scene must match main: the children of the
 scene go into the inner group that carries the directional light, not into
 the scene root next to it. No viewer, no GPU.

-*/

#include "testprog.h"

#include "osgnodebundle.h"
#include "visbackend.h"
#include "vislight.h"
#include "visscene.h"
#include "vistransform.h"

#include "moddepmgr.h"
#include "thread.h"

#include <osg/Group>
#include <osg/StateSet>


static bool hasLight( const osg::StateSet* ss )
{
    if ( !ss )
	return false;

    for ( const auto& attr : ss->getAttributeList() )
    {
	if ( attr.first.first == osg::StateAttribute::LIGHT )
	    return true;
    }

    return false;
}


static bool isUnderLight( const osg::Node* node, const osg::Node* root )
{
    while ( node && node->getNumParents() )
    {
	node = node->getParent( 0 );
	if ( hasLight(node->getStateSet()) )
	    return true;

	if ( node == root )
	    break;
    }

    return false;
}


static bool testSceneChildren()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Scene> scene = visBase::Scene::create( key );
    RefMan<visBase::Transformation> trans =
				visBase::Transformation::create( key );
    mRunStandardTest( scene && trans, "Scene and transformation are made" );

    const osg::Node* root = visBase::OSGNodeBundle::node( *scene );
    const osg::Node* transnode = visBase::OSGNodeBundle::node( *trans );
    mRunStandardTest( root && transnode, "Both have an OSG node" );
    mRunStandardTest( scene->getDirectionalLight(),
		      "The scene has a directional light" );

    scene->addObject( trans.ptr() );
    mRunStandardTest( transnode->getNumParents()==1,
		      "The added child has one parent" );
    mRunStandardTest( transnode->getParent(0) != root,
		      "The child is not directly under the scene root" );
    mRunStandardTest( isUnderLight(transnode,root),
		      "The child is under the directional light's state set" );

    const osg::Group* childparent = transnode->getParent( 0 );
    mRunStandardTest( childparent->getNumParents()==1 &&
		      childparent->getParent(0)==root,
		      "The child's group sits directly under the scene root" );

    scene->removeObject( scene->getFirstIdx(trans.ptr()) );
    mRunStandardTest( transnode->getNumParents()==0,
		      "The removed child has no parent anymore" );

    return true;
}


static bool testLightRemoval()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Scene> scene = visBase::Scene::create( key );
    RefMan<visBase::Transformation> trans =
				visBase::Transformation::create( key );
    scene->addObject( trans.ptr() );

    const osg::Node* transnode = visBase::OSGNodeBundle::node( *trans );
    const osg::Group* childparent = transnode->getParent( 0 );
    mRunStandardTest( hasLight(childparent->getStateSet()),
		      "The light is on the group of the children" );

    scene->getDirectionalLight()->detach( scene.ptr() );
    mRunStandardTest( !hasLight(childparent->getStateSet()),
		      "Detaching the light removes it from that group" );

    return true;
}


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    if ( !testSceneChildren() || !testLightRemoval() )
	return 1;

    return 0;
}
