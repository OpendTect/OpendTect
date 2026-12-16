/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgtexturerect.h"
#include "osgnodebundle.h"
#include "osgtexturechannels.h"
#include "visosg.h"
#include "coord.h"
#include "odversion.h"
#include "vistexturechannels.h"
#include "vistexturechannel2rgba.h"
#include <osgGeo/LayeredTexture>
#include <osgGeo/TexturePlane>
#include <osg/Geometry>
#include <osg/TexMat>

namespace visBase
{
OSGTextureRectangle::OSGTextureRectangle()
    : TextureRectangle(sKeyOSGBackend())
    , textureplane_(new osgGeo::TexturePlaneNode)
{
    ref();
    refOsgPtr( textureplane_ );
    OSGNodeBundleGroup::addChildNode( *this, textureplane_ );
    setWidth( Coord3(0.0,0.0,0.0) );
    unRefNoDelete();
}


OSGTextureRectangle::~OSGTextureRectangle()
{
    unRefOsgPtr( textureplane_ );
}


void OSGTextureRectangle::attachTexture()
{
    auto* osgchannels = dCast(OSGTextureChannels*,channels_.ptr());

    // Bricks share one envelope coordinate. Each attribute is placed with
    // its own scale and bias, so units past the 8 built-in coordinates work.
    if ( osgchannels && osgchannels->getOsgTexture() )
	osgchannels->getOsgTexture()->useNormalizedTexCoords( true );

    textureplane_->setLayeredTexture( osgchannels->getOsgTexture() );

    const int maxtexsize = osgchannels->getOsgTexture()->maxTextureSize();
    textureplane_->setTextureBrickSize( maxtexsize, false );
}


void OSGTextureRectangle::freezeDisplay( bool yn )
{ textureplane_->freezeDisplay( yn ); }


bool OSGTextureRectangle::isDisplayFrozen() const
{ return textureplane_->isDisplayFrozen(); }


void OSGTextureRectangle::setTextureShift( const Coord& shift )
{ textureplane_->setTextureShift( Conv::to<osg::Vec2>(shift) ); }


Coord OSGTextureRectangle::getTextureShift() const
{ return Conv::to<Coord>( textureplane_->getTextureShift() ); }


void OSGTextureRectangle::setTextureGrowth( const Coord& growth )
{ textureplane_->setTextureGrowth( Conv::to<osg::Vec2>(growth) ); }


Coord OSGTextureRectangle::getTextureGrowth() const
{ return Conv::to<Coord>( textureplane_->getTextureGrowth() ); }


void OSGTextureRectangle::setCenter( const Coord3& center )
{
    Coord3 osgcenterc;
    mVisTrans::transform( displaytrans_.ptr(), center, osgcenterc );
    const osg::Vec3 osgcenter = Conv::to<osg::Vec3>( osgcenterc );
    textureplane_->setCenter( osgcenter );
}


Coord3 OSGTextureRectangle::getCenter() const
{
    Coord3 res;
    mVisTrans::transformBack( displaytrans_.ptr(),
			      Conv::to<Coord3>(textureplane_->getCenter()),
			      res );
    return res;
}


void OSGTextureRectangle::setWidth( const Coord3& width )
{
    Coord3 osgwidthc;
    mVisTrans::transformDir( displaytrans_.ptr(), width, osgwidthc );
    const osg::Vec3f osgwidth = Conv::to<osg::Vec3f>( osgwidthc );
    textureplane_->setWidth( osgwidth );
}


Coord3 OSGTextureRectangle::getWidth() const
{
    Coord3 res;
    mVisTrans::transformBackDir( displaytrans_.ptr(),
			Conv::to<Coord3>(textureplane_->getWidth()), res );
    return res;
}


void OSGTextureRectangle::setRotation( const Coord3& spanvec0,
				       const Coord3& spanvec1 )
{
    Coord3 v0c, v1c;
    mVisTrans::transformDir( displaytrans_.ptr(), spanvec0, v0c );
    mVisTrans::transformDir( displaytrans_.ptr(), spanvec1, v1c );
    osg::Vec3 v0 = Conv::to<osg::Vec3>( v0c );
    osg::Vec3 v1 = Conv::to<osg::Vec3>( v1c );

    if ( !v0.length() || !v1.length() )
	return;

    v0.normalize();
    v1.normalize();
    const osg::Vec3 v2 = v0 ^ v1;

    if ( fabs(v0*v1) > 1e-3 )
    {
	pErrMsg( "Rectangle vectors expected to be orthogonal" );
    }

    const osg::Matrix mat( v0[0], v1[0], v2[0], 0.0,
			   v0[1], v1[1], v2[1], 0.0,
			   v0[2], v1[2], v2[2], 0.0,
			     0.0,   0.0,   0.0, 1.0 );

    textureplane_->setRotation( osg::Matrix::inverse(mat).getRotate() );

    spanvec0_ = spanvec0;
    spanvec1_ = spanvec1;
}


void OSGTextureRectangle::setRotationAndWidth( const Coord3& spanvec0,
					       const Coord3& spanvec1 )
{
    setRotation( spanvec0, spanvec1 );

    Coord3 v0c, v1c;
    mVisTrans::transformDir( displaytrans_.ptr(), spanvec0, v0c );
    mVisTrans::transformDir( displaytrans_.ptr(), spanvec1, v1c );
    osg::Vec3 v0 = Conv::to<osg::Vec3>( v0c );
    osg::Vec3 v1 = Conv::to<osg::Vec3>( v1c );

    textureplane_->setWidth( osg::Vec3(v0.length(), v1.length(), 0.0) );
}


void OSGTextureRectangle::swapTextureAxes( bool yn )
{
    textureplane_->swapTextureAxes( yn );
}


bool OSGTextureRectangle::areTextureAxesSwapped() const
{
    return textureplane_->areTextureAxesSwapped();
}


void OSGTextureRectangle::getTextureCoordinates( TypeSet<Coord3>& coords ) const
{
    Coord3 width = getWidth();
    Coord3 center = getCenter();

    char thindim = 0;
    if ( width.x_ == 0 )
	thindim = 0;
    else if ( width.y_ == 0 )
	thindim = 1;
    else thindim = 2;

    if ( displaytrans_ )
    {
	displaytrans_->transformDir( width );
	displaytrans_->transform( center );
    }

    const int tw = channels_->getChannels2RGBA()->getTextureWidth();
    const int th = channels_->getChannels2RGBA()->getTextureHeight();

    coords.erase();

    for ( int idx=0; idx<4; idx++ )
	coords += Coord3();

    coords[0] = Coord3( 0.0f, 0.0f, 0.0f );
    coords[1] = Coord3( tw, 0.0f, 0.0f );
    coords[2] = Coord3( 0.0f, th, 0.0f );
    coords[3] = Coord3( tw, th, 0.0f );

    const osg::Quat rotation = textureplane_->getRotation();
    osg::Matrix rotmt;
    rotmt.makeRotate( rotation );

    for ( int idx=0; idx<4; idx++ )
    {
        coords[idx].x_ /= tw;
        coords[idx].y_ /= th;
	coords[idx] -= Coord3( 0.5f, 0.5f, 0.0f );

	if ( textureplane_->areTextureAxesSwapped() )
            coords[idx] = Coord3( coords[idx].y_, coords[idx].x_, 0.0f );
	if ( thindim==0 )
            coords[idx]  = Coord3( 0.0f, coords[idx].x_, coords[idx].y_ );
	else if ( thindim==1 )
            coords[idx] = Coord3( coords[idx].x_, 0.0f, coords[idx].y_ );

        coords[idx].x_ *= width.x_;
        coords[idx].y_ *= width.y_;
        coords[idx].z_ *= width.z_;

	osg::Vec3 crd = Conv::to<osg::Vec3>( coords[idx] );
	crd = rotmt.preMult( crd );
	coords[idx] = Conv::to<Coord3>(crd) + center;
    }
}


int OSGTextureRectangle::getNrTextures() const
{
    const std::vector<osg::Geometry*>& geometries =
					    textureplane_->getGeometries();
    return geometries.size();
}


const unsigned char* OSGTextureRectangle::getTextureData() const
{
    const osg::Image* image = textureplane_->getCompositeTextureImage();
    return image ? image->data() : nullptr;
}


bool OSGTextureRectangle::getTextureDataInfo( int tidx,
					      TextureDataInfo& texinfo ) const
{
    texinfo.setEmpty();
    const std::vector<osg::Geometry*>& geometries =
					textureplane_->getGeometries();

    if ( tidx >= geometries.size() )
	return false;

    const osg::Array* coords = geometries[tidx]->getVertexArray();
    const osg::Vec3Array* vtxcoords =
				dCast( const osg::Vec3Array*, coords );

    const osg::PrimitiveSet* ps = geometries[tidx]->getPrimitiveSet( 0 );
    if ( !vtxcoords || !ps )
	return false;

    for ( int idx=0; idx<vtxcoords->size(); idx++ )
    {
	texinfo.coords_ += Coord3( vtxcoords->at(idx)[0],
				   vtxcoords->at(idx)[1],
				   vtxcoords->at(idx)[2] );
    }

    for ( int idx=0; idx<ps->getNumIndices(); idx++ )
	texinfo.ps_ += ps->index( idx );

    texinfo.texcoords_.setEmpty();
    osg::ref_ptr<const osg::Vec2Array> osgcoords =
			textureplane_->getCompositeTextureCoords( tidx );

    if ( !osgcoords.valid() )
	return false;

    for ( int idx=0; idx<osgcoords->size(); idx++ )
	 texinfo.texcoords_ += Conv::to<Coord>( osgcoords->at(idx) );

    return true;
}


bool OSGTextureRectangle::getTextureInfo( int& width, int& height,
					  int& pixsize ) const
{
    const osg::Image* image = textureplane_->getCompositeTextureImage();
    if ( !image )
	return false;

    width = image->s();
    height = image->t();
    pixsize = image->getPixelSizeInBits() / 8;

    return true;
}

} // namespace visBase
