/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgtexturepanelstrip.h"
#include "osgnodebundle.h"
#include "osgtexturechannels.h"
#include "visosg.h"
#include "odversion.h"
#include "vistexturechannels.h"
#include <osgGeo/LayeredTexture>
#include <osgGeo/TexturePanelStrip>
#include <osg/Geometry>

namespace visBase
{
OSGTexturePanelStrip::OSGTexturePanelStrip()
    : TexturePanelStrip(sKeyOSGBackend())
    , osgpanelstrip_(new osgGeo::TexturePanelStripNode)
{
    ref();
    refOsgPtr( osgpanelstrip_ );
    OSGNodeBundleGroup::addChildNode( *this, osgpanelstrip_ );
    // osgpanelstrip_->toggleTilingMode();	// for testing purposes only
    unRefNoDelete();
}


OSGTexturePanelStrip::~OSGTexturePanelStrip()
{
    unRefOsgPtr( osgpanelstrip_ );
}


void OSGTexturePanelStrip::attachTexture()
{
    auto* osgchannels = dCast(OSGTextureChannels*,channels_.ptr());

    // One shared envelope coordinate. Attributes past the 8 built-in
    // texture coordinates are placed with their own scale and bias.
    if ( osgchannels && osgchannels->getOsgTexture() )
	osgchannels->getOsgTexture()->useNormalizedTexCoords( true );

    osgpanelstrip_->setTexture( osgchannels->getOsgTexture() );

    const int maxtexsize = osgchannels->getOsgTexture()->maxTextureSize();
    osgpanelstrip_->setTextureBrickSize( maxtexsize, false );
}


void OSGTexturePanelStrip::freezeDisplay( bool yn )
{ osgpanelstrip_->freezeDisplay( yn ); }


bool OSGTexturePanelStrip::isDisplayFrozen() const
{ return osgpanelstrip_->isDisplayFrozen(); }


void OSGTexturePanelStrip::updatePath()
{
    if ( !pathcoords_ )
	return;

    osg::ref_ptr<osg::Vec2Array> osgpath =
				    new osg::Vec2Array( pathcoords_->size() );

    for ( int idx=0; idx<osgpath->size(); idx++ )
    {
	Coord3 dummy( (*pathcoords_)[idx], 0.0 );
	mVisTrans::transform( displaytrans_.ptr(), dummy );
        (*osgpath)[idx] = osg::Vec2( dummy.x_, dummy.y_ );
    }

    osgpanelstrip_->setPath( *osgpath );
}


void OSGTexturePanelStrip::updatePath2TextureMapping()
{
    const TypeSet<float>& offsets = *pathtexoffsets_;

    osg::ref_ptr<osg::FloatArray> osgmapping =
					new osg::FloatArray( offsets.size() );

    for ( int idx=0; idx<osgmapping->size(); idx++ )
	(*osgmapping)[idx] = offsets[idx];

    osgpanelstrip_->setPath2TextureMapping( *osgmapping );
}


void OSGTexturePanelStrip::setPathTextureShift( float shift, int startidx )
{ osgpanelstrip_->setPathTextureShift( shift, startidx ); }


float OSGTexturePanelStrip::getPathTextureShift() const
{ return osgpanelstrip_->getPathTextureShift(); }


float OSGTexturePanelStrip::getPathTextureShiftStartIdx() const
{ return osgpanelstrip_->getPathTextureShiftStartIdx(); }


void OSGTexturePanelStrip::setZRange( const Interval<float>& zrange )
{
    Coord3 topdummy( Coord(), zrange.start_ );
    mVisTrans::transform( displaytrans_.ptr(), topdummy );
    Coord3 bottomdummy( Coord(), zrange.stop_ );
    mVisTrans::transform( displaytrans_.ptr(), bottomdummy );

    osgpanelstrip_->setZRange( topdummy.z_, bottomdummy.z_ );
}


Interval<float> OSGTexturePanelStrip::getZRange() const
{
    Coord3 topdummy( Coord(), osgpanelstrip_->getTop() );
    mVisTrans::transformBack( displaytrans_.ptr(), topdummy );
    Coord3 bottomdummy( Coord(), osgpanelstrip_->getBottom() );
    mVisTrans::transformBack( displaytrans_.ptr(), bottomdummy );

    return Interval<float>(topdummy.z_,bottomdummy.z_);
}


void OSGTexturePanelStrip::setZRange2TextureMapping(
					    const Interval<float>& offsets )
{
    osgpanelstrip_->setZRange2TextureMapping( true, offsets.start_,
					      offsets.stop_ );
}


void OSGTexturePanelStrip::unsetZRange2TextureMapping()
{ osgpanelstrip_->setZRange2TextureMapping( false ); }


bool OSGTexturePanelStrip::isZRange2TextureMappingSet() const
{ return osgpanelstrip_->isZRange2TextureMappingSet(); }


Interval<float> OSGTexturePanelStrip::getZRange2TextureMapping() const
{
    return Interval<float>( osgpanelstrip_->getTopTextureMapping(),
			    osgpanelstrip_->getBottomTextureMapping() );
}


void OSGTexturePanelStrip::setZTextureShift( float shift )
{ osgpanelstrip_->setZTextureShift( shift ); }


float OSGTexturePanelStrip::getZTextureShift() const
{ return osgpanelstrip_->getZTextureShift(); }


void OSGTexturePanelStrip::swapTextureAxes( bool yn )
{ osgpanelstrip_->swapTextureAxes( yn ); }


bool OSGTexturePanelStrip::areTextureAxesSwapped() const
{ return osgpanelstrip_->areTextureAxesSwapped(); }


void OSGTexturePanelStrip::smoothNormals( bool yn )
{ osgpanelstrip_->smoothNormals( yn ); }


bool OSGTexturePanelStrip::areNormalsSmoothed() const
{ return osgpanelstrip_->areNormalsSmoothed(); }


int OSGTexturePanelStrip::getNrTextures() const
{
    const std::vector<osg::Geometry*>& geometries =
	osgpanelstrip_->getGeometries();
    return geometries.size();

}


bool OSGTexturePanelStrip::getTextureDataInfo( int tidx,
	TextureDataInfo& texinfo ) const
{
    texinfo.setEmpty();
    const std::vector<osg::Geometry*>& geometries =
	osgpanelstrip_->getGeometries();

    if ( tidx>=geometries.size() )
	return false;

    const osg::Array* coords = geometries[tidx]->getVertexArray();
    const osg::Vec3Array* vtxcoords =
	dCast(const osg::Vec3Array*,coords);

    const osg::PrimitiveSet* ps = geometries[tidx]->getPrimitiveSet(0);

    if ( !vtxcoords || !ps ) return false;

    for ( int idx=0; idx<vtxcoords->size(); idx++ )
    {
	texinfo.coords_ += Coord3( vtxcoords->at(idx)[0], vtxcoords->at(idx)[1],
	    vtxcoords->at(idx)[2] );
    }

    for ( int idx=0; idx<ps->getNumIndices(); idx++ )
	texinfo.ps_ += ps->index( idx );

       return calcTextureCoordinates( tidx, texinfo.texcoords_ );

}


bool OSGTexturePanelStrip::getTextureInfo( int& width, int& height,
					   int& pixsize ) const
{
    const osg::Image* image = osgpanelstrip_->getCompositeTextureImage();
    if ( !image )
	return false;

    width = image->s();
    height = image->t();
    pixsize = image->getPixelSizeInBits() / 8;

    return true;
}


bool OSGTexturePanelStrip::calcTextureCoordinates( int geomidx,
						TypeSet<Coord>& coords ) const
{
    coords.setEmpty();
    osg::ref_ptr<const osg::Vec2Array> osgcoords =
			osgpanelstrip_->getCompositeTextureCoords( geomidx );
    if ( !osgcoords.valid() )
	return false;

    for ( int idx=0; idx<osgcoords->size(); idx++ )
	coords += Conv::to<Coord>( osgcoords->at(idx) );

    return true;
}


const unsigned char* OSGTexturePanelStrip::getTextureData() const
{
    const osg::Image* image = osgpanelstrip_->getCompositeTextureImage();
    return image ? image->data() : nullptr;
}

} // namespace visBase
