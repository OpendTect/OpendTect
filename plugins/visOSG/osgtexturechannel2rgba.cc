/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturechannel2rgba.h"
#include "color.h"
#include "coltabsequence.h"
#include "coltab.h"
#include "visosg.h"
#include <osgGeo/LayeredTexture>
#include <osg/Image>

namespace visBase
{
void TextureChannel2RGBA::setChannels( TextureChannels* ch )
{
    RefMan<TextureChannels> channels = channels_.get();
    if ( ch!=channels.ptr() && laytex_ )
    {
	for ( int idx=laytex_->nrProcesses()-1; idx>=0; idx-- )
	    laytex_->removeProcess( laytex_->getProcess(idx) );
    }

    channels = ch;
    channels_ = ch;
    laytex_ = channels ? channels->getOsgTexture() : nullptr;
}


void TextureChannel2RGBA::allowShading( bool yn )
{
    if ( laytex_ ) laytex_->allowShaders( yn );
}


bool TextureChannel2RGBA::canUseShading() const
{
    return laytex_ ? laytex_->areShadersAllowed() : false;
}


bool TextureChannel2RGBA::usesShading() const
{
    return laytex_ ? laytex_->areShadersUsedNow() : false;
}


const osg::Image* TextureChannel2RGBA::createRGBA() const
{
     return laytex_ ? laytex_->getCompositeTextureImage() : 0;
}


int TextureChannel2RGBA::getTexturePixelSizeInBits() const
{
    if ( !createRGBA() ) return 0;
    return createRGBA()->getPixelSizeInBits();
}


const unsigned char* TextureChannel2RGBA::getTextureData() const
{
     if ( !createRGBA() ) return 0;
     return createRGBA()->data();
}


int TextureChannel2RGBA::getTextureWidth() const
{
    if ( !createRGBA() ) return 0;
    return createRGBA()->s();
}


int TextureChannel2RGBA::getTextureHeight() const
{
    if ( !createRGBA() ) return 0;
    return createRGBA()->t();
}


int ColTabTextureChannel2RGBA::maxNrChannels() const
{
    const int nrunits = laytex_ ? laytex_->nrTextureUnits() : -1;
    // Unit 0 is the shared color table. Until a context reports its limit,
    // keep the previous cap so attributes cannot be added without bound.
    if ( nrunits < 2 )
	return 7;

    return nrunits - 1;
}


ColTabTextureChannel2RGBA::~ColTabTextureChannel2RGBA()
{
    deepErase( coltabs_ );
    for ( int idx=0; idx<osgcolsequences_.size(); idx++ )
	unRefOsgPtr( osgcolsequences_[idx] );

    osgcolsequences_.erase();
    deepErase( osgcolseqarrays_ );
}


void ColTabTextureChannel2RGBA::update()
{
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
	    const int layerid = (*channels->getOsgIDs(channel))[0];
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


void ColTabTextureChannel2RGBA::setSequence( int ch,
					     const ColTab::Sequence& seq )
{
    if ( !coltabs_.validIdx(ch) || *coltabs_[ch]==seq )
	return;

    *coltabs_[ch] = seq;

    if ( laytex_ )
    {
	getColors( ch, *osgcolseqarrays_[ch] );
	osgcolsequences_[ch]->touch();

	if ( laytex_->getProcess(ch) )
	{
	    const OD::Color& udfcol = getSequence(ch)->undefColor();
	    laytex_->getProcess(ch)->setNewUndefColor(
						Conv::to<osg::Vec4f>(udfcol) );
	}
    }
}


void ColTabTextureChannel2RGBA::setEnabled( int ch, bool yn )
{
    if ( !enabled_.validIdx(ch) || enabled_[ch]==yn )
	return;

    enabled_[ch] = yn;

    if ( laytex_ )
    {
	const float opac = yn ? float(opacity_[ch])/255.0f : 0.0f;
	laytex_->getProcess(ch)->setOpacity( opac );
    }
}


void ColTabTextureChannel2RGBA::setTransparency( int ch, unsigned char t )
{
    if ( !opacity_.validIdx(ch) || opacity_[ch]==255-t )
	return;

    opacity_[ch] = 255-t;

    if ( laytex_ )
    {
	const float opac = enabled_[ch] ? float(opacity_[ch])/255.0f : 0.0f;
	laytex_->getProcess(ch)->setOpacity( opac );
    }
}


} // namespace visBase
