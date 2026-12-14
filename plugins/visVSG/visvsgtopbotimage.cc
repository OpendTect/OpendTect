/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgtopbotimage.h"

#include "vsgnodebundle.h"
#include "vsggeolayeredtexture.h"

#include "odimage.h"
#include "vismaterial.h"

#include <vsg/maths/vec3.h>
#include <vsg/maths/vec4.h>
#include <vsg/nodes/Node.h>
#include <vsg/utils/Builder.h>

namespace
{

vsg::vec3 toVec3( const Coord3& crd )
{
    return vsg::vec3( sCast( float, crd.x_ ), sCast( float, crd.y_ ),
		      sCast( float, crd.z_ ) );
}

} // namespace


namespace ODVsg
{

TopBotImage::TopBotImage()
    : visBase::TopBotImage(visBase::sKeyVSGBackend())
{}


TopBotImage::~TopBotImage()
{}


void TopBotImage::applyCorners( const Coord3& tl, const Coord3& tr,
				const Coord3& br, const Coord3& bl )
{
    disptl_ = tl;
    disptr_ = tr;
    dispbr_ = br;
    dispbl_ = bl;
    rebuild();
}


void TopBotImage::applyImageFile( const char* fnm )
{
    uiString errmsg;
    PtrMan<OD::RGBImage> rgbimg =
			 OD::RGBImageLoader::loadRGBImage( fnm, errmsg );
    if ( !rgbimg )
    {
	pErrMsg( errmsg.getFullString() );
	return;
    }

    setRGBImage( *rgbimg );
}


void TopBotImage::materialChangeCB( CallBacker* cb )
{
    visBase::TopBotImage::materialChangeCB( cb );
    rebuild();
}


void TopBotImage::setRGBImage( const OD::RGBImage& rgbimg )
{
    const int imgw = rgbimg.getSize( true );
    const int imgh = rgbimg.getSize( false );
    if ( imgw<1 || imgh<1 )
	return;

    const int maxsz = vsgGeo::LayeredTexture::maxTextureSize();
    const double scale = mMIN( 1., double(maxsz)/mMAX(imgw,imgh) );
    const int width = mMAX( 1, mNINT32(imgw*scale) );
    const int height = mMAX( 1, mNINT32(imgh*scale) );
    image_ = vsg::ubvec4Array2D::create( width, height,
		vsg::Data::Properties(VK_FORMAT_R8G8B8A8_UNORM) );
    hasalpha_ = false;
    for ( int iy=0; iy<height; iy++ )
    {
	const int srcy = mMIN( imgh-1, sCast(int,iy/scale) );
	for ( int ix=0; ix<width; ix++ )
	{
	    const int srcx = mMIN( imgw-1, sCast(int,ix/scale) );
	    const OD::Color col = rgbimg.get( srcx, srcy );
	    if ( col.t() < 255 )
		hasalpha_ = true;

	    image_->set( ix, iy,
			 vsg::ubvec4(col.r(),col.g(),col.b(),col.t()) );
	}
    }

    rebuild();
}


Coord3 TopBotImage::toDisplay( const Coord3& pos ) const
{
    Coord3 disp = pos;
    visBase::Transformation::transform( getDisplayTransformation(), pos,
					disp );
    return disp;
}


void TopBotImage::rebuild()
{
    if ( !image_ || !disptl_.isDefined() || !disptr_.isDefined() ||
	 !dispbr_.isDefined() || !dispbl_.isDefined() )
	return;

    const float transparency = getTransparency();
    vsg::GeometryInfo gi;
    gi.dx = toVec3( disptr_ - disptl_ );
    gi.dy = toVec3( disptl_ - dispbl_ );
    gi.position = toVec3( (disptl_ + disptr_ + dispbr_ + dispbl_) * 0.25 );
    gi.color = vsg::vec4( 1.f, 1.f, 1.f, 1.f-transparency );

    vsg::StateInfo si;
    si.lighting = false;
    si.two_sided = true;
    si.blending = hasalpha_ || transparency > 0.f;
    si.image = image_;

    // A new builder each time: a builder keeps all the nodes it made
    vsg::ref_ptr<vsg::Builder> builder = vsg::Builder::create();
    visBase::VSGNodeBundle::setNode( *this, builder->createQuad(gi,si) );
}


bool TopBotImage::getImageInfo( int& width, int& height, int& pixsz ) const
{
    if ( !image_ )
	return false;

    width = sCast( int, image_->width() );
    height = sCast( int, image_->height() );
    pixsz = 4;
    return true;
}


const unsigned char* TopBotImage::getTextureData() const
{
    return image_ ? sCast(const unsigned char*,image_->dataPointer())
		  : nullptr;
}


bool TopBotImage::getTextureDataInfo( TypeSet<Coord3>& coords,
				      TypeSet<Coord>& texcoords,
				      TypeSet<int>& ps ) const
{
    if ( !image_ || !topLeft().isDefined() || !bottomRight().isDefined() ||
	 !topRight().isDefined() || !bottomLeft().isDefined() )
	return false;

    coords.setEmpty();
    coords += toDisplay( bottomLeft() );
    coords += toDisplay( bottomRight() );
    coords += toDisplay( topRight() );
    coords += toDisplay( topLeft() );

    // The texture data has its top row first
    texcoords.setEmpty();
    texcoords += Coord( 0., 1. );
    texcoords += Coord( 1., 1. );
    texcoords += Coord( 1., 0. );
    texcoords += Coord( 0., 0. );

    ps.setEmpty();
    for ( int idx=0; idx<4; idx++ )
	ps += idx;

    return true;
}

} // namespace ODVsg
