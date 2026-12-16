/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgtexturechannels.h"

#include "mousecursor.h"
#include "settingsaccess.h"
#include "visosg.h"
#include "vistexturechannelinfo.h"
#include <osgGeo/LayeredTexture>
#include <osg/Image>

namespace visBase
{

class OSGChannelInfo : public ChannelInfo
{
public:
				OSGChannelInfo(TextureChannels&);

    const TypeSet<int>&		getOsgIDs() const { return osgids_; }

protected:

    void			initComponents() override;
    void			setNrComponents(int) override;
    void			removeComponents() override;
    void			removeImages() override;
    void			handOver(bool freezeifnodata) override;

private:

    void			setOsgIDs(const TypeSet<int>&);
    void			updateOsgImages();
    osgGeo::LayeredTexture*	osgTexture();
    osgGeo::FilterType		filterType() const;

    ObjectSet<osg::Image>	osgimages_;
    TypeSet<int>		osgids_;
};


OSGChannelInfo::OSGChannelInfo( TextureChannels& nc )
    : ChannelInfo(nc)
{
    osgimages_.setNullAllowed();
}


osgGeo::LayeredTexture* OSGChannelInfo::osgTexture()
{
    return dCast(OSGTextureChannels*,&texturechannels_)->getOsgTexture();
}


osgGeo::FilterType OSGChannelInfo::filterType() const
{
    return texturechannels_.textureInterpolationEnabled() ? osgGeo::Linear
							  : osgGeo::Nearest;
}


void OSGChannelInfo::initComponents()
{
    osgGeo::LayeredTexture* osgtexture = osgTexture();

    TypeSet<int> osgids;
    const int osgid = osgtexture->addDataLayer();
    const osg::Vec4f imageudfcolor( 1.0, 1.0, 1.0, 0.0 );
    osgtexture->setDataLayerImageUndefColor( osgid, imageudfcolor );
    osgtexture->setDataLayerFilterType( osgid, filterType() );
    osgids += osgid;

    setOsgIDs( osgids );
}


void OSGChannelInfo::setNrComponents( int newsz )
{
    osgGeo::LayeredTexture* osgtexture = osgTexture();

    TypeSet<int> osgids = osgids_;
    while ( osgids.size()<newsz )
    {
	const int osgid = osgtexture->addDataLayer();
	osgtexture->setDataLayerFilterType( osgid, filterType() );
	osgids += osgid;
    }

    while ( osgids.size()>newsz )
    {
	osgtexture->removeDataLayer( osgids[newsz] );
	osgids.removeSingle( newsz );
    }

    setOsgIDs( osgids );
}


void OSGChannelInfo::removeComponents()
{
    osgGeo::LayeredTexture* osgtexture = osgTexture();
    for ( int idx=osgids_.size()-1; idx>=0; idx-- )
	osgtexture->removeDataLayer( osgids_[idx] );
}


void OSGChannelInfo::setOsgIDs( const TypeSet<int>& osgids )
{
    osgids_ = osgids;
    nrcomponents_ = osgids_.size();
    const int nr = osgids.size();

    while ( nr>osgimages_.size() )
	osgimages_ += nullptr;

    while ( osgimages_.size()>nr )
	unRefOsgPtr( osgimages_.removeSingle(nr) );
}


void OSGChannelInfo::removeImages()
{
    for ( int idx=0; idx<osgimages_.size(); idx++ )
    {
	if ( osgimages_.get(idx) )
	    unRefOsgPtr( osgimages_.get(idx) );
	osgimages_.replace( idx, nullptr );
    }
}


void OSGChannelInfo::updateOsgImages()
{
    if ( !mappeddata_[currentversion_] )
    {
	removeImages();
	return;
    }

    const unsigned char nrbands = isCurrentDataPremapped() ? 1 :
					    texturechannels_.nrTextureBands();

    const GLenum imageformat = nrbands>=4 ? GL_RGBA :
			       nrbands==3 ? GL_RGB :
			       nrbands==2 ? GL_LUMINANCE_ALPHA : GL_LUMINANCE;

    const od_int64 componentsize = nrElements( true );
    for ( int idx=0; idx<osgimages_.size(); idx++ )
    {
	if ( !osgimages_[idx] )
	{
	    auto* image = new osg::Image;
	    refOsgPtr( image );
	    osgimages_.replace( idx, image );
	}

	const od_int64 offset = idx * componentsize * nrbands;

	osgimages_[idx]->setImage( size_[2], size_[1], size_[0],
			    imageformat, imageformat, GL_UNSIGNED_BYTE,
			    mappeddata_[currentversion_]+offset,
			    osg::Image::NO_DELETE, 1 );
    }
}


void OSGChannelInfo::handOver( bool freezeifnodata )
{
    updateOsgImages();
    osgGeo::LayeredTexture* osgtexture = osgTexture();

    for ( int component=nrComponents()-1; component>=0; component-- )
    {
	const int osgid = osgids_[component];

	if ( isCurrentDataPremapped() )
	{
	    osgtexture->setDataLayerImage( osgid, osgimages_[component],
					   freezeifnodata );
	    osgtexture->setDataLayerUndefLayerID( osgid, -1 );
	}
	else
	{
	    osgtexture->setDataLayerImage( osgid, osgimages_[component],
			    freezeifnodata, texturechannels_.nrDataBands()-1 );

	    const int udflayerid = texturechannels_.nrUdfBands() ? osgid : -1;
	    osgtexture->setDataLayerUndefLayerID( osgid, udflayerid );
	    const int udfchannel = texturechannels_.nrTextureBands()==3 ? 2 : 3;
	    osgtexture->setDataLayerUndefChannel( osgid, udfchannel );

	    osg::Vec4f bordercolor( 1.0, 1.0, 1.0, 1.0 );
	    bordercolor[udfchannel] = 0.0;
	    osgtexture->setDataLayerBorderColor( osgid, bordercolor );
	}

	osgtexture->setDataLayerOrigin( osgid,
			    Conv::to<osg::Vec2f>(getOrigin()) );
	osgtexture->setDataLayerScale( osgid,
			    Conv::to<osg::Vec2f>(getScale()) );
    }
}


class OSGTextureChannels::TextureCallbackHandler :
					public osgGeo::LayeredTexture::Callback
{
public:
    TextureCallbackHandler()						{}
    void startWorkInProgress() const override
			{ MouseCursorManager::setOverride(MouseCursor::Wait); }
    void stopWorkInProgress() const override
			{ MouseCursorManager::restoreOverride(); }
};


#define mGetFilterType (interpolatetexture_ ? osgGeo::Linear : osgGeo::Nearest)

OSGTextureChannels::OSGTextureChannels()
    : TextureChannels(sKeyOSGBackend())
    , osgtexture_(new osgGeo::LayeredTexture)
    , texturecallbackhandler_(new TextureCallbackHandler())
{
    turnOn( true );

    osgtexture_->invertUndefLayers();
    osgtexture_->setDataLayerFilterType( osgtexture_->compositeLayerId(),
					 mGetFilterType );
    osgtexture_->setSeamPower( 1 );

    bool mipmapping = true;
    Settings::common().getYN( SettingsAccess::sKeyEnableMipmapping(),
			      mipmapping );
    osgtexture_->enableMipmapping( mipmapping );

    int anisotropicpower = 4;
    Settings::common().get( SettingsAccess::sKeyAnisotropicPower(),
			    anisotropicpower );
    osgtexture_->setAnisotropicPower( anisotropicpower );

    refOsgPtr( osgtexture_ );
    refOsgPtr( texturecallbackhandler_ );
    osgtexture_->addCallback( texturecallbackhandler_ );

    addChannel();
}


OSGTextureChannels::~OSGTextureChannels()
{
    deepErase( channelinfo_ );
    setChannels2RGBA( nullptr );

    osgtexture_->removeCallback( texturecallbackhandler_ );
    unRefOsgPtr( texturecallbackhandler_ );
    unRefOsgPtr( osgtexture_ );
}


ChannelInfo* OSGTextureChannels::createChannelInfo()
{
    return new OSGChannelInfo( *this );
}


void OSGTextureChannels::applyTextureInterpolation()
{
    for ( int idx=0; idx<osgtexture_->nrDataLayers(); idx++ )
    {
	const int layerid = osgtexture_->getDataLayerID( idx );
	if ( osgtexture_->getDataLayerFilterType(layerid) != mGetFilterType )
	    osgtexture_->setDataLayerFilterType( layerid, mGetFilterType );
    }
}


bool OSGTextureChannels::turnOn( bool yn )
{
    bool res = isOn();
    osgtexture_->turnOn( yn );

    return res;
}


bool OSGTextureChannels::isOn() const
{
    return osgtexture_->isOn();
}


StepInterval<float> OSGTextureChannels::getEnvelopeRange(
						unsigned char dim ) const
{
    if ( !osgtexture_->isEnvelopeDefined() )
	return StepInterval<float>::udf();

    if ( dim > 1 ) dim = 1;

    osg::Vec2f center = osgtexture_->envelopeCenter();
    osg::Vec2f halfsz = osgtexture_->textureEnvelopeSize() * 0.5f;

    return StepInterval<float>( center[dim]-halfsz[dim],
				center[dim]+halfsz[dim],
				1.0/osgtexture_->tilingPlanResolution()[dim] );
}


void OSGTextureChannels::setNonShaderResolution( int resolution )
{
    osgtexture_->setCompositeSubsampleSteps( resolution+1 );
}


int OSGTextureChannels::getNonShaderResolution() const
{
    return osgtexture_->getCompositeSubsampleSteps()-1;
}


osgGeo::LayeredTexture* OSGTextureChannels::getOsgTexture()
{
    return osgtexture_;
}


const osgGeo::LayeredTexture* OSGTextureChannels::getOsgTexture() const
{
    return osgtexture_;
}


const TypeSet<int>* OSGTextureChannels::getOsgIDs( int channel ) const
{
    if ( channel<0 || channel>=nrChannels() )
	return nullptr;

    const auto* info = dCast(const OSGChannelInfo*,channelinfo_[channel]);
    return &info->getOsgIDs();
}

} // namespace visBase
