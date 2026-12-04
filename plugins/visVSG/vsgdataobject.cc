/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgdataobject.h"

#include "filepath.h"
#include "keystrs.h"
#include "visbackend.h"
#include "vsggeoupdater.h"
#include "vsgnodestate.h"

#include <vsg/app/Viewer.h>
#include <vsg/io/write.h>
#include <vsg/nodes/Switch.h>

#include <string>


namespace visBase
{

VSGDataObject::VSGDataObject()
    : DataObject(backendKey())
{
    vsg::ref_ptr<vsg::Switch> created = vsg::Switch::create();
    offswitch_ = created.get();
    refVsgPtr( offswitch_ );
}


VSGDataObject::~VSGDataObject()
{
    releaseNode( node_ );
    releaseNode( offswitch_ );
    unRefVsgPtr( node_ );
    unRefVsgPtr( offswitch_ );
}


const char* VSGDataObject::backendKey() const
{
    return sKeyVSGBackend();
}


vsg::Node* VSGDataObject::node( bool skipswitch )
{
    return skipswitch ? node_ : offswitch_;
}


const vsg::Node* VSGDataObject::node( bool skipswitch ) const
{
    return skipswitch ? node_ : offswitch_;
}


void VSGDataObject::setNode( vsg::Node* newnode )
{
    if ( newnode == node_ )
	return;

    refVsgPtr( newnode );
    releaseNode( node_ );
    unRefVsgPtr( node_ );
    node_ = newnode;

    if ( offswitch_ )
    {
	offswitch_->children.clear();
	if ( node_ )
	{
	    const vsg::Mask mask = isOn() ? (vsg::Mask)enabledmask_
					  : vsg::MASK_OFF;
	    offswitch_->addChild( mask, vsg::ref_ptr<vsg::Node>(node_) );
	    compileNode( node_ );
	}
    }

    updateNodeData();
}


void VSGDataObject::setName( const char* nm )
{
    DataObject::setName( nm );
    updateNodeData();
}


void VSGDataObject::setUiName( const uiString& uinm )
{
    DataObject::setUiName( uinm );
    updateNodeData();
}


void VSGDataObject::setID( const VisID& newid )
{
    DataObject::setID( newid );
    updateNodeData();
}


void VSGDataObject::updateNodeData()
{
    const BufferString nm = getName();
    const int objid = id().asInt();
    if ( offswitch_ )
    {
	offswitch_->setValue( std::string(sKey::ID()), objid );
	offswitch_->setValue( std::string("Name"), nm.buf() );
    }

    if ( node_ )
    {
	node_->setValue( std::string(sKey::ID()), objid );
	node_->setValue( std::string("Name"), nm.buf() );
    }
}


VisID VSGDataObject::getID( const vsg::Node* node )
{
    int objid = -1;
    if ( node && node->getValue(std::string(sKey::ID()),objid) && objid>=0 )
	return VisID( objid );

    return VisID::udf();
}


void VSGDataObject::enableTraversal( unsigned int mask, bool yn )
{
    DataObject::enableTraversal( mask, yn );
    applyChildMask();
}


void VSGDataObject::updateOffSwitch()
{
    applyChildMask();
}


void VSGDataObject::applyChildMask()
{
    if ( !offswitch_ || offswitch_->children.empty() )
	return;

    offswitch_->children[0].mask = isOn() ? (vsg::Mask)enabledmask_
					  : vsg::MASK_OFF;
}


void VSGDataObject::doAddNodeState( VSGNodeState* ns )
{
    if ( ns )
	nodestates_ += ns;
}


VSGNodeState* VSGDataObject::removeNodeState( VSGNodeState* ns )
{
    const int idx = nodestates_.indexOf( ns );
    if ( nodestates_.validIdx(idx) )
	nodestates_ -= ns;

    return ns;
}


VSGNodeState* VSGDataObject::getNodeState( int idx )
{
    return nodestates_.validIdx(idx) ? nodestates_[idx] : nullptr;
}


void VSGDataObject::setPixelDensity( float dpi )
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


void VSGDataObject::setCommonViewer( vsg::Viewer* viewer )
{
    if ( viewer == commonViewer().ref_ptr().get() )
	return;

    commonViewer() = viewer;
    if ( viewer )
	commonUpdater() = vsgGeo::Updater::install( *viewer );
    else
	commonUpdater() = vsg::ref_ptr<vsgGeo::Updater>();

    commonViewerChanged().trigger();
}


Notifier<VSGDataObject>& VSGDataObject::commonViewerChanged()
{
    mDefineStaticLocalObject( Notifier<VSGDataObject>, theNotif, (nullptr) );
    return theNotif;
}


vsg::Viewer* VSGDataObject::getCommonViewer()
{
    return commonViewer().ref_ptr().get();
}


vsgGeo::Updater* VSGDataObject::getUpdater()
{
    return commonViewer() ? commonUpdater().get() : nullptr;
}


void VSGDataObject::requestSingleRedraw()
{
    auto* requester = dynamic_cast<RedrawRequester*>( getCommonViewer() );
    if ( requester )
	requester->request();
}


void VSGDataObject::compileNode( vsg::Object* obj )
{
    vsgGeo::Updater* updater = getUpdater();
    if ( obj && updater )
	updater->compiler().add( vsg::ref_ptr<vsg::Object>(obj) );
}


void VSGDataObject::releaseNode( vsg::Object* obj )
{
    vsgGeo::Updater* updater = getUpdater();
    if ( obj && updater )
	updater->compiler().release( vsg::ref_ptr<vsg::Object>(obj) );
}


bool VSGDataObject::serialize( const char* filename, bool )
{
    if ( !node() )
	return true;

    FilePath fp( filename );
    fp.setExtension( ".vsg", true );
    return vsg::write( vsg::ref_ptr<vsg::Node>(node()),
		       vsg::Path(fp.fullPath().buf()) );
}

} // namespace visBase
