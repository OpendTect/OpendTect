/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visrgbatexturechannel2rgba.h"
#include "coltabsequence.h"
#include "uistrings.h"
#include "visosg.h"
#include <osgGeo/LayeredTexture>

namespace visBase
{
RGBATextureChannel2RGBA::~RGBATextureChannel2RGBA()
{
    unRefOsgPtr( proc_ );
}


void RGBATextureChannel2RGBA::notifyChannelInsert( int channel )
{
    if ( !laytex_ || proc_ || channel!=3 )
	return;

    proc_ = new osgGeo::RGBALayerProcess( *laytex_ );
    refOsgPtr( proc_ );
    proc_->applyUndefPerChannel( true );

    laytex_->addProcess( proc_ );

    RefMan<TextureChannels> channels = channels_.get();
    if ( channels )
    {
	for ( int idx=0; idx<=3; idx++ )
	{
	    const int layerid = (*channels->getOsgIDs(idx))[0];
	    proc_->setDataLayerID( idx, layerid );
	    setEnabled( idx, enabled_[idx] );
	}
    }

    setTransparency( proctransparency_ );
}


void RGBATextureChannel2RGBA::swapChannels( int ch0, int ch1 )
{
    if ( ch0>=0 && ch0<=3 && ch1>=0 && ch1<=3 )
    {
	const bool wason0 = isEnabled( ch0 );
	setEnabled( ch0, isEnabled(ch1) );
	setEnabled( ch1, wason0 );

	if ( proc_ )
	{
	    const int oldid0 = proc_->getDataLayerID( ch0 );
	    proc_->setDataLayerID( ch0, proc_->getDataLayerID(ch1) );
	    proc_->setDataLayerID( ch1, oldid0 );
	}
    }
}


void RGBATextureChannel2RGBA::setEnabled( int channel, bool yn )
{
    if ( enabled_.validIdx(channel) )
    {
	enabled_[channel] = yn;

	if ( proc_ )
	    proc_->turnOn( channel, yn );
    }
}


void RGBATextureChannel2RGBA::setTransparency( unsigned char transparency )
{
    proctransparency_ = transparency;

    if ( proc_ )
	proc_->setOpacity( 1.0f - sCast(float,transparency)/255.0f );
}


void RGBATextureChannel2RGBA::applyUndefPerChannel( bool yn )
{
    if ( proc_ && isUndefPerChannel()!=yn )
	proc_->applyUndefPerChannel( yn );
}


bool RGBATextureChannel2RGBA::isUndefPerChannel() const
{
    return proc_ ? proc_->isUndefPerChannel() : true;
}


} // namespace visBase
