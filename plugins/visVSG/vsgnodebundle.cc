/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgnodebundle.h"

#include "filepath.h"
#include "keystrs.h"
#include "visbackend.h"
#include "visdatagroup.h"
#include "visobject.h"
#include "vsggeoupdater.h"

#include <vsg/app/Viewer.h>
#include <vsg/io/write.h>
#include <vsg/nodes/Group.h>
#include <vsg/nodes/Switch.h>

#include <algorithm>
#include <string>


visBase::VSGNodeBundle::VSGNodeBundle( DataObject& owner )
    : NodeBundle(owner)
    , offswitch_(vsg::Switch::create())
{
}


visBase::VSGNodeBundle::~VSGNodeBundle()
{
    releaseNode( node_.get() );
    releaseNode( offswitch_.get() );
}


void visBase::VSGNodeBundle::setNode( DataObject& obj,
				      const vsg::ref_ptr<vsg::Node>& newnode )
{
    auto* nb = dCast(VSGNodeBundle*,obj.nodeBundle());
    if ( !nb )
    {
	// Scene and Transformation set their own node, and need the group
	// operations as well
	auto* grp = dCast(DataObjectGroup*,&obj);
	if ( grp )
	    nb = new VSGNodeBundleGroup( *grp );
	else
	    nb = new VSGNodeBundle( obj );

	install( obj, nb );
    }

    nb->setBundleNode( newnode );
}


void visBase::VSGNodeBundle::setBundleNode(
				const vsg::ref_ptr<vsg::Node>& newnode )
{
    if ( newnode == node_ )
	return;

    releaseNode( node_.get() );
    node_ = newnode;
    offswitch_->children.clear();
    if ( node_ )
    {
	const vsg::Mask mask = owner_.isOn()
			     ? (vsg::Mask)owner_.traversalMask()
			     : vsg::MASK_OFF;
	offswitch_->addChild( mask, node_ );
	compileNode( node_.get() );
    }

    updateNodeData();
}


vsg::Node* visBase::VSGNodeBundle::node( DataObject& obj, bool skipswitch )
{
    auto* nb = dCast(VSGNodeBundle*,obj.nodeBundle());
    return nb ? nb->getNode( skipswitch ) : nullptr;
}


const vsg::Node* visBase::VSGNodeBundle::node( const DataObject& obj,
					       bool skipswitch )
{
    const auto* nb = dCast(const VSGNodeBundle*,obj.nodeBundle());
    return nb ? nb->getNode( skipswitch ) : nullptr;
}


vsg::Node* visBase::VSGNodeBundle::getNode( bool skipswitch )
{
    return skipswitch ? node_.get() : offswitch_.get();
}


const vsg::Node* visBase::VSGNodeBundle::getNode( bool skipswitch ) const
{
    return skipswitch ? node_.get() : offswitch_.get();
}


void visBase::VSGNodeBundle::initClass()
{
    NodeBundleGroup::factory().addCreator(
		VSGNodeBundleGroup::createGroupBundle, sKeyVSGBackend() );
}


void visBase::VSGNodeBundle::updateNodeData()
{
    const BufferString nm = owner_.getName();
    const int objid = owner_.id().asInt();
    offswitch_->setValue( std::string(sKey::ID()), objid );
    offswitch_->setValue( std::string("Name"), nm.buf() );
    if ( node_ )
    {
	node_->setValue( std::string(sKey::ID()), objid );
	node_->setValue( std::string("Name"), nm.buf() );
    }

    applyChildMask();
}


VisID visBase::VSGNodeBundle::getID( const vsg::Node* node )
{
    int objid = -1;
    if ( node && node->getValue(std::string(sKey::ID()),objid) && objid>=0 )
	return VisID( objid );

    return VisID::udf();
}


void visBase::VSGNodeBundle::updateOffSwitch()
{
    applyChildMask();
}


void visBase::VSGNodeBundle::applyChildMask()
{
    if ( offswitch_->children.empty() )
	return;

    offswitch_->children[0].mask = owner_.isOn()
				 ? (vsg::Mask)owner_.traversalMask()
				 : vsg::MASK_OFF;
}


void visBase::VSGNodeBundle::addNodeState( NodeState* ns )
{
    auto* vsgns = dCast(VSGNodeState*,ns);
    if ( !vsgns )
    {
	pErrMsg("Not a VSG node state");
	return;
    }

    nodestates_ += vsgns;
}


void visBase::VSGNodeBundle::removeNodeState( NodeState* ns )
{
    auto* vsgns = dCast(VSGNodeState*,ns);
    const int idx = nodestates_.indexOf( vsgns );
    if ( nodestates_.validIdx(idx) )
	nodestates_ -= vsgns;
}


visBase::NodeState* visBase::VSGNodeBundle::getNodeState( int idx )
{
    return nodestates_.validIdx(idx) ? nodestates_[idx] : nullptr;
}


void visBase::VSGNodeBundle::setPixelDensity( float dpi )
{
    for ( int idx=0; idx<nodestates_.size(); idx++ )
	nodestates_[idx]->setPixelDensity( dpi );
}


static vsg::observer_ptr<vsg::Viewer>& commonViewer()
{
    static vsg::observer_ptr<vsg::Viewer> viewer;
    return viewer;
}


static vsg::ref_ptr<vsgGeo::Updater>& commonUpdater()
{
    static vsg::ref_ptr<vsgGeo::Updater> updater;
    return updater;
}


void visBase::VSGNodeBundle::setCommonViewer( vsg::Viewer* viewer )
{
    if ( viewer == commonViewer().ref_ptr().get() )
	return;

    commonViewer() = viewer;
    if ( viewer )
	commonUpdater() = vsgGeo::Updater::install( *viewer );
    else
	commonUpdater() = vsg::ref_ptr<vsgGeo::Updater>();
}


vsg::Viewer* visBase::VSGNodeBundle::getCommonViewer()
{
    return commonViewer().ref_ptr().get();
}


vsgGeo::Updater* visBase::VSGNodeBundle::getUpdater()
{
    return commonViewer() ? commonUpdater().get() : nullptr;
}


void visBase::VSGNodeBundle::requestSingleRedraw()
{
    auto* requester = dynamic_cast<RedrawRequester*>( getCommonViewer() );
    if ( requester )
	requester->request();
}


void visBase::VSGNodeBundle::compileNode( vsg::Object* obj )
{
    vsgGeo::Updater* updater = getUpdater();
    if ( obj && updater )
	updater->compiler().add( vsg::ref_ptr<vsg::Object>(obj) );
}


void visBase::VSGNodeBundle::releaseNode( vsg::Object* obj )
{
    vsgGeo::Updater* updater = getUpdater();
    if ( obj && updater )
	updater->compiler().release( vsg::ref_ptr<vsg::Object>(obj) );
}


bool visBase::VSGNodeBundle::serialize( const char* filename, bool )
{
    vsg::Node* curnode = getNode( false );
    if ( !curnode )
	return true;

    FilePath fp( filename );
    fp.setExtension( serializeExtension(), true );
    return vsg::write( vsg::ref_ptr<vsg::Node>(curnode),
		       vsg::Path(fp.fullPath().buf()) );
}


const char* visBase::VSGNodeBundle::serializeExtension() const
{
    return "vsgt";
}


// VSGNodeBundleGroup

visBase::VSGNodeBundleGroup::VSGNodeBundleGroup( DataObjectGroup& owner )
    : VSGNodeBundle(owner)
{
}


visBase::VSGNodeBundleGroup::VSGNodeBundleGroup( VisualObjectImpl& owner )
    : VSGNodeBundle(owner)
{
}


vsg::Group* visBase::VSGNodeBundleGroup::getGroup()
{
    vsg::Node* nd = getNode( true );
    return nd ? nd->cast<vsg::Group>() : nullptr;
}


const vsg::Group* visBase::VSGNodeBundleGroup::getGroup() const
{
    const vsg::Node* nd = getNode( true );
    return nd ? nd->cast<vsg::Group>() : nullptr;
}


visBase::NodeBundleGroup* visBase::VSGNodeBundleGroup::createGroupBundle(
							DataObject& obj )
{
    VSGNodeBundleGroup* nb = nullptr;
    if ( auto* grp = dCast(DataObjectGroup*,&obj) )
	nb = new VSGNodeBundleGroup( *grp );
    else if ( auto* vis = dCast(VisualObjectImpl*,&obj) )
	nb = new VSGNodeBundleGroup( *vis );
    else
    {
	pFreeFnErrMsg( "Only groups and visual objects have children" );
	return nullptr;
    }

    install( obj, nb );
    nb->setBundleNode( vsg::Group::create() );
    return nb;
}


void visBase::VSGNodeBundleGroup::addChild( DataObject& child )
{
    vsg::Group* group = getGroup();
    vsg::Node* childnode = node( child );
    if ( group && childnode )
	group->addChild( vsg::ref_ptr<vsg::Node>(childnode) );
}


void visBase::VSGNodeBundleGroup::insertChild( int idx, DataObject& child )
{
    vsg::Group* group = getGroup();
    vsg::Node* childnode = node( child );
    if ( !group || !childnode )
	return;

    const int nrchildren = int( group->children.size() );
    if ( idx<0 || idx>nrchildren )
	idx = nrchildren;

    group->children.insert( group->children.begin()+idx,
			    vsg::ref_ptr<vsg::Node>(childnode) );
}


void visBase::VSGNodeBundleGroup::removeChild( DataObject& child )
{
    vsg::Group* group = getGroup();
    vsg::Node* childnode = node( child );
    if ( !group || !childnode )
	return;

    auto& children = group->children;
    const vsg::ref_ptr<vsg::Node> childref( childnode );
    children.erase( std::remove(children.begin(),children.end(),childref),
		    children.end() );
}


int visBase::VSGNodeBundleGroup::childIndex( const DataObject& child ) const
{
    const vsg::Group* group = getGroup();
    const vsg::Node* childnode = node( child );
    if ( !group || !childnode )
	return -1;

    const auto& children = group->children;
    const auto it = std::find_if( children.begin(), children.end(),
		[childnode]( const vsg::ref_ptr<vsg::Node>& childref )
		{ return childref.get()==childnode; } );
    return it==children.end() ? -1 : int( it-children.begin() );
}


void visBase::VSGNodeBundleGroup::takeOverGroup( DataObjectGroup& other )
{
    vsg::ref_ptr<vsg::Group> newgroup(
			dCast(vsg::Group*,node(other,true)) );
    vsg::Group* oldgroup = getGroup();
    if ( !newgroup || !oldgroup || newgroup.get()==oldgroup )
	return;

    for ( const auto& child : oldgroup->children )
	newgroup->addChild( child );

    setBundleNode( newgroup );
}
