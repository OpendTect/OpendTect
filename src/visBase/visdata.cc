/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visdata.h"

#include "thread.h"
#include "visdataman.h"
#include "visnodepart.h"
#include "visselman.h"

#if __win__
static float mDefaultPixelDensity = 96.f;
#else
static float mDefaultPixelDensity = 72.f;
#endif

const void* visBase::DataObject::visualizationthread_ = nullptr;


void visBase::DataObject::enableTraversal( unsigned int tt, bool yn )
{
    enabledmask_ = yn
	? (enabledmask_ | tt )
	: (enabledmask_ & ~tt );
    if ( nodepart_ )
	nodepart_->updateNodeData();
}


bool visBase::DataObject::isTraversalEnabled( unsigned int tt ) const
{
    return enabledmask_ & tt;
}


const StringBase& visBase::DataObject::name() const
{
    mDeclStaticString( ret );
    ret = getName();
    return ret;
}


BufferString visBase::DataObject::getName() const
{
    return uiname_.isEmpty() ? NamedCallBacker::getName()
			     : BufferString( uiname_.getFullString() );
}


uiString visBase::DataObject::uiName() const
{
    return uiname_.isEmpty() ? toUiString( NamedCallBacker::getName() )
			     : uiname_;
}


void visBase::DataObject::setUiName( const uiString& uinm )
{
    NamedCallBacker::setName( BufferString::empty() );
    uiname_ = uinm;
    if ( nodepart_ )
	nodepart_->updateNodeData();
}


void visBase::DataObject::setName( const char* nm )
{
    uiname_.setEmpty();
    NamedCallBacker::setName( nm );
    if ( nodepart_ )
	nodepart_->updateNodeData();
}


visBase::DataObject::DataObject( const char* )
    : enabledmask_(cAllTraversalMask())
{
    ref();
    DM().addObject( this );
    unRefNoDelete();
}


visBase::DataObject::~DataObject()
{
    DM().removeObject( this );
    delete nodepart_;
}


void visBase::DataObject::setNodePart( NodePart* part )
{
    if ( part == nodepart_ )
	return;

    delete nodepart_;
    nodepart_ = part;
}


void visBase::DataObject::doAddNodeState( NodeState* ns )
{
    if ( !nodepart_ )
    {
	pErrMsg("Node state added before the object has a node");
	return;
    }

    nodepart_->addNodeState( ns );
}


void visBase::DataObject::removeNodeState( NodeState* ns )
{
    if ( nodepart_ )
	nodepart_->removeNodeState( ns );
}


void visBase::DataObject::updateOffSwitch()
{
    if ( nodepart_ )
	nodepart_->updateOffSwitch();
}


float visBase::DataObject::getDefaultPixelDensity()
{
    return mDefaultPixelDensity;
}


void visBase::DataObject::setDefaultPixelDensity( float dpi )
{
    mDefaultPixelDensity = dpi;
}


float visBase::DataObject::getPixelDensity() const
{
    return getDefaultPixelDensity();
}


void visBase::DataObject::setID( const VisID& newid )
{
    if ( id_.isValid() && id_!=newid )
	DM().updateID( id_, newid );

    id_ = newid;
    if ( nodepart_ )
	nodepart_->updateNodeData();
}


bool visBase::DataObject::turnOn( bool yn )
{
    const bool wason = ison_;

    if ( wason == yn )
	return wason;

    ison_ = yn;
    updateOffSwitch();
    requestSingleRedraw();
    return wason;
}


void visBase::DataObject::setPickable( bool actively, bool passively )
{
    enableTraversal( cDraggerIntersecTraversalMask(), actively );
    enableTraversal( cActiveIntersecTraversalMask(), actively );
    enableTraversal( cPassiveIntersecTraversalMask(), passively );
}


bool visBase::DataObject::isPickable( bool actively ) const
{
    return actively ? isTraversalEnabled( cActiveIntersecTraversalMask() )
		    : isTraversalEnabled( cPassiveIntersecTraversalMask() );
}


void visBase::DataObject::select() const
{
    DM().selMan().select( id() );
}


void visBase::DataObject::deSelect() const
{
    DM().selMan().deSelect( id() );
}


void visBase::DataObject::updateSel() const
{
    DM().selMan().updateSel( id() );
}


bool visBase::DataObject::isSelected() const
{
    return selectable() && DM().selMan().selected().isPresent( id());
}


void visBase::DataObject::setDisplayTransformation( const mVisTrans* trans )
{
    if ( trans!=getDisplayTransformation() )
	{ pErrMsg("Not implemented"); }
}


bool visBase::DataObject::isVisualizationThread()
{
    if ( !visualizationthread_ )
    {
	pFreeFnErrMsg("Visualization thread not set");
	return false;
    }

    return Threads::currentThread()==visualizationthread_;
}


void visBase::DataObject::setVisualizationThread(const void* thread)
{
    if ( visualizationthread_ )
    {
	pFreeFnErrMsg("Visualization thread set before.");
	return;
    }

    visualizationthread_ = thread;
}
