/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdataobject.h"
#include "vispolyline.h"
#include "osgcoord.h"
#include "viscoord.h"
#include "visdrawstyle.h"
#include "vismaterial.h"
#include <osgGeo/PolyLine>
#include <osg/Node>
#include <osg/Geode>
#include <osg/LineStipple>

mCreateFactoryEntry( visBase::PolyLine );
mCreateFactoryEntry( visBase::PolyLine3D );

namespace visBase
{

void PolyLine::setLineStyle( const OD::LineStyle& lst )
{
    if ( !drawstyle_ )
    {
	RefMan<DrawStyle> drawstyle = DrawStyle::create( backendKey() );
	drawstyle_ = addNodeState( drawstyle.ptr() );
    }

    drawstyle_->setLineStyle( lst );
    if ( getMaterial() )
	getMaterial()->setColor( lst.color_ );

    setAttribAndMode( drawstyle_->getLineStipple() );

    if ( lst.width_ == 0 )
	turnOn( false );
    else
	turnOn( true );
}


PolyLine3D::PolyLine3D( const char* backendkey )
    : VertexShape( backendkey, Geometry::PrimitiveSet::Other, false, false )
    , pixeldensity_( getDefaultPixelDensity() )
{
    node_ = osgpoly_ = new osgGeo::PolyLineNode;
    refOsgPtr( osgpoly_ );
    OSGDataObject::setNode(*this,  node_ );
    setupOsgNode();
    setPrimitiveType( Geometry::PrimitiveSet::Other );
    if ( OSGCoordinates* osgcoords =
		dynamic_cast<OSGCoordinates*>(coords_.ptr()) )
	osgpoly_->setVertexArray( osgcoords->osgArray() );
}


PolyLine3D::~PolyLine3D()
{
    unRefOsgPtr( osgpoly_ );
}


void PolyLine3D::updateRadius()
{
    const float factor = pixeldensity_ / getDefaultPixelDensity();
    osgpoly_->setRadius( lst_.width_ * factor );
}


void PolyLine3D::setCoordinates( Coordinates* coords )
{
    VertexShape::setCoordinates( coords );
    if ( OSGCoordinates* osgcoords = dynamic_cast<OSGCoordinates*>(coords) )
	osgpoly_->setVertexArray( osgcoords->osgArray() );
}


void PolyLine3D::setResolution( int res )
{
    osgpoly_->setResolution( res );
}


int PolyLine3D::getResolution() const
{
    return osgpoly_->getResolution();
}


void PolyLine3D::addPrimitiveSetToScene( osg::PrimitiveSet* ps )
{
    osgpoly_->addPrimitiveSet( ps );
}


void PolyLine3D::removePrimitiveSetFromScene( const osg::PrimitiveSet* ps )
{
    const int idx = osgpoly_->getPrimitiveSetIndex( ps );
    osgpoly_->removePrimitiveSet( idx );
}


void PolyLine3D::removeAllPrimitiveSetsFromScene()
{
    osgpoly_->removeAllPrimitiveSets();
}


void PolyLine3D::touchPrimitiveSet( int idx )
{
    osgpoly_->touchPrimitiveSet( idx );
}


} // namespace visBase
