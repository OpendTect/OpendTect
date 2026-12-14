/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vismarkerset.h"
#include "iopar.h"
#include "survinfo.h"
#include "vistransform.h"
#include "vismaterial.h"
#include <math.h>

mCreateBackendFactoryEntry( visBase::MarkerSet )

namespace visBase
{

MarkerSet::MarkerSet( const char* backendkey )
    : VisualObjectImpl( backendkey, true )
    , pixeldensity_(getDefaultPixelDensity())
    , rotationangle_(mUdf(float))
    , rotationvec_(1.0,0.0,0.0)
{
    ref();
    coords_ = Coordinates::create( backendKey() );
    unRefNoDelete();
}


MarkerSet::~MarkerSet()
{
}


void MarkerSet::initDefaults()
{
    setMinimumScale( 1.0f );

    const Coord worksize = SI().maxCoord(true) - SI().minCoord(true);
    const float maxscale = mMAX( worksize.x_, worksize.y_ ) / 1e3f;
    setMaximumScale( maxscale );

    setAutoRotateMode( NO_ROTATION );
    setType( MarkerStyle3D::Cube );
    setScreenSize( cDefaultScreenSize() );
    setMaterial( nullptr ); //Triggers update of markerset's color array
}


void MarkerSet::applyRotationToAllMarkers( bool yn )
{
    applyAllRotation( yn );
}


Normals* MarkerSet::getNormals()
{
    if ( !normals_ )
    {
	normals_ = Normals::create( backendKey() );
	attachNormals( *normals_.ptr() );
    }

    return normals_.ptr();
}


void MarkerSet::setMaterial( Material* mt )
{
   if ( mt && material_.ptr() == mt )
       return;

   if ( material_ )
       setColorArray( nullptr );

   VisualObjectImpl::setMaterial( mt );

   materialChangeCB( nullptr );
}


void MarkerSet::materialChangeCB( CallBacker* cb)
{
     if ( material_ )
     {
	 const TypeSet<OD::Color> colors = material_->getColors();
	 setColorArray( &colors );
	 useSingleColor( false );
     }
     else
     {
	 setColorArray( nullptr );
	 useSingleColor( true );
     }
}


void MarkerSet::clearMarkers()
{
    if ( coords_ ) coords_->setEmpty();
    if ( normals_ ) normals_->clear();
    if ( material_ ) material_->clear();
    clearOnOff();
    redrawMarkers( true );
}


void MarkerSet::removeMarker( int idx )
{
    if ( normals_ ) normals_->removeNormal( idx );
    if ( material_ ) material_->removeColor( idx );
    if ( coords_ ) coords_->removePos( idx, false );
    if ( coords_ ) coords_->dirty();
    eraseOnOff( idx );
    redrawMarkers( true );
}


void MarkerSet::setMarkersSingleColor( const OD::Color& singlecolor )
{
    setSingleColor( singlecolor );
    setMaterial( nullptr );
}


OD::Color MarkerSet::getMarkersSingleColor() const
{
    return getSingleColor();
}


bool MarkerSet::usesSingleColor() const
{
    return usesSingleColorImpl();
}


void MarkerSet::getColorArray( TypeSet<OD::Color>& colors ) const
{
    getColors( colors );
}


void MarkerSet::setMarkerStyle( const MarkerStyle3D& ms )
{
    setType( ms.type_ );
    setScreenSize( (float) ms.size_ );
}


void MarkerSet::setType( MarkerStyle3D::Type type )
{
    setShape( type );
    markerstyle_.type_ = type;
}


MarkerStyle3D::Type MarkerSet::getType() const
{
    return markerstyle_.type_;
}


void MarkerSet::setSingleMarkerRotation( const Quaternion& rot, int idx )
{
    setSingleRotation( rot, idx );
}


void MarkerSet::setScreenSize( float sz )
{
    markerstyle_.size_ = (int)sz;

    const float screenfactor = pixeldensity_/getDefaultPixelDensity();
    setMarkerSize( sz, screenfactor );
}


float MarkerSet::getScreenSize() const
{
    return getMarkerSize();
}


void MarkerSet::setPixelDensity( float dpi )
{
    VisualObjectImpl::setPixelDensity( dpi );

    if ( dpi==pixeldensity_ )
	return;

    pixeldensity_ = dpi;
    setScreenSize( markerstyle_.size_ ); //Force update
}


void MarkerSet::setMarkerResolution( float res )
{
    applyMarkerResolution( res );
}


void MarkerSet::setMarkerHeightRatio( float heightratio )
{
    applyHeightRatio( heightratio );
}


float MarkerSet::getMarkerHeightRatio() const
{
    return getHeightRatio();
}


void MarkerSet::setMaximumScale( float maxscale )
{
    applyMaxScale( maxscale );
}


float MarkerSet::getMaximumScale() const
{
    return getMaxScale();
}


void MarkerSet::setMinimumScale( float minscale )
{
    applyMinScale( minscale );
}


float MarkerSet::getMinimumScale() const
{
    return getMinScale();
}


void MarkerSet::setAutoRotateMode( AutoRotateMode rotatemode )
{
    applyAllRotation( true );
    setRotateMode( rotatemode );
    if ( rotatemode != NO_ROTATION )
	setRotationForAllMarkers( rotationvec_, rotationangle_ );
}


void MarkerSet::doFaceCamera(bool yn)
{
    setAutoRotateMode( yn ? ROTATE_TO_CAMERA : NO_ROTATION );
}


void MarkerSet::setRotationForAllMarkers( const Coord3& vec, float angle )
{
    rotationvec_ = vec;
    rotationangle_ = angle;

    setAllRotation( vec, angle );
}


bool MarkerSet::facesCamera() const
{
    return getRotateMode() == ROTATE_TO_CAMERA;
}


void MarkerSet::setDisplayTransformation( const mVisTrans* nt )
{
    coords_->setDisplayTransformation( nt );
    if ( normals_ ) normals_->setDisplayTransformation( nt );

    displaytrans_ = nt;

    forceRedraw( true );

}


const mVisTrans* MarkerSet::getDisplayTransformation() const
{
    return displaytrans_.ptr();
}


void MarkerSet::turnMarkerOn( unsigned int idx,bool yn )
{
    setMarkerOn( idx, yn );
}


void MarkerSet::turnAllMarkersOn( bool yn )
{
    setAllMarkersOn( yn );
}


bool MarkerSet::markerOn( unsigned int idx )
{
    return isMarkerOn( idx );
}


int MarkerSet::findClosestMarker( const Coord3& tofindpos,
				  const bool scenespace ) const
{
    double minsqdist = mUdf(double);
    int minidx = -1;
    for ( int idx=0; idx<coords_->size(); idx++ )
    {
	const double sqdist = tofindpos.sqDistTo(
				    coords_->getPos( idx,scenespace ) );
	if ( sqdist<minsqdist )
	{
	    minsqdist = sqdist;
	    minidx = idx;
	}
    }
    return minidx;
}


int MarkerSet::findMarker( const Coord3& tofindpos, const Coord3& eps,
			   const bool scenespace ) const
{
    int minidx = findClosestMarker( tofindpos, scenespace );
    if( minidx == -1 )
	return minidx;

    const Coord3 findedpos = coords_->getPos( minidx, scenespace );
    if ( findedpos.isSameAs(tofindpos,eps) )
	return minidx;

    return -1;
}


int MarkerSet::size() const
{
    if ( coords_ )
	return coords_->size();

    return 0;
}


int MarkerSet::addPos( const Coord3& crd, bool draw )
{
    int index ( 0 );
    if ( coords_ )
	index = coords_->addPos( crd );

    resizeOnOff( coords_->size() );
    setMarkerOn( index, draw );

    if ( draw )
	redrawMarkers( true );

    return index;
}


void MarkerSet::setPos( int idx, const Coord3& crd, bool draw )
{
    if ( coords_ )
	coords_->setPos( idx, crd );

    setMarkerOn( idx, draw );

    if ( draw )
	redrawMarkers( true );
}


void MarkerSet::insertPos( int idx, const Coord3& crd, bool draw )
{
    if ( coords_ )
	coords_->insertPos( idx, crd );

    resizeOnOff( coords_->size() );
    shiftOnOff( idx );

    setMarkerOn( idx, draw );
    if ( draw )
	redrawMarkers( true );
}


void MarkerSet::forceRedraw( bool yn )
{
    redrawMarkers( yn );
}


void MarkerSet::addPolygonOffsetNodeState()
{
    if ( offset_ )
	return;

    offset_ = PolygonOffset::create( backendKey() );
    offset_->setFactor( -1.0f );
    offset_->setUnits( 1.0f );
    offset_->setMode( PolygonOffset::Protected | PolygonOffset::On );
    addNodeState( offset_.ptr() );
}


void MarkerSet::removePolygonOffsetNodeState()
{
    if ( offset_ )
	removeNodeState( offset_.ptr() );

    offset_ = nullptr;
}

} // namespace visBase
