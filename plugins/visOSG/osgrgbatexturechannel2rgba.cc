/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgrgbatexturechannel2rgba.h"

#include "osgtexturechannels.h"
#include "visosg.h"
#include <osgGeo/LayeredTexture>

namespace visBase
{

OSGRGBATextureChannel2RGBA::OSGRGBATextureChannel2RGBA()
    : RGBATextureChannel2RGBA(sKeyOSGBackend())
{}


OSGRGBATextureChannel2RGBA::~OSGRGBATextureChannel2RGBA()
{
    unRefOsgPtr( proc_ );
}


void OSGRGBATextureChannel2RGBA::setChannels( TextureChannels* ch )
{
    ops_.bind( channels_, ch );
}


void OSGRGBATextureChannel2RGBA::allowShading( bool yn )
{ ops_.allowShading( yn ); }


bool OSGRGBATextureChannel2RGBA::canUseShading() const
{ return ops_.canUseShading(); }


bool OSGRGBATextureChannel2RGBA::usesShading() const
{ return ops_.usesShading(); }


int OSGRGBATextureChannel2RGBA::getTexturePixelSizeInBits() const
{ return ops_.getTexturePixelSizeInBits(); }


const unsigned char* OSGRGBATextureChannel2RGBA::getTextureData() const
{ return ops_.getTextureData(); }


int OSGRGBATextureChannel2RGBA::getTextureWidth() const
{ return ops_.getTextureWidth(); }


int OSGRGBATextureChannel2RGBA::getTextureHeight() const
{ return ops_.getTextureHeight(); }


void OSGRGBATextureChannel2RGBA::notifyChannelInsert( int channel )
{
    if ( !ops_.laytex() || proc_ || channel!=3 )
	return;

    proc_ = new osgGeo::RGBALayerProcess( *ops_.laytex() );
    refOsgPtr( proc_ );
    proc_->applyUndefPerChannel( true );

    ops_.laytex()->addProcess( proc_ );

    RefMan<TextureChannels> channels = channels_.get();
    if ( channels )
    {
	for ( int idx=0; idx<=3; idx++ )
	{
	    const int layerid =
		    (*dCast(const OSGTextureChannels*,
			    channels.ptr())->getOsgIDs(idx))[0];
	    proc_->setDataLayerID( idx, layerid );
	    setEnabled( idx, enabled_[idx] );
	}
    }

    setTransparency( proctransparency_ );
}


void OSGRGBATextureChannel2RGBA::turnChannelOn( int channel, bool yn )
{
    if ( proc_ )
	proc_->turnOn( channel, yn );
}


void OSGRGBATextureChannel2RGBA::applyProcessOpacity(
					unsigned char transparency )
{
    if ( proc_ )
	proc_->setOpacity( 1.0f - sCast(float,transparency)/255.0f );
}


void OSGRGBATextureChannel2RGBA::swapProcessLayers( int ch0, int ch1 )
{
    if ( !proc_ )
	return;

    const int oldid0 = proc_->getDataLayerID( ch0 );
    proc_->setDataLayerID( ch0, proc_->getDataLayerID(ch1) );
    proc_->setDataLayerID( ch1, oldid0 );
}


void OSGRGBATextureChannel2RGBA::applyUndefPerChannel( bool yn )
{
    if ( proc_ && isUndefPerChannel()!=yn )
	proc_->applyUndefPerChannel( yn );
}


bool OSGRGBATextureChannel2RGBA::isUndefPerChannel() const
{
    return proc_ ? proc_->isUndefPerChannel() : true;
}


} // namespace visBase
