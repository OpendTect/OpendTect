/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgtopbotimage.h"

#include "odimage.h"
#include "osgnodebundle.h"
#include "settingsaccess.h"
#include "vismaterial.h"

#include <osgGeo/TexturePlane>
#include <osgGeo/LayeredTexture>
#include <osg/Image>
#include <osgDB/ReadFile>


namespace visBase
{

OSGTopBotImage::OSGTopBotImage()
    : TopBotImage(sKeyOSGBackend())
    , laytex_(new osgGeo::LayeredTexture)
    , texplane_(new osgGeo::TexturePlaneNode)
{
    ref();
    layerid_ = laytex_->addDataLayer();
    laytex_->addProcess( new osgGeo::IdentityLayerProcess(*laytex_, layerid_) );
    laytex_->allowShaders( SettingsAccess().doesUserWantShading(false) );
    texplane_->setLayeredTexture( laytex_.get() );
    OSGNodeBundleGroup::addChildNode( *this, texplane_.get() );

    setTransparency( 0.0 );
    unRefNoDelete();
}


OSGTopBotImage::~OSGTopBotImage()
{
    laytex_ = nullptr;
    texplane_ = nullptr;
}


void OSGTopBotImage::applyPlane( const Coord3& width, const Coord3& centre )
{
    texplane_->setWidth( osg::Vec3(width.x_, width.y_, width.z_) );
    texplane_->setCenter( osg::Vec3(centre.x_, centre.y_, centre.z_) );
}


void OSGTopBotImage::applyImageFile( const char* fnm )
{
    osg::ref_ptr<osg::Image> image = osgDB::readImageFile( fnm );
    laytex_->setDataLayerImage( layerid_, image );
    texplane_->setTextureBrickSize( laytex_->maxTextureSize() );
}


void OSGTopBotImage::setRGBImage( const OD::RGBImage& rgbimg )
{
    const int totsz = rgbimg.getSize(true) * rgbimg.getSize(false) * 4;
    unsigned char* imgdata = new unsigned char[totsz];
    OD::memCopy( imgdata, rgbimg.getData(), totsz );
    osg::ref_ptr<osg::Image> image = new osg::Image;
    image->setImage( rgbimg.getSize(true), rgbimg.getSize(false), 1,
		     GL_RGBA, GL_BGRA, GL_UNSIGNED_BYTE, imgdata,
		     osg::Image::NO_DELETE );
    image->flipVertical();
    laytex_->setDataLayerImage( layerid_, image );
    texplane_->setTextureBrickSize( laytex_->maxTextureSize() );
}


bool OSGTopBotImage::getImageInfo( int& width, int& height, int& pixsz ) const
{
    const osg::Image* image = laytex_ ? laytex_->getCompositeTextureImage()
				      : nullptr;
    if ( !image )
	return false;

    width = image->s();
    height = image->t();
    pixsz = image->getPixelSizeInBits() / 8;
    return true;
}


unsigned const char* OSGTopBotImage::getTextureData() const
{
    const osg::Image* image = laytex_ ? laytex_->getCompositeTextureImage()
				      : nullptr;
    return image ? image->data() : nullptr;
}


bool OSGTopBotImage::getTextureDataInfo( TypeSet<Coord3>& coords,
					     TypeSet<Coord>& texcoords,
					     TypeSet<int>& ps ) const
{
    const std::vector<osg::Geometry*>& geometries = texplane_->getGeometries();
    Interval<float> xrg( mUdf(float), -mUdf(float) );
    Interval<float> yrg( mUdf(float), -mUdf(float) );
    Interval<float> zrg( mUdf(float), -mUdf(float) );
    Interval<float> texxrg( mUdf(float), -mUdf(float) );
    Interval<float> texyrg( mUdf(float), -mUdf(float) );
    for ( unsigned int gidx=0; gidx<geometries.size(); gidx++ )
    {
	const osg::Array* vertarr = geometries[gidx]->getVertexArray();
	const osg::Vec3Array* vertcoords =
			dynamic_cast<const osg::Vec3Array*>( vertarr );
	if ( !vertcoords )
	    continue;

	for ( unsigned int idx=0; idx<vertcoords->size(); idx++ )
	{
	    xrg.include( vertcoords->at(idx)[0], false );
	    yrg.include( vertcoords->at(idx)[1], false );
	    zrg.include( vertcoords->at(idx)[2], false );
	}

	osg::ref_ptr<const osg::Vec2Array> osgcoords =
			    texplane_->getCompositeTextureCoords( gidx );
	if ( !osgcoords.valid() )
	    continue;

	for ( unsigned int idx=0; idx<osgcoords->size(); idx++ )
	{
	    texxrg.include( osgcoords->at(idx)[0], false );
	    texyrg.include( osgcoords->at(idx)[1], false );
	}
    }

    coords.setEmpty();
    Coord3 crd; crd.z_ = sCast(double,zrg.start_);
    crd.setXY( xrg.start_, yrg.start_ ); coords += crd;
    crd.setXY( xrg.stop_, yrg.start_ ); coords += crd;
    crd.setXY( xrg.stop_, yrg.stop_ ); coords += crd;
    crd.setXY( xrg.start_, yrg.stop_ ); coords += crd;

    texcoords.setEmpty();
    Coord texcrd;
    texcrd.setXY( texxrg.start_, texyrg.start_ ); texcoords += texcrd;
    texcrd.setXY( texxrg.stop_, texyrg.start_ ); texcoords += texcrd;
    texcrd.setXY( texxrg.stop_, texyrg.stop_ ); texcoords += texcrd;
    texcrd.setXY( texxrg.start_, texyrg.stop_ ); texcoords += texcrd;

    ps.setEmpty();
    for ( int idx=0; idx<4; idx++ )
	ps += idx;

    return true;
}


} // namespace visBase
