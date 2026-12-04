/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgpolygonoffset.h"
#include "osgdataobject.h"
#include "visosg.h"
#include <osg/PolygonOffset>
#include <osg/StateSet>

namespace visBase
{

OSGPolygonOffset::OSGPolygonOffset( const char* backendkey )
    : PolygonOffset(backendkey)
    , OSGNodeState()
{
    offset_ = addAttribute( new osg::PolygonOffset );
    refOsgPtr( offset_ );
}


OSGPolygonOffset::~OSGPolygonOffset()
{
    unRefOsgPtr( offset_ );
}


void OSGPolygonOffset::applyAttribute( osg::StateSet* ns,
				       osg::StateAttribute* attr )
{
    const osg::StateAttribute::GLMode mvalue =
				(osg::StateAttribute::GLMode)getMode();
    ns->setAttributeAndModes( attr, mvalue );
}


void OSGPolygonOffset::attach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,osgobj,obj)
    if ( osgobj )
	osgobj->addNodeState( this );
}


void OSGPolygonOffset::detach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,osgobj,obj)
    if ( osgobj )
	osgobj->removeNodeState( this );
}


void OSGPolygonOffset::attachStateSet( osg::StateSet* ns )
{
    OSGNodeState::attachStateSet( ns );
}


void OSGPolygonOffset::detachStateSet( osg::StateSet* ns )
{
    OSGNodeState::detachStateSet( ns );
}


void OSGPolygonOffset::setFactor( float f )
{
    offset_->setFactor( f );
}


float OSGPolygonOffset::getFactor() const
{
    return offset_->getFactor();
}


void OSGPolygonOffset::setUnits( float f )
{
    offset_->setUnits( f );
}


float OSGPolygonOffset::getUnits() const
{
    return offset_->getUnits();
}

} // namespace visBase
