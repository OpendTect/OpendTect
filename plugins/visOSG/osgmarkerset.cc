/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgmarkerset.h"

#include "osgcoord.h"
#include "osgnodebundle.h"
#include "osgnormals.h"
#include "visosg.h"

#include <osg/AutoTransform>
#include <osg/Quat>
#include <osgGeo/MarkerSet>
#include <osgGeo/MarkerShape>

#include <math.h>

#define mOSGMarkerScaleFactor 2.5f


namespace visBase
{

OSGMarkerSet::OSGMarkerSet()
    : MarkerSet(sKeyOSGBackend())
    , markerset_(new osgGeo::MarkerSet)
    , onoffarr_(new osg::ByteArray())
{
    ref();
    OSGNodeBundleGroup::addChildNode( *this, markerset_.get() );
    markerset_->setVertexArray( mGetOsgVec3Arr(
		dCast(OSGCoordinates*,coords_.ptr())->osgArray()) );
    markerset_->setOnOffArray( onoffarr_.get() );
    initDefaults();
    unRefNoDelete();
}


OSGMarkerSet::~OSGMarkerSet()
{
    OSGNodeBundleGroup::removeChildNode( *this, markerset_.get() );
    clearMarkers();
    markerset_ = nullptr;
    removePolygonOffsetNodeState();
    onoffarr_ = nullptr;
}


void OSGMarkerSet::attachNormals( Normals& normals )
{
    markerset_->setNormalArray( dCast(OSGNormals*,&normals)->osgArray() );
}


void OSGMarkerSet::resizeOnOff( int sz )
{
    onoffarr_->resizeArray( sz );
}


void OSGMarkerSet::shiftOnOff( int idx )
{
    for ( int ida=onoffarr_->size()-1; ida>idx; ida--)
	(*onoffarr_)[ida] = (*onoffarr_)[ida-1];
}


void OSGMarkerSet::eraseOnOff( int idx )
{
    if ( onoffarr_.valid() )
	onoffarr_->erase( onoffarr_->begin()+idx );
}


void OSGMarkerSet::clearOnOff()
{
    if ( onoffarr_.valid() )
	onoffarr_->clear();
}


void OSGMarkerSet::setMarkerOn( int idx, bool yn )
{
    markerset_->turnMarkerOn( sCast(unsigned int,idx), yn );
}


void OSGMarkerSet::setAllMarkersOn( bool yn )
{
    markerset_->turnAllMarkersOn( yn );
}


bool OSGMarkerSet::isMarkerOn( int idx ) const
{
    return markerset_->markerOn( sCast(unsigned int,idx) );
}


void OSGMarkerSet::redrawMarkers( bool yn )
{
    if ( markerset_.valid() )
	markerset_->forceRedraw( yn );
}


void OSGMarkerSet::setColorArray( const TypeSet<OD::Color>* colors )
{
    if ( !colors )
    {
	markerset_->setColorArray( nullptr );
	return;
    }

    osg::ref_ptr<osg::Vec4Array> osgcolorarr =
	new osg::Vec4Array( colors->size() );

    for ( int idx = 0; idx< colors->size(); idx++ )
	(*osgcolorarr)[idx]  = Conv::to<osg::Vec4>( (*colors)[idx] );

    markerset_->setColorArray( osgcolorarr.get() );
}


void OSGMarkerSet::useSingleColor( bool yn )
{
    markerset_->useSingleColor( yn );
}


void OSGMarkerSet::setSingleColor( const OD::Color& singlecolor )
{
    osg::Vec4f color = Conv::to<osg::Vec4>( singlecolor );
    markerset_->setSingleColor( color );
}


OD::Color OSGMarkerSet::getSingleColor() const
{
    return Conv::to<OD::Color>(markerset_->getSingleColor() );
}


bool OSGMarkerSet::usesSingleColorImpl() const
{
    return markerset_->usesSingleColor();
}


void OSGMarkerSet::getColors( TypeSet<OD::Color>& colors ) const
{
    const osg::Vec4Array* clrarr = markerset_->getColorArray();
    if ( !clrarr )
	return;
    for ( int idx=0; idx<clrarr->size(); idx++ )
	colors += Conv::to<OD::Color>((*clrarr)[idx]);
}


void OSGMarkerSet::setShape( MarkerStyle3D::Type type )
{
    switch ( type )
    {
	case MarkerStyle3D::Cube:
	    markerset_->setShape( osgGeo::MarkerShape::Box );
	    break;
	case MarkerStyle3D::Cone:
	    markerset_->setShape( osgGeo::MarkerShape::Cone );
	    break;
	case MarkerStyle3D::Cylinder:
	    markerset_->setShape( osgGeo::MarkerShape::Cylinder );
	    break;
	case MarkerStyle3D::Sphere:
	    markerset_->setShape( osgGeo::MarkerShape::Sphere );
	    break;
	case MarkerStyle3D::Cross:
	    markerset_->setShape( osgGeo::MarkerShape::Cross );
	    break;
	case MarkerStyle3D::Arrow:
	    markerset_->setShape( osgGeo::MarkerShape::Arrow );
	    break;
	case MarkerStyle3D::Plane:
	    markerset_->setShape( osgGeo::MarkerShape::Plane );
	    break;
	case MarkerStyle3D::Point:
	    markerset_->setShape( osgGeo::MarkerShape::Point );
	    break;
	default:
	    markerset_->setShape( osgGeo::MarkerShape::None );
    }
}


void OSGMarkerSet::setMarkerSize( float sz, float screenfactor )
{
    markerset_->setMarkerSize( mOSGMarkerScaleFactor*sz*screenfactor );
}


float OSGMarkerSet::getMarkerSize() const
{
    return markerset_->getMarkerSize() / mOSGMarkerScaleFactor;
}


void OSGMarkerSet::applyMarkerResolution( float res )
{
    markerset_->setDetail( res );
}


void OSGMarkerSet::applyHeightRatio( float heightratio )
{
    markerset_->setMarkerHeightRatio( heightratio );
}


float OSGMarkerSet::getHeightRatio() const
{
    return markerset_->getMarkerHeightRatio();
}


void OSGMarkerSet::applyMaxScale( float maxscale )
{
    markerset_->setMaxScale( maxscale );
}


float OSGMarkerSet::getMaxScale() const
{
    return markerset_->getMaxScale();
}


void OSGMarkerSet::applyMinScale( float minscale )
{
    markerset_->setMinScale( minscale );
}


float OSGMarkerSet::getMinScale() const
{
    return markerset_->getMinScale();
}


void OSGMarkerSet::setRotateMode( AutoRotateMode rotatemode )
{
    osg::AutoTransform::AutoRotateMode osgmode =
				osg::AutoTransform::NO_ROTATION;
    switch ( rotatemode )
    {
	case NO_ROTATION:
	    osgmode = osg::AutoTransform::NO_ROTATION;
	    break;
	case ROTATE_TO_SCREEN:
	    osgmode = osg::AutoTransform::ROTATE_TO_SCREEN;
	    break;
	case ROTATE_TO_CAMERA:
	    osgmode = osg::AutoTransform::ROTATE_TO_CAMERA;
	    break;
	case ROTATE_TO_AXIS:
	    osgmode = osg::AutoTransform::ROTATE_TO_AXIS;
	    break;
    }

    markerset_->setRotateMode( osgmode );
}


MarkerSet::AutoRotateMode OSGMarkerSet::getRotateMode() const
{
    switch ( markerset_->getRotateMode() )
    {
	case osg::AutoTransform::ROTATE_TO_SCREEN:
	    return ROTATE_TO_SCREEN;
	case osg::AutoTransform::ROTATE_TO_CAMERA:
	    return ROTATE_TO_CAMERA;
	case osg::AutoTransform::ROTATE_TO_AXIS:
	    return ROTATE_TO_AXIS;
	default:
	    return NO_ROTATION;
    }
}


void OSGMarkerSet::setAllRotation( const Coord3& vec, float angle )
{
    osg::Quat quat;
    if ( !mIsUdf(angle) )
	quat.makeRotate( angle, Conv::to<osg::Vec3>(vec) );
    else if ( markerset_->getRotateMode() != osg::AutoTransform::NO_ROTATION )
	quat.makeRotate( M_PI_2, osg::Vec3(-1.0,0.0,0.0) );

    markerset_->setRotationForAllMarkers( quat );
}


void OSGMarkerSet::applyAllRotation( bool yn )
{
    markerset_->applyRotationToAllMarkers( yn );
}


void OSGMarkerSet::setSingleRotation( const Quaternion& rot, int idx )
{
    Coord3 axis(0,0,0);
    float angle = 0;
    rot.getRotation( axis, angle );
    const osg::Quat osgquat( angle,
                             osg::Vec3(axis.x_,axis.y_,axis.z_) );
    markerset_->setSingleMarkerRotation( osgquat, idx );
}

} // namespace visBase
