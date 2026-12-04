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



visBase::OSGDataObject::OSGDataObject()
    : DataObject(backendKey())
{
}


visBase::OSGDataObject::~OSGDataObject()
{
    osg::ref_ptr<osg::StateSet> stateset = getStateSet();
    for ( auto* nodestate : nodestates_ )
	nodestate->detachStateSet( stateset );

    stateset = nullptr;
    unRefOsgPtr( node_ );
    unRefOsgPtr( offswitch_ );
}


void visBase::OSGDataObject::enableTraversal( unsigned int mask,
					      bool yn )
{
    DataObject::enableTraversal( mask, yn );
    updateNodemask();
}


osg::StateSet* visBase::OSGDataObject::getStateSet()
{
    return node_ ? node_->getOrCreateStateSet() : nullptr;
}


void visBase::OSGDataObject::setID( const VisID& newid )
{
    DataObject::setID( newid );
    updateNodeData();
}


osg::Node* visBase::OSGDataObject::node( bool skipswitch )
{
    return isOn() || skipswitch  ? node_ : offswitch_;
}


const osg::Node* visBase::OSGDataObject::node( bool skipswitch ) const
{
    return getNonConst(this)->node( skipswitch );
}


void visBase::OSGDataObject::setName( const char* nm )
{
    DataObject::setName( nm );
    if ( node_ )
	node_->setName( nm );
}


void visBase::OSGDataObject::setUiName( const uiString& uinm )
{
    DataObject::setUiName( uinm );
    if ( node_ )
	node_->setName( ::toString(uinm) );
}


void visBase::OSGDataObject::setNodeInternal( osg::Node* node )
{
    // Do this reverse order as osgnode may be a child of node_
    refOsgPtr( node );
    unRefOsgPtr( node_ );
    node_ = node;
    updateNodeData();

    if ( offswitch_ )
    {
	offswitch_->removeChildren( 0, offswitch_->getNumChildren() );
	if ( !isOn() && node_ )
	    offswitch_->addChild( node_ );
    }
}


void visBase::OSGDataObject::updateNodeData()
{
    if ( node_ )
    {
	node_->setName( name_ );
	node_->setUserValue( visBase::idstr, id().asInt() );
    }

    updateNodemask();
}


void visBase::OSGDataObject::updateNodemask()
{
    if ( node_ )
	node_->setNodeMask( enabledmask_ );
}


void visBase::OSGDataObject::updateOffSwitch()
{
    if ( !offswitch_ )
    {
	offswitch_ = new osg::Switch;
	refOsgPtr( offswitch_ );
	offswitch_->setAllChildrenOff();
    }

    if ( isOn() )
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


osg::Node* visBase::OSGDataObject::node( DataObject& obj, bool skipswitch )
{
    mDynamicCastGet(OSGDataObject*,osgobj,&obj)
    return osgobj ? osgobj->node( skipswitch ) : nullptr;
}


const osg::Node* visBase::OSGDataObject::node( const DataObject& obj,
					       bool skipswitch )
{
    return node( const_cast<DataObject&>(obj), skipswitch );
}


osg::StateSet* visBase::OSGDataObject::stateSet( DataObject& obj )
{
    mDynamicCastGet(OSGDataObject*,osgobj,&obj)
    return osgobj ? osgobj->getStateSet() : nullptr;
}


void visBase::OSGDataObject::setNodeOf( DataObject& obj, osg::Node* nd )
{
    mDynamicCastGet(OSGDataObject*,osgobj,&obj)
    if ( !osgobj )
    {
	pFreeFnErrMsg("Node set on an object that is not an OSGDataObject");
	return;
    }

    osgobj->setNodeInternal( nd );
}


void visBase::OSGDataObject::doAddNodeState( OSGNodeState* ns )
{
    if ( !ns )
	return;

    nodestates_ += ns;
    osg::ref_ptr<osg::StateSet> stateset = getStateSet();
    if ( !stateset )
    {
	pErrMsg("Setting nodestate on class without stateset.");
	return;
    }

    ns->attachStateSet( stateset );
}


visBase::OSGNodeState* visBase::OSGDataObject::removeNodeState( OSGNodeState* ns )
{
    const int idx = nodestates_.indexOf( (OSGNodeState*)ns );
    if ( nodestates_.validIdx(idx) )
    {
	ns->detachStateSet( getStateSet() );
	nodestates_ -= ns;
    }

    return ns;
}


visBase::OSGNodeState* visBase::OSGDataObject::getNodeState( int idx )
{
    return nodestates_.validIdx( idx ) ? nodestates_[idx] : nullptr;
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
    for ( int idx=0; idx<nodestates_.size(); idx++ )
	nodestates_[idx]->setPixelDensity( dpi );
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
