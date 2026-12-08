/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visdata.h"

#include "thread.h"
#include "visdataman.h"
#include "visnodebundle.h"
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
    if ( nodebundle_ )
	nodebundle_->updateNodeData();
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
    if ( nodebundle_ )
	nodebundle_->updateNodeData();
}


void visBase::DataObject::setName( const char* nm )
{
    uiname_.setEmpty();
    NamedCallBacker::setName( nm );
    if ( nodebundle_ )
	nodebundle_->updateNodeData();
}


visBase::DataObject::DataObject( const char* backendkey )
    : enabledmask_(cAllTraversalMask())
    , backendkey_(backendkey)
{
    ref();
    DM().addObject( this );
    unRefNoDelete();
}


visBase::DataObject::~DataObject()
{
    DM().removeObject( this );
    delete nodebundle_;
}


void visBase::DataObject::setNodeBundle( NodeBundle* nb )
{
    if ( nb == nodebundle_ )
	return;

    delete nodebundle_;
    nodebundle_ = nb;
}


void visBase::DataObject::doAddNodeState( NodeState* ns )
{
    if ( !ns )
	return;

    if ( !nodebundle_ )
    {
	pErrMsg("No node to add the node state to");
	return;
    }

    nodebundle_->addNodeState( ns );
}


visBase::NodeState* visBase::DataObject::removeNodeState( NodeState* ns )
{
    if ( ns && nodebundle_ )
	nodebundle_->removeNodeState( ns );

    return ns;
}


visBase::NodeState* visBase::DataObject::getNodeState( int idx )
{
    return nodebundle_ ? nodebundle_->getNodeState( idx ) : nullptr;
}


void visBase::DataObject::requestSingleRedraw()
{
    if ( nodebundle_ )
	nodebundle_->requestSingleRedraw();
}


void visBase::DataObject::setPixelDensity( float dpi )
{
    if ( nodebundle_ )
	nodebundle_->setPixelDensity( dpi );
}


bool visBase::DataObject::serialize( const char* filename, bool binary )
{
    return nodebundle_ ? nodebundle_->serialize( filename, binary ) : false;
}


const char* visBase::DataObject::serializeExtension() const
{
    return nodebundle_ ? nodebundle_->serializeExtension() : nullptr;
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
    if ( nodebundle_ )
	nodebundle_->updateNodeData();
}


bool visBase::DataObject::turnOn( bool yn )
{
    const bool wason = ison_;

    if ( wason == yn )
	return wason;

    ison_ = yn;
    if ( nodebundle_ )
	nodebundle_->updateOffSwitch();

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
