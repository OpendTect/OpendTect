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

void LayeredTextureOps::setLaytex( osgGeo::LayeredTexture* laytex )
{
    laytex_ = laytex;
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
    for ( int idx=0; idx<osgcolsequences_.size(); idx++ )
	unRefOsgPtr( osgcolsequences_[idx] );

    osgcolsequences_.erase();
    deepErase( osgcolseqarrays_ );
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
    RefMan<TextureChannels> channels = channels_.get();
    if ( ch!=channels.ptr() && ops_.laytex() )
    {
	for ( int idx=ops_.laytex()->nrProcesses()-1; idx>=0; idx-- )
	    ops_.laytex()->removeProcess( ops_.laytex()->getProcess(idx) );
    }

    channels_ = ch;
    ops_.setLaytex( ch ? dCast(OSGTextureChannels*,ch)->getOsgTexture()
			    : nullptr );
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
		const int colseqidx = osgcolsequences_.indexOf( colseq );
		unRefOsgPtr( osgcolsequences_.removeSingle(colseqidx) );
		delete osgcolseqarrays_.removeSingle( colseqidx );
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
		    auto* colseq = new osgGeo::ColorSequence( ts->arr() );
		    refOsgPtr( colseq );
		    osgcolsequences_ += colseq;

		    proc->setColorSequence( osgcolsequences_[procidx] );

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
