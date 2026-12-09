/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visobject.h"

#include "iopar.h"
#include "keystrs.h"
#include "visevent.h"
#include "vismaterial.h"
#include "visnodebundle.h"
#include "vistransform.h"

namespace visBase
{
const char* VisualObjectImpl::sKeyMaterialID()	{ return "Material ID"; }
const char* VisualObjectImpl::sKeyMaterial()    { return "Material"; }
const char* VisualObjectImpl::sKeyIsOn()	{ return "Is on"; }


// VisualObject

VisualObject::VisualObject( const char* backendkey, bool issel )
    : DataObject( backendkey )
    , isselectable(issel)
    , selnotifier(this)
    , deselnotifier(this)
    , rightClick(this)
{}


VisualObject::~VisualObject()
{
    detachAllNotifiers();
}


void VisualObject::triggerRightClick( const EventInfo* eventinfo )
{
    rcevinfo = eventinfo;
    rightClick.trigger();
}


bool VisualObject::getBoundingBox( Coord3& minpos, Coord3& maxpos ) const
{
    pErrMsg( "Not impl. Not sure if needed." );
    return false;
    /*
    SbViewportRegion vp;
    SoGetBoundingBoxAction action( vp );
    action.apply( const_cast<SoNode*>(getInventorNode()) );
    const SbBox3f bbox = action.getBoundingBox();

    if ( bbox.isEmpty() )
	return false;

    const SbVec3f min = bbox.getMin();
    const SbVec3f max = bbox.getMax();

    minpos.x = min[0]; minpos.y = min[1]; minpos.z = min[2];
    maxpos.x = max[0]; maxpos.y = max[1]; maxpos.z = max[2];

    const Transformation* trans =
	const_cast<VisualObject*>(this)->getDisplayTransformation();
    if ( trans )
    {
	minpos = trans->transformBack( minpos );
	maxpos = trans->transformBack( maxpos );
    }

    return true;
     */
}


const TypeSet<VisID>* VisualObject::rightClickedPath() const
{
    return rcevinfo ? &rcevinfo->pickedobjids : nullptr;
}


// VisualObjectImpl

VisualObjectImpl::VisualObjectImpl( const char* backendkey, bool issel )
    : VisualObject( backendkey, issel )
{
    if ( !NodeBundleGroup::create(*this,backendkey) )
	pErrMsg( "No group node for this backend" );

    RefMan<DataObjectGroup> children = DataObjectGroup::create( backendkey );
    if ( children )
	setChildGroup( *children );
}


VisualObjectImpl::~VisualObjectImpl()
{
    detachAllNotifiers();
}


void VisualObjectImpl::setLockable()
{
}


void VisualObjectImpl::readLock()
{
}


void VisualObjectImpl::readUnLock()
{
}


bool VisualObjectImpl::tryReadLock()
{
    return false;
}


void VisualObjectImpl::writeLock()
{
}


void VisualObjectImpl::writeUnLock()
{
}


bool VisualObjectImpl::tryWriteLock()
{
    return false;
}


NotifierAccess* VisualObjectImpl::materialChange()
{
    return getMaterial() ? &getMaterial()->change : nullptr;
}


void VisualObjectImpl::setMaterial( Material* mt )
{
    if ( material_ )
    {
	removeNodeState( material_.ptr() );
	mDetachCB( material_->change, VisualObjectImpl::materialChangeCB );
    }

    material_ = mt;

    if ( material_ )
    {
	mAttachCB( material_->change, VisualObjectImpl::materialChangeCB );
	addNodeState( material_.ptr() );
    }
}


void VisualObjectImpl::materialChangeCB( CallBacker* )
{
}


Material* VisualObjectImpl::getMaterial()
{
    if ( !material_ )
    {
	RefMan<Material> newmt = Material::create( backendKey() );
	setMaterial( newmt.ptr() );
    }

    return material_.ptr();
}


void VisualObjectImpl::setGroupNode( DataObjectGroup* grp )
{
    NodeBundleGroup* nb = NodeBundleGroup::get( *this );
    if ( !grp || !nb )
	return;

    nb->takeOverGroup( *grp );
}


void VisualObjectImpl::setChildGroup( DataObjectGroup& grp )
{
    NodeBundleGroup* nb = NodeBundleGroup::get( *this );
    if ( !nb || children_.ptr()==&grp )
	return;

    grp.setPassSettingsDown( false );
    if ( children_ )
    {
	for ( int idx=0; idx<children_->size(); idx++ )
	    grp.addObject( children_->getObject(idx) );

	children_->removeAll();
	nb->removeChild( *children_ );
    }

    children_ = &grp;
    nb->addChild( grp );
    requestSingleRedraw();
}


int VisualObjectImpl::addChild( DataObject* obj )
{
    if ( !obj || !children_ )
	return -1;

    if ( children_->getFirstIdx(obj) < 0 )
	children_->addObject( obj );

    return children_->getFirstIdx( obj );
}


void VisualObjectImpl::removeChild( DataObject* obj )
{
    const int idx = childIndex( obj );
    if ( idx >= 0 )
	children_->removeObject( idx );
}


int VisualObjectImpl::childIndex( const DataObject* obj ) const
{
    return obj && children_ ? children_->getFirstIdx( obj ) : -1;
}


bool VisualObjectImpl::usePar( const IOPar& iopar )
{
    if ( material_ )
    {
	PtrMan<IOPar> matpar = iopar.subselect( sKeyMaterial() );
	if ( matpar )
	    material_->usePar( *matpar );
    }

    bool isonsw;
    if ( iopar.getYN(sKeyIsOn(),isonsw) )
	turnOn( isonsw );

    const BufferString nm = iopar.find( sKey::Name() );

    if ( !nm.isEmpty() )
	setName( nm );

    return true;
}


void VisualObjectImpl::fillPar( IOPar& iopar ) const
{
    if ( material_ )
    {
	IOPar materialpar;
	material_->fillPar( materialpar );
	iopar.mergeComp( materialpar, sKeyMaterial() );

    }

    iopar.setYN( sKeyIsOn(), isOn() );

  /*  const StringView nm = name();
    if ( !nm.isEmpty() )
	iopar.set( sKey::Name(),nm );*/

}

} // namespace visBase
