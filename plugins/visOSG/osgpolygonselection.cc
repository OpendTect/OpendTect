/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgpolygonselection.h"

#include "osgcamera.h"
#include "osgnodebundle.h"
#include "visosg.h"

#include <osg/Array>


namespace visBase
{

SelectionCallBack::SelectionCallBack( PolygonSelection* sel )
    : polysel_(sel)
{
}


void SelectionCallBack::operator()( osg::Node*, osg::NodeVisitor* nv )
{
    if ( !nv )
	return;

    RefMan<PolygonSelection> polysel = polysel_.get();
    if ( polysel && polysel->hasPolygon() )
	PolygonSelection::polygonFinished().trigger();
}


OSGPolygonSelection::OSGPolygonSelection()
    : PolygonSelection(sKeyOSGBackend())
{
    ref();
    selector_ = new osgGeo::PolygonSelection;
    selectorcb_ = new SelectionCallBack( this );
    OSGNodeBundleGroup::addChildNode( *this, selector_ );
    selector_->addCallBack( selectorcb_ );
    unRefNoDelete();
}


OSGPolygonSelection::~OSGPolygonSelection()
{
    detachAllNotifiers();
    if ( selector_ && selectorcb_ )
	selector_->removeCallBack( selectorcb_ );
}


void OSGPolygonSelection::applySelectionType( SelectionType st )
{
    if ( !selector_ )
	return;

    if ( st==Off )
    {
	selector_->setShapeType( osgGeo::PolygonSelection::Off );
	selector_->clear();
    }
    else if ( st==Rectangle )
	selector_->setShapeType( osgGeo::PolygonSelection::Rectangle );
    else if ( st==Polygon )
	selector_->setShapeType( osgGeo::PolygonSelection::Polygon );
}


void OSGPolygonSelection::clearShape()
{
    if ( selector_ )
	selector_->clear();
}


int OSGPolygonSelection::nrShapePoints() const
{
    return selector_ && selector_->getCoords()
	    ? sCast(int,selector_->getCoords()->size()) : 0;
}


void OSGPolygonSelection::getShapePoints( TypeSet<Coord>& pts ) const
{
    pts.erase();
    if ( !selector_ || !selector_->getCoords() )
	return;

    const osg::Vec3Array& coords = *selector_->getCoords();
    for ( int idx=0; idx<sCast(int,coords.size()); idx++ )
	pts += Coord( coords[idx].x(), coords[idx].y() );
}


Coord OSGPolygonSelection::projectToScreen( const Coord3& crd ) const
{
    if ( !selector_ )
	return Coord::udf();

    osg::Vec2 pt;
    if ( !selector_->projectPointToScreen(Conv::to<osg::Vec3>(crd),pt) )
	return Coord::udf();

    return Coord( pt.x(), pt.y() );
}


bool OSGPolygonSelection::applyPrimaryCamera( Camera* cam )
{
    if ( !selector_ )
	return false;

    return selector_->setEventHandlerCamera( OSGCamera::osgCamera(cam),
					     false );
}


void OSGPolygonSelection::applyHUDCamera( Camera* cam )
{
    if ( selector_ )
	selector_->setHUDCamera( OSGCamera::osgCamera(cam) );
}


void OSGPolygonSelection::copyShapeFrom( const PolygonSelection& other )
{
    const auto* osgother = dCast(const OSGPolygonSelection*,&other);
    if ( !osgother || !osgother->selector_ )
	return;

    if ( selector_ && selectorcb_ )
    {
	selector_->removeCallBack( selectorcb_ );
	OSGNodeBundleGroup::removeChildNode( *this, selector_ );
    }

    selector_ = new osgGeo::PolygonSelection( *osgother->selector_ );
    OSGNodeBundleGroup::addChildNode( *this, selector_ );
    if ( selectorcb_ )
	selector_->addCallBack( selectorcb_ );
}

} // namespace visBase
