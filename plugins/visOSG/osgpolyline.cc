/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgpolyline.h"

#include "osgcoord.h"
#include "osgnodebundle.h"
#include "osgshape.h"
#include "visbackend.h"

#include <osg/StateSet>
#include <osgGeo/PolyLine>


namespace visBase
{

void OSGPolyLine3DPart::initClass()
{
    PolyLine3DPart::factory().addCreator( createPart, sKeyOSGBackend() );
}


PolyLine3DPart* OSGPolyLine3DPart::createPart( VertexShape& shape )
{
    return new OSGPolyLine3DPart( shape );
}


OSGPolyLine3DPart::OSGPolyLine3DPart( VertexShape& owner )
    : PolyLine3DPart(owner)
    , polyline_(new osgGeo::PolyLineNode)
{
    OSGNodeBundle::setNode( owner_, polyline_ );
}


OSGPolyLine3DPart::~OSGPolyLine3DPart()
{
}


void OSGPolyLine3DPart::setRenderMode( RenderMode mode )
{
    osg::StateSet* stateset = OSGNodeBundle::stateSet( owner_ );
    if ( stateset )
	OSGShapePart::applyRenderMode( *stateset, mode );
}


void OSGPolyLine3DPart::enableRenderLighting( bool yn )
{
    osg::StateSet* stateset = OSGNodeBundle::stateSet( owner_ );
    if ( stateset )
	OSGShapePart::applyRenderLighting( *stateset, yn );
}


void OSGPolyLine3DPart::setCoordinates( Coordinates* coords )
{
    auto* osgcoords = dCast(OSGCoordinates*,coords);
    if ( osgcoords )
	polyline_->setVertexArray( osgcoords->osgArray() );
}


void OSGPolyLine3DPart::addPrimitiveSet( Geometry::PrimitiveSet& ps )
{
    auto* osgps = dCast(OSGPrimitiveSet*,&ps);
    if ( osgps )
	polyline_->addPrimitiveSet( osgps->getPrimitiveSet() );
}


void OSGPolyLine3DPart::removePrimitiveSet( const Geometry::PrimitiveSet& ps )
{
    // getPrimitiveSet() is not const; the OSG set is only looked up here
    auto* osgps = dCast(OSGPrimitiveSet*,
			const_cast<Geometry::PrimitiveSet*>(&ps));
    if ( !osgps )
	return;

    const int idx = polyline_->getPrimitiveSetIndex(
					osgps->getPrimitiveSet() );
    polyline_->removePrimitiveSet( idx );
}


void OSGPolyLine3DPart::removeAllPrimitiveSets()
{
    polyline_->removeAllPrimitiveSets();
}


void OSGPolyLine3DPart::touchPrimitiveSet( int idx )
{
    polyline_->touchPrimitiveSet( idx );
}


void OSGPolyLine3DPart::setRadius( float radius )
{
    polyline_->setRadius( radius );
}


void OSGPolyLine3DPart::setResolution( int res )
{
    polyline_->setResolution( res );
}


int OSGPolyLine3DPart::getResolution() const
{
    return polyline_->getResolution();
}

} // namespace visBase
