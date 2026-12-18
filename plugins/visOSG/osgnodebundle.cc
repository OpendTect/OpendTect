/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgnodebundle.h"

#include "filepath.h"
#include "keystrs.h"
#include "visbackend.h"
#include "visdatagroup.h"
#include "visobject.h"

#include <osg/Group>
#include <osg/Node>
#include <osg/StateSet>
#include <osg/Switch>
#include <osg/ValueObject>
#include <osgDB/WriteFile>
#include <osgViewer/CompositeViewer>

#include <string>

namespace visBase
{
    osgViewer::CompositeViewer* OSGNodeBundle::commonviewer_ = nullptr;
    static std::string idstr( sKey::ID() );
} // namespace visBase


visBase::OSGNodeBundle::OSGNodeBundle( DataObject& owner )
    : NodeBundle(owner)
{
}


visBase::OSGNodeBundle::~OSGNodeBundle()
{
    detachNodeStates();
}


void visBase::OSGNodeBundle::detachNodeStates()
{
    osg::ref_ptr<osg::StateSet> stateset = getStateSet();
    for ( auto* nodestate : nodestates_ )
	nodestate->detachStateSet( stateset );
}


void visBase::OSGNodeBundle::setNode( DataObject& obj,
				      const osg::ref_ptr<osg::Node>& node )
{
    auto* nb = dCast(OSGNodeBundle*,obj.nodeBundle());
    if ( !nb )
    {
	// Scene and Transformation set their own node, and need the group
	// operations as well
	auto* grp = dCast(DataObjectGroup*,&obj);
	if ( grp )
	    nb = new OSGNodeBundleGroup( *grp );
	else
	    nb = new OSGNodeBundle( obj );

	install( obj, nb );
    }

    nb->setBundleNode( node );
}


void visBase::OSGNodeBundle::setBundleNode(
				const osg::ref_ptr<osg::Node>& node )
{
    node_ = node;
    updateNodeData();
    if ( !offswitch_ && !ownerIsOn() )
    {
	// Turned off before the first node: the parents get the off-switch
	offswitch_ = new osg::Switch;
	offswitch_->setAllChildrenOff();
    }

    if ( offswitch_ )
    {
	offswitch_->removeChildren( 0, offswitch_->getNumChildren() );
	if ( !ownerIsOn() && node_ )
	    offswitch_->addChild( node_.get() );
    }
}


osg::Node* visBase::OSGNodeBundle::node( DataObject& obj, bool skipswitch )
{
    auto* nb = dCast(OSGNodeBundle*,obj.nodeBundle());
    return nb ? nb->getNode( skipswitch ) : nullptr;
}


const osg::Node* visBase::OSGNodeBundle::node( const DataObject& obj,
					       bool skipswitch )
{
    const auto* nb = dCast(const OSGNodeBundle*,obj.nodeBundle());
    return nb ? nb->getNode( skipswitch ) : nullptr;
}


bool visBase::OSGNodeBundle::ownerIsOn() const
{
    // The state that DataObject::turnOn switches, as in main: objects with
    // their own turnOn/isOn (volume, texture channels, ...) leave it alone
    return owner_.DataObject::isOn();
}


osg::Node* visBase::OSGNodeBundle::getNode( bool skipswitch )
{
    return ownerIsOn() || skipswitch ? node_.get() : offswitch_.get();
}


const osg::Node* visBase::OSGNodeBundle::getNode( bool skipswitch ) const
{
    return ownerIsOn() || skipswitch ? node_.get() : offswitch_.get();
}


osg::StateSet* visBase::OSGNodeBundle::stateSet( DataObject& obj )
{
    auto* nb = dCast(OSGNodeBundle*,obj.nodeBundle());
    return nb ? nb->getStateSet() : nullptr;
}


osg::Node* visBase::OSGNodeBundle::stateSetNode()
{
    return node_.get();
}


osg::StateSet* visBase::OSGNodeBundle::getStateSet()
{
    osg::Node* target = stateSetNode();
    return target ? target->getOrCreateStateSet() : nullptr;
}


void visBase::OSGNodeBundle::initClass()
{
    NodeBundleGroup::factory().addCreator(
		OSGNodeBundleGroup::createGroupBundle, sKeyOSGBackend() );
}


void visBase::OSGNodeBundle::updateNodeData()
{
    if ( !node_ )
	return;

    node_->setName( owner_.getName().buf() );
    node_->setUserValue( visBase::idstr, owner_.id().asInt() );
    node_->setNodeMask( owner_.traversalMask() );
}


void visBase::OSGNodeBundle::updateOffSwitch()
{
    if ( !offswitch_ )
    {
	offswitch_ = new osg::Switch;
	offswitch_->setAllChildrenOff();
    }

    if ( ownerIsOn() )
    {
	offswitch_->removeChildren( 0, offswitch_->getNumChildren() );
	const osg::Node::ParentList parents = offswitch_->getParents();
	for ( const auto& parent : parents )
	{
	    if ( node_ )
		parent->replaceChild( offswitch_.get(), node_.get() );
	    else
		parent->removeChild( offswitch_.get() );
	}
    }
    else if ( node_ )
    {
	const osg::Node::ParentList parents = node_->getParents();
	for ( const auto& parent : parents )
	    parent->replaceChild( node_.get(), offswitch_.get() );

	offswitch_->addChild( node_.get() );
    }
}


void visBase::OSGNodeBundle::addNodeState( NodeState* ns )
{
    auto* osgns = dCast(OSGNodeState*,ns);
    if ( !osgns )
    {
	pErrMsg("Not an OSG node state");
	return;
    }

    nodestates_ += osgns;
    osg::ref_ptr<osg::StateSet> stateset = getStateSet();
    if ( !stateset )
    {
	pErrMsg("Setting nodestate on class without stateset.");
	return;
    }

    osgns->attachStateSet( stateset );
}


void visBase::OSGNodeBundle::removeNodeState( NodeState* ns )
{
    auto* osgns = dCast(OSGNodeState*,ns);
    const int idx = nodestates_.indexOf( osgns );
    if ( !nodestates_.validIdx(idx) )
	return;

    osgns->detachStateSet( getStateSet() );
    nodestates_ -= osgns;
}


visBase::NodeState* visBase::OSGNodeBundle::getNodeState( int idx )
{
    return nodestates_.validIdx( idx ) ? nodestates_[idx] : nullptr;
}


VisID visBase::OSGNodeBundle::getID( const osg::Node* node )
{
    if ( node )
    {
	int objid;
	if ( node->getUserValue(visBase::idstr,objid) && objid>=0 )
	    return VisID( objid );
    }

    return VisID::udf();
}


void visBase::OSGNodeBundle::setPixelDensity( float dpi )
{
    for ( int idx=0; idx<nodestates_.size(); idx++ )
	nodestates_[idx]->setPixelDensity( dpi );
}


bool visBase::OSGNodeBundle::serialize( const char* filename, bool binary )
{
    osg::Node* curnode = getNode( false );
    if ( !curnode )
	return true;

    FilePath fp( filename );
    fp.setExtension( serializeExtension(), true );
    return osgDB::writeNodeFile( *curnode, std::string(fp.fullPath()) );
}


const char* visBase::OSGNodeBundle::serializeExtension() const
{
    return "osg";
}


void visBase::OSGNodeBundle::requestSingleRedraw()
{
    if ( commonviewer_ && commonviewer_->getNumViews() )
	commonviewer_->getView(0)->requestRedraw();
}


void visBase::OSGNodeBundle::setCommonViewer( osgViewer::CompositeViewer* nv )
{
    commonviewer_ = nv;
}


osgViewer::CompositeViewer* visBase::OSGNodeBundle::getCommonViewer()
{
    return commonviewer_;
}


// OSGNodeBundleGroup

visBase::OSGNodeBundleGroup::OSGNodeBundleGroup( DataObjectGroup& owner )
    : OSGNodeBundle(owner)
{
}


visBase::OSGNodeBundleGroup::OSGNodeBundleGroup( VisualObjectImpl& owner )
    : OSGNodeBundle(owner)
{
}


visBase::OSGNodeBundleGroup::~OSGNodeBundleGroup()
{
    // Before the base, while the child group's state set is still known
    detachNodeStates();
}


osg::Node* visBase::OSGNodeBundleGroup::stateSetNode()
{
    return childgroup_ ? childgroup_.get() : getNode( true );
}


void visBase::OSGNodeBundleGroup::setChildGroup( DataObject& obj,
						  osg::Group* grp )
{
    auto* nb = dCast(OSGNodeBundleGroup*,obj.nodeBundle());
    if ( !nb )
    {
	pFreeFnErrMsg("Set the node of a group before its child group");
	return;
    }

    nb->childgroup_ = grp;
}


bool visBase::OSGNodeBundleGroup::addChildNode( DataObject& obj,
						osg::Node* node )
{
    auto* nb = dCast(OSGNodeBundleGroup*,obj.nodeBundle());
    osg::Group* group = nb ? nb->getGroup() : nullptr;
    if ( !group || !node )
	return false;

    return group->addChild( node );
}


bool visBase::OSGNodeBundleGroup::removeChildNode( DataObject& obj,
						   osg::Node* node )
{
    auto* nb = dCast(OSGNodeBundleGroup*,obj.nodeBundle());
    osg::Group* group = nb ? nb->getGroup() : nullptr;
    if ( !group || !node )
	return false;

    return group->removeChild( node );
}


int visBase::OSGNodeBundleGroup::childNodeIndex( const DataObject& obj,
						 const osg::Node* node )
{
    const auto* nb = dCast(const OSGNodeBundleGroup*,obj.nodeBundle());
    const osg::Group* group = nb ? nb->getGroup() : nullptr;
    if ( !group || !node )
	return -1;

    const unsigned int idx = group->getChildIndex( node );
    return idx<group->getNumChildren() ? int(idx) : -1;
}


osg::Group* visBase::OSGNodeBundleGroup::getGroup()
{
    if ( childgroup_ )
	return childgroup_.get();

    osg::Node* nd = getNode( true );
    return nd ? nd->asGroup() : nullptr;
}


const osg::Group* visBase::OSGNodeBundleGroup::getGroup() const
{
    if ( childgroup_ )
	return childgroup_.get();

    const osg::Node* nd = getNode( true );
    return nd ? nd->asGroup() : nullptr;
}


visBase::NodeBundleGroup* visBase::OSGNodeBundleGroup::createGroupBundle(
							DataObject& obj )
{
    OSGNodeBundleGroup* nb = nullptr;
    if ( auto* grp = dCast(DataObjectGroup*,&obj) )
	nb = new OSGNodeBundleGroup( *grp );
    else if ( auto* vis = dCast(VisualObjectImpl*,&obj) )
	nb = new OSGNodeBundleGroup( *vis );
    else
    {
	pFreeFnErrMsg( "Only groups and visual objects have children" );
	return nullptr;
    }

    install( obj, nb );
    nb->setBundleNode( new osg::Group );
    return nb;
}


void visBase::OSGNodeBundleGroup::addChild( DataObject& child )
{
    osg::Group* group = getGroup();
    osg::Node* childnode = node( child );
    if ( group && childnode )
	group->addChild( childnode );
}


void visBase::OSGNodeBundleGroup::insertChild( int idx, DataObject& child )
{
    osg::Group* group = getGroup();
    osg::Node* childnode = node( child );
    if ( group && childnode )
	group->insertChild( idx, childnode );
}


void visBase::OSGNodeBundleGroup::removeChild( DataObject& child )
{
    osg::Group* group = getGroup();
    osg::Node* childnode = node( child );
    if ( group && childnode )
	group->removeChild( childnode );
}


int visBase::OSGNodeBundleGroup::childIndex( const DataObject& child ) const
{
    const osg::Group* group = getGroup();
    const osg::Node* childnode = node( child );
    if ( !group || !childnode )
	return -1;

    const unsigned int idx = group->getChildIndex( childnode );
    return idx<group->getNumChildren() ? int(idx) : -1;
}


void visBase::OSGNodeBundleGroup::takeOverGroup( DataObjectGroup& other )
{
    osg::ref_ptr<osg::Group> newgroup =
			dCast(osg::Group*,node(other,true));
    osg::Group* oldgroup = getGroup();
    if ( !newgroup || !oldgroup || newgroup.get()==oldgroup )
	return;

    for ( unsigned int idx=0; idx<oldgroup->getNumChildren(); idx++ )
	newgroup->addChild( oldgroup->getChild(idx) );

    // The node states sit on the group of the children (stateSetNode)
    if ( oldgroup->getStateSet() )
	newgroup->setStateSet( oldgroup->getStateSet() );

    if ( childgroup_ )
	childgroup_ = newgroup;

    setBundleNode( newgroup );
}
