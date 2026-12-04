/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vispolygonoffset.h"
#include "osgdataobject.h"
#include "osgnodestate.h"
#include "visbackend.h"
#include "visosg.h"
#include <osg/PolygonOffset>
#include <osg/StateSet>

namespace visBase
{
class OSGPolygonOffset : public PolygonOffset
			, public OSGNodeState
{
public:
			OSGPolygonOffset()
			    : PolygonOffset()
			    , OSGNodeState()
			{
			    offset_ = addAttribute( new osg::PolygonOffset );
			    refOsgPtr( offset_ );
			}

protected:
    void		applyAttribute( osg::StateSet* ns,
					osg::StateAttribute* attr ) override
			{
			    const osg::StateAttribute::GLMode mvalue =
				(osg::StateAttribute::GLMode)getMode();
			    ns->setAttributeAndModes( attr, mvalue );
			}
};


RefMan<PolygonOffset> PolygonOffset::create( const char* )
{
    return new OSGPolygonOffset;
}


PolygonOffset::~PolygonOffset()
{
    unRefOsgPtr( offset_ );
}


void PolygonOffset::attach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,dataobj,obj)
    mDynamicCastGet(OSGNodeState*,ns,this)
    if ( dataobj && ns )
	dataobj->addNodeState( ns );
}


void PolygonOffset::detach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,dataobj,obj)
    mDynamicCastGet(OSGNodeState*,ns,this)
    if ( dataobj && ns )
	dataobj->removeNodeState( ns );
}


void PolygonOffset::attachStateSet( osg::StateSet* ns )
{
    mDynamicCastGet(OSGNodeState*,state,this)
    if ( state )
	state->attachStateSet( ns );
}


void PolygonOffset::detachStateSet( osg::StateSet* ns )
{
    mDynamicCastGet(OSGNodeState*,state,this)
    if ( state )
	state->detachStateSet( ns );
}


void PolygonOffset::setFactor( float f )
{
    offset_->setFactor( f );
}


float PolygonOffset::getFactor() const
{
    return offset_->getFactor();
}


void PolygonOffset::setUnits( float f )
{
    offset_->setUnits( f );
}


float PolygonOffset::getUnits() const
{
    return offset_->getUnits();
}

} // namespace visBase
