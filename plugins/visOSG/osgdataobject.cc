/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgdataobject.h"

#include "filepath.h"
#include "keystrs.h"
#include "osgnodestate.h"
#include "visbackend.h"
#include "visosg.h"

#include <osg/Node>
#include <osg/StateSet>
#include <osg/Switch>
#include <osg/ValueObject>
#include <osgDB/WriteFile>
#include <osgViewer/CompositeViewer>

#include <string>


namespace visBase
{

    osgViewer::CompositeViewer* OSGDataObject::commonviewer_ = nullptr;
    static std::string idstr( sKey::ID() );

} // namespace visBase



// OSGNodePart

visBase::OSGNodePart::OSGNodePart( DataObject& obj )
    : obj_(obj)
{
}


visBase::OSGNodePart::~OSGNodePart()
{
    osg::ref_ptr<osg::StateSet> stateset = stateSet();
    for ( auto* nodestate : nodestates_ )
	nodestate->detachStateSet( stateset );

    stateset = nullptr;
    unRefOsgPtr( node_ );
    unRefOsgPtr( offswitch_ );
}


void visBase::OSGNodePart::setNode( osg::Node* nd )
{
    // Do this reverse order as osgnode may be a child of node_
    refOsgPtr( nd );
    unRefOsgPtr( node_ );
    node_ = nd;
    updateNodeData();

    if ( offswitch_ )
    {
	offswitch_->removeChildren( 0, offswitch_->getNumChildren() );
	if ( !obj_.isOn() && node_ )
	    offswitch_->addChild( node_ );
    }
}


osg::Node* visBase::OSGNodePart::node( bool skipswitch )
{
    return obj_.isOn() || skipswitch ? node_ : offswitch_;
}


osg::StateSet* visBase::OSGNodePart::stateSet()
{
    return node_ ? node_->getOrCreateStateSet() : nullptr;
}


void visBase::OSGNodePart::addNodeState( NodeState* ns )
{
    mDynamicCastGet(OSGNodeState*,osgns,ns)
    if ( !osgns )
    {
	pErrMsg("Node state is not an OSG node state");
	return;
    }

    nodestates_ += osgns;
    osg::ref_ptr<osg::StateSet> stateset = stateSet();
    if ( !stateset )
    {
	pErrMsg("Setting nodestate on class without stateset.");
	return;
    }

    osgns->attachStateSet( stateset );
}


void visBase::OSGNodePart::removeNodeState( NodeState* ns )
{
    mDynamicCastGet(OSGNodeState*,osgns,ns)
    if ( !osgns || !nodestates_.isPresent(osgns) )
	return;

    osgns->detachStateSet( stateSet() );
    nodestates_ -= osgns;
}


visBase::OSGNodeState* visBase::OSGNodePart::getNodeState( int idx )
{
    return nodestates_.validIdx( idx ) ? nodestates_[idx] : nullptr;
}


void visBase::OSGNodePart::setPixelDensity( float dpi )
{
    for ( auto* nodestate : nodestates_ )
	nodestate->setPixelDensity( dpi );
}


void visBase::OSGNodePart::updateNodeData()
{
    if ( !node_ )
	return;

    node_->setName( obj_.getName().buf() );
    node_->setUserValue( visBase::idstr, obj_.id().asInt() );
    node_->setNodeMask( obj_.traversalMask() );
}


void visBase::OSGNodePart::updateOffSwitch()
{
    if ( !offswitch_ )
    {
	offswitch_ = new osg::Switch;
	refOsgPtr( offswitch_ );
	offswitch_->setAllChildrenOff();
    }

    if ( obj_.isOn() )
    {
	offswitch_->removeChildren( 0, offswitch_->getNumChildren() );
	const osg::Node::ParentList parents = offswitch_->getParents();
	for ( const auto& parent : parents )
	{
	    if ( node_ )
		parent->replaceChild( offswitch_, node_ );
	    else
		parent->removeChild( offswitch_ );
	}
    }
    else if ( node_ )
    {
	const osg::Node::ParentList parents = node_->getParents();
	for ( const auto& parent : parents )
	    parent->replaceChild( node_, offswitch_ );

	offswitch_->addChild( node_ );
    }
}


// OSGDataObject

visBase::OSGDataObject::OSGDataObject()
    : DataObject(backendKey())
{
}


visBase::OSGDataObject::~OSGDataObject()
{
}


visBase::OSGNodePart* visBase::OSGDataObject::nodePartOf( DataObject& obj,
							  bool create )
{
    mDynamicCastGet(OSGNodePart*,part,obj.nodePart())
    if ( !part && create )
    {
	part = new OSGNodePart( obj );
	obj.setNodePart( part );
    }

    return part;
}


void visBase::OSGDataObject::setNodeOf( DataObject& obj, osg::Node* nd )
{
    nodePartOf( obj, true )->setNode( nd );
}


osg::Node* visBase::OSGDataObject::node( DataObject& obj, bool skipswitch )
{
    OSGNodePart* part = nodePartOf( obj, false );
    return part ? part->node( skipswitch ) : nullptr;
}


const osg::Node* visBase::OSGDataObject::node( const DataObject& obj,
					       bool skipswitch )
{
    return node( const_cast<DataObject&>(obj), skipswitch );
}


osg::StateSet* visBase::OSGDataObject::stateSet( DataObject& obj )
{
    OSGNodePart* part = nodePartOf( obj, false );
    return part ? part->stateSet() : nullptr;
}


osg::Node* visBase::OSGDataObject::node( bool skipswitch )
{
    return node( *this, skipswitch );
}


const osg::Node* visBase::OSGDataObject::node( bool skipswitch ) const
{
    return node( *this, skipswitch );
}


osg::StateSet* visBase::OSGDataObject::getStateSet()
{
    return stateSet( *this );
}


visBase::OSGNodeState* visBase::OSGDataObject::getNodeState( int idx )
{
    OSGNodePart* part = nodePartOf( *this, false );
    return part ? part->getNodeState( idx ) : nullptr;
}


VisID visBase::OSGDataObject::getID( const osg::Node* node )
{
    if ( node )
    {
	int objid;
	if ( node->getUserValue(visBase::idstr,objid) && objid>=0 )
	    return VisID( objid );
    }

    return VisID::udf();
}


void visBase::OSGDataObject::setPixelDensity( float dpi )
{
    if ( OSGNodePart* part = nodePartOf(*this,false) )
	part->setPixelDensity( dpi );
}


bool visBase::OSGDataObject::serialize( const char* filename,
					bool binary )
{
    if ( !node() )
        return true;

    FilePath fp( filename );
    fp.setExtension( serializeExtension(), true );
    return osgDB::writeNodeFile( *node(), std::string(fp.fullPath()) );

}


void visBase::OSGDataObject::requestSingleRedraw()
{
    if ( commonviewer_ && commonviewer_->getNumViews() )
	commonviewer_->getView(0)->requestRedraw();
}


void visBase::OSGDataObject::setCommonViewer( osgViewer::CompositeViewer* nv )
{
    commonviewer_ = nv;
}


osgViewer::CompositeViewer* visBase::OSGDataObject::getCommonViewer()
{
    return commonviewer_;
}


const char* visBase::OSGDataObject::backendKey() const
{
    return sKeyOSGBackend();
}
