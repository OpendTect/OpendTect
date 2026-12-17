/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgtexturechannel2rgba.h"

#include "color.h"
#include "coltabsequence.h"
#include "osgtexturechannels.h"
#include "visosg.h"
#include <osgGeo/LayeredTexture>
#include <osg/Image>

namespace visBase
{

void LayeredTextureOps::bind( WeakPtr<TextureChannels>& slot,
			      TextureChannels* next )
{
    RefMan<TextureChannels> current = slot.get();
    if ( next!=current.ptr() && laytex_ )
    {
	for ( int idx=laytex_->nrProcesses()-1; idx>=0; idx-- )
	    laytex_->removeProcess( laytex_->getProcess(idx) );
    }

    slot = next;
    laytex_ = next ? dCast(OSGTextureChannels*,next)->getOsgTexture() : nullptr;
}


void LayeredTextureOps::allowShading( bool yn )
{
    if ( laytex_ ) laytex_->allowShaders( yn );
}


bool LayeredTextureOps::canUseShading() const
{
    return laytex_ ? laytex_->areShadersAllowed() : false;
}


bool LayeredTextureOps::usesShading() const
{
    return laytex_ ? laytex_->areShadersUsedNow() : false;
}


const osg::Image* LayeredTextureOps::createRGBA() const
{
     return laytex_ ? laytex_->getCompositeTextureImage() : 0;
}


int LayeredTextureOps::getTexturePixelSizeInBits() const
{
    if ( !createRGBA() ) return 0;
    return createRGBA()->getPixelSizeInBits();
}


const unsigned char* LayeredTextureOps::getTextureData() const
{
     if ( !createRGBA() ) return 0;
     return createRGBA()->data();
}


int LayeredTextureOps::getTextureWidth() const
{
    if ( !createRGBA() ) return 0;
    return createRGBA()->s();
}


int LayeredTextureOps::getTextureHeight() const
{
    if ( !createRGBA() ) return 0;
    return createRGBA()->t();
}


OSGColTabTextureChannel2RGBA::OSGColTabTextureChannel2RGBA()
    : ColTabTextureChannel2RGBA(sKeyOSGBackend())
{}


OSGColTabTextureChannel2RGBA::~OSGColTabTextureChannel2RGBA()
{
    // Sequences before their arrays, as the members are released in reverse
    osgcolsequences_.erase();
    osgcolseqarrays_.erase();
}


void OSGColTabTextureChannel2RGBA::allowShading( bool yn )
{ ops_.allowShading( yn ); }


bool OSGColTabTextureChannel2RGBA::canUseShading() const
{ return ops_.canUseShading(); }


bool OSGColTabTextureChannel2RGBA::usesShading() const
{ return ops_.usesShading(); }


int OSGColTabTextureChannel2RGBA::getTexturePixelSizeInBits() const
{ return ops_.getTexturePixelSizeInBits(); }


const unsigned char* OSGColTabTextureChannel2RGBA::getTextureData() const
{ return ops_.getTextureData(); }


int OSGColTabTextureChannel2RGBA::getTextureWidth() const
{ return ops_.getTextureWidth(); }


int OSGColTabTextureChannel2RGBA::getTextureHeight() const
{ return ops_.getTextureHeight(); }


int OSGColTabTextureChannel2RGBA::maxNrChannels() const
{
    const int nrunits = ops_.laytex() ? ops_.laytex()->nrTextureUnits() : -1;
    // Unit 0 is the shared color table. Until a context reports its limit,
    // keep the previous cap so attributes cannot be added without bound.
    if ( nrunits < 2 )
	return 7;

    return nrunits - 1;
}


void OSGColTabTextureChannel2RGBA::attachChannels( TextureChannels* ch )
{
    ops_.bind( channels_, ch );
}


void OSGColTabTextureChannel2RGBA::update()
{
    osgGeo::LayeredTexture* laytex_ = ops_.laytex();
    if ( laytex_ )
    {
	TypeSet<int> layerids;
	for ( int procidx=laytex_->nrProcesses()-1; procidx>=0; procidx-- )
	{
	    mDynamicCastGet( osgGeo::ColTabLayerProcess*, proc,
			     laytex_->getProcess(procidx) );

	    const int layerid = proc->getDataLayerID();
	    if ( laytex_->getDataLayerIndex(layerid)<0 )
	    {
		const osgGeo::ColorSequence* colseq = proc->getColorSequence();
		int colseqidx = -1;
		for ( int idx=0; idx<osgcolsequences_.size(); idx++ )
		{
		    if ( osgcolsequences_[idx].get() == colseq )
		    {
			colseqidx = idx;
			break;
		    }
		}

		osgcolsequences_.removeSingle( colseqidx );
		osgcolseqarrays_.removeSingle( colseqidx );
		laytex_->removeProcess( proc );
	    }
	    else
		layerids.insert( 0, layerid );
	}

	RefMan<TextureChannels> channels = channels_.get();
	if ( !channels )
	    return;

	for ( int channel=0; channel<channels->nrChannels(); channel++ )
	{
	    const int layerid =
		    (*dCast(const OSGTextureChannels*,
			    channels.ptr())->getOsgIDs(channel))[0];
	    int procidx = layerids.indexOf(layerid);

	    mDynamicCastGet( osgGeo::ColTabLayerProcess*, proc,
			     laytex_->getProcess(procidx) );

	    if ( procidx != channel )
	    {
		if ( !proc )
		{
		    procidx = laytex_->nrProcesses();
		    proc = new osgGeo::ColTabLayerProcess( *laytex_ );
		    laytex_->addProcess( proc );
		    for ( int idx=channels->nrDataBands()-1; idx>=0; idx-- )
			proc->setDataLayerID( idx, layerid, idx );

		    TypeSet<unsigned char>* ts = new TypeSet<unsigned char>();
		    getColors( channel, *ts );
		    osgcolseqarrays_ += ts;
		    osgcolsequences_ +=
				new osgGeo::ColorSequence( ts->arr() );

		    proc->setColorSequence( osgcolsequences_[procidx].get() );

		    const OD::Color& udfcol =
					    getSequence(channel)->undefColor();
		    proc->setNewUndefColor( Conv::to<osg::Vec4f>(udfcol) );
		}
		else
		    layerids.removeSingle( procidx );

		for ( int idx=procidx; idx>channel; idx-- )
		{
		    laytex_->moveProcessEarlier( proc );
		    osgcolsequences_.swap( idx, idx-1 );
		    osgcolseqarrays_.swap( idx, idx-1 );
		}

		layerids.insert( channel, layerid );
	    }
	    else
	    {
		for ( int idx=channels->nrDataBands()-1; idx>=0; idx-- )
		{
		    int newid = layerid;
		    if ( idx && channels->isCurrentDataPremapped(channel) )
			newid = -1;

		    proc->setDataLayerID( idx, newid, idx );
		}
	    }
	}
    }
}


void OSGColTabTextureChannel2RGBA::applySequence( int ch )
{
    if ( !ops_.laytex() )
	return;

    getColors( ch, *osgcolseqarrays_[ch] );
    osgcolsequences_[ch]->touch();

    if ( ops_.laytex()->getProcess(ch) )
    {
	const OD::Color& udfcol = getSequence(ch)->undefColor();
	ops_.laytex()->getProcess(ch)->setNewUndefColor(
						Conv::to<osg::Vec4f>(udfcol) );
    }
}


void OSGColTabTextureChannel2RGBA::applyOpacity( int ch )
{
    if ( !ops_.laytex() )
	return;

    const float opac = enabled_[ch] ? float(opacity_[ch])/255.0f : 0.0f;
    ops_.laytex()->getProcess(ch)->setOpacity( opac );
}

} // namespace visBase
