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


int VisualObjectImpl::addChild( DataObject* obj )
{
    if ( !obj )
	return -1;

    return addChild( obj );
}


void VisualObjectImpl::removeChild( DataObject* obj )
{
    if ( !obj )
	return;

    removeChild( obj );
}


int VisualObjectImpl::childIndex( const DataObject* obj ) const
{
    if ( !obj )
	return -1;

    return childIndex( obj );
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

} // namespace visBase
