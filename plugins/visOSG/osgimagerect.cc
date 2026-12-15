/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgimagerect.h"

#include "odimage.h"
#include "osgnodebundle.h"
#include "osgpolygonoffset.h"
#include "vismaterial.h"

#include <osgGeo/TexturePlane>
#include <osgGeo/LayeredTexture>
#include <osg/Image>
#include <osg/Quat>
#include <osgDB/ReadFile>


namespace visBase
{

OSGImageRect::OSGImageRect()
    : ImageRect(sKeyOSGBackend())
    , laytex_(new osgGeo::LayeredTexture)
    , texplane_(new osgGeo::TexturePlaneNode)
{
    ref();
    layerid_ = laytex_->addDataLayer();
    laytex_->addProcess( new osgGeo::IdentityLayerProcess(*laytex_, layerid_) );
    texplane_->setLayeredTexture( laytex_.get() );

    polyoffset_ = PolygonOffset::create( backendKey() );
    polyoffset_->setFactor( -1.0f );
    polyoffset_->setUnits( 1.0f );

    polyoffset_->setMode( PolygonOffset::Protected | PolygonOffset::On	);
    dCast(OSGPolygonOffset*,polyoffset_.ptr())->attachStateSet(
					texplane_->getOrCreateStateSet() );

    OSGNodeBundleGroup::addChildNode( *this, texplane_.get() );
    getMaterial()->setTransparency( 0.0 );
    unRefNoDelete();
}


OSGImageRect::~OSGImageRect()
{
    laytex_ = nullptr;
    texplane_ = nullptr;
}


void OSGImageRect::setPlaneCenter( const Coord3& pos )
{
    texplane_->setCenter( osg::Vec3(pos.x_, pos.y_, pos.z_) );
}


void OSGImageRect::setPlaneRotation( float phi )
{
    const osg::Quat rot( phi, osg::Vec3(0,0,1) );
    texplane_->setRotation( rot );
}


void OSGImageRect::setPlaneWidth( const Coord3& diff )
{
    osg::Vec3 width( diff.x_, diff.y_, diff.z_ );
    texplane_->setWidth( width );
}


void OSGImageRect::setImage( const OD::RGBImage& rgbimg )
{
    const int totsz = rgbimg.getSize(true) * rgbimg.getSize(false) * 4;
    unsigned char* imgdata = new unsigned char[totsz];
    OD::memCopy( imgdata, rgbimg.getData(), totsz );

    osg::ref_ptr<osg::Image> image = new osg::Image;
    image->setImage( rgbimg.getSize(true), rgbimg.getSize(false), 1,
		     GL_RGBA, GL_BGRA, GL_UNSIGNED_BYTE, imgdata,
		     osg::Image::USE_NEW_DELETE );
    image->flipHorizontal();
    image->flipVertical();
    laytex_->setDataLayerImage( layerid_, image );
    texplane_->setTextureBrickSize( laytex_->maxTextureSize() );
}


} // namespace visBase
