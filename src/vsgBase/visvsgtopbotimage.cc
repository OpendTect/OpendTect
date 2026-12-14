/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgtopbotimage.h"

#include "visvsgdataman.h"
#include "visvsgtransform.h"
#include "vsggeolayeredtexture.h"

#include "ioman.h"
#include "ioobj.h"
#include "iopar.h"
#include "keystrs.h"
#include "odimage.h"

#include <vsg/maths/vec3.h>
#include <vsg/maths/vec4.h>
#include <vsg/nodes/Node.h>
#include <vsg/utils/Builder.h>

mCreateDGBVisFactoryEntry( ODVsg::TopBotImage );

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

const char* TopBotImage::sKeyTopLeftCoord()	{ return "TopLeft"; }
const char* TopBotImage::sKeyBottomRightCoord()	{ return "BotRight"; }


TopBotImage::TopBotImage()
    : VisualObjectImpl(true)
{}


TopBotImage::~TopBotImage()
{}


void TopBotImage::setImageID( const MultiID& id )
{
    odimageid_ = id;
    PtrMan<IOObj> ioobj = IOM().get( id );
    if ( !ioobj )
	return;

    imagedef_.setBaseDir( IOM().rootDir().fullPath() );
    ODImageDefTranslator::readDef( imagedef_, *ioobj );
    setRGBImageFromFile( getImageFilename() );

    const double zval = topLeft().isDefined() ? topLeft().z_
					      : bottomRight().z_;
    const Coord3 tlcrd( imagedef_.topLeft(), zval );
    const Coord3 trcrd( imagedef_.topRight(), zval );
    const Coord3 brcrd( imagedef_.bottomRight(), zval );
    const Coord3 blcrd( imagedef_.bottomLeft(), zval );
    setPos( tlcrd, trcrd, brcrd, blcrd );
}


void TopBotImage::setPos( const Coord3& tl, const Coord3& br )
{
    setPos( tl, Coord3(br.x_,tl.y_,tl.z_), br, Coord3(tl.x_,br.y_,tl.z_) );
}


void TopBotImage::setPos( const Coord3& tl, const Coord3& tr,
			  const Coord3& br, const Coord3& bl )
{
    pos0_ = tl;
    pos2_ = tr;
    pos1_ = br;
    pos3_ = bl;
    rebuild();
}


void TopBotImage::setDisplayTransformation( const mDGBVisTrans* trans )
{
    displaytrans_ = trans;
    rebuild();
}


void TopBotImage::setTransparency( float val )
{
    transparency_ = val;
    rebuild();
}


void TopBotImage::setImageFilename( const char* fnm )
{
    imagedef_.setFileName( fnm );
    setRGBImageFromFile( fnm );
}


const char* TopBotImage::getImageFilename() const
{
    return imagedef_.getFileName();
}


bool TopBotImage::turnOn( bool yn )
{
    return VisualObjectImpl::turnOn( yn );
}


bool TopBotImage::isOn() const
{
    return VisualObjectImpl::isOn();
}


void TopBotImage::setRGBImageFromFile( const char* fnm )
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
    Transformation::transform( displaytrans_.ptr(), pos, disp );
    return disp;
}


void TopBotImage::rebuild()
{
    if ( quad_ )
    {
	removeChild( quad_.get() );
	quad_ = nullptr;
    }

    if ( !image_ || !pos0_.isDefined() || !pos1_.isDefined() ||
	 !pos2_.isDefined() || !pos3_.isDefined() )
	return;

    const Coord3 disptl = toDisplay( pos0_ );
    const Coord3 disptr = toDisplay( pos2_ );
    const Coord3 dispbr = toDisplay( pos1_ );
    const Coord3 dispbl = toDisplay( pos3_ );

    vsg::GeometryInfo gi;
    gi.dx = toVec3( disptr - disptl );
    gi.dy = toVec3( disptl - dispbl );
    gi.position = toVec3( (disptl + disptr + dispbr + dispbl) * 0.25 );
    gi.color = vsg::vec4( 1.f, 1.f, 1.f, 1.f-transparency_ );

    vsg::StateInfo si;
    si.lighting = false;
    si.two_sided = true;
    si.blending = hasalpha_ || transparency_ > 0.f;
    si.image = image_;

    // A new builder each time: a builder keeps all the nodes it made
    vsg::ref_ptr<vsg::Builder> builder = vsg::Builder::create();
    quad_ = builder->createQuad( gi, si );
    addChild( quad_.get() );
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
    if ( !image_ || !pos0_.isDefined() || !pos1_.isDefined() ||
	 !pos2_.isDefined() || !pos3_.isDefined() )
	return false;

    coords.setEmpty();
    coords += toDisplay( pos3_ );
    coords += toDisplay( pos1_ );
    coords += toDisplay( pos2_ );
    coords += toDisplay( pos0_ );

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


void TopBotImage::fillPar( IOPar& iopar ) const
{
    VisualObjectImpl::fillPar( iopar );

    if ( odimageid_.isUdf() ) // Legacy
	imagedef_.fillPar( iopar );
    else
	iopar.set( sKey::ID(), odimageid_ );

    iopar.set( sKeyTopLeftCoord(), pos0_ );
    iopar.set( sKeyBottomRightCoord(), pos1_ );
    iopar.set( sKey::Transparency(), getTransparency() );
}


bool TopBotImage::usePar( const IOPar& iopar )
{
    VisualObjectImpl::usePar( iopar );

    MultiID odimageid;
    if ( iopar.get(sKey::ID(),odimageid) && !odimageid.isUdf() )
	setImageID( odimageid );
    else
    {
	imagedef_.usePar( iopar );
	setRGBImageFromFile( imagedef_.getFileName() );
    }

    Coord3 ltpos;
    Coord3 brpos;
    iopar.get( sKeyTopLeftCoord(), ltpos );
    iopar.get( sKeyBottomRightCoord(), brpos );
    const double zval = ltpos.isDefined() ? ltpos.z_
			: (brpos.isDefined() ? brpos.z_ : topLeft().z_);
    if ( imagedef_.hasCorners() )
    {
	setPos( Coord3(imagedef_.topLeft(),zval),
		Coord3(imagedef_.topRight(),zval),
		Coord3(imagedef_.bottomRight(),zval),
		Coord3(imagedef_.bottomLeft(),zval) );
    }
    else
	setPos( ltpos, brpos );

    float transparency = 0.f;
    if ( iopar.get(sKey::Transparency(),transparency) )
	setTransparency( transparency );

    return true;
}

} // namespace ODVsg
