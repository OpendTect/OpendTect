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

#define mNrColors	255
mCreateBackendFactoryEntry( visBase::ColTabTextureChannel2RGBA );

namespace visBase
{
// TODO: Port to OSG (or remove?) MappedTextureDataSetImpl

class MappedTextureDataSetImpl : public MappedTextureDataSet
{
public:

mCreateDataObj( MappedTextureDataSetImpl );

int nrChannels() const override
{ return 0; } //{ return tc_->channels.getNum(); }


bool addChannel() override
{ return true; }


bool enableNotify( bool yn ) override
{ return true; } //{ return tc_->channels.enableNotify( yn ); }


void setNrChannels( int nr ) override
{} //{ tc_->channels.setNum( nr ); }


void touch() override
{} //{ tc_->touch(); }


//void setChannelData( int channel,const SbImagei32& image )
//{ tc_->channels.set1Value( channel, image ); }


//const SbImagei32* getChannelData() const
//{ return tc_->channels.getValues( 0 ); }


//SoNode* gtInvntrNode()
//{ return tc_; }


protected:

~MappedTextureDataSetImpl()
{} //{ unRefOsgPtr( tc_ ); }

//    SoTextureChannelSet*	tc_;
};


MappedTextureDataSetImpl::MappedTextureDataSetImpl( const char* backendkey )
    : MappedTextureDataSet( backendkey )
{}


mCreateFactoryEntry( MappedTextureDataSetImpl );


//============================================================================


TextureChannel2RGBA::TextureChannel2RGBA( const char* backendkey )
    : DataObject( backendkey )
{}


MappedTextureDataSet::MappedTextureDataSet( const char* backendkey )
    : DataObject( backendkey )
{}


TextureChannel2RGBA::~TextureChannel2RGBA()
{}


RefMan<MappedTextureDataSet> TextureChannel2RGBA::createMappedDataSet() const
{
    return MappedTextureDataSetImpl::create( backendKey() );
}


void TextureChannel2RGBA::getChannelName( int idx, uiString& res ) const
{
    res = tr("Layer %1").arg( idx+1 );
}


//============================================================================


ColTabTextureChannel2RGBA::ColTabTextureChannel2RGBA( const char* backendkey )
    : TextureChannel2RGBA( backendkey )
{}


ColTabTextureChannel2RGBA::~ColTabTextureChannel2RGBA()
{
    deepErase( coltabs_ );
}


void ColTabTextureChannel2RGBA::setChannels( TextureChannels* tc )
{
    attachChannels( tc );
    adjustNrChannels();
    update();
}


void ColTabTextureChannel2RGBA::adjustNrChannels()
{
    RefMan<TextureChannels> channels = channels_.get();
    const int nr = channels ? channels->nrChannels() : 0;

    while ( coltabs_.size() < nr )
    {
	coltabs_ += new ColTab::Sequence( ColTab::defSeqName() );
	enabled_ += true;
	opacity_ += 255;
    }

    while ( coltabs_.size() > nr )
    {
	delete coltabs_.removeSingle( nr );
	enabled_.removeSingle( nr );
	opacity_.removeSingle( nr );
    }
}


void ColTabTextureChannel2RGBA::swapChannels( int ch0, int ch1 )
{
    if ( !coltabs_.validIdx(ch0) || !coltabs_.validIdx(ch1) )
	return;

    coltabs_.swap( ch0, ch1 );
    enabled_.swap( ch0, ch1 );
    opacity_.swap( ch0, ch1 );

    update();
}


void ColTabTextureChannel2RGBA::notifyChannelInsert( int ch )
{
    if ( ch<0 || ch>coltabs_.size() )
	return;

    coltabs_.insertAt( new ColTab::Sequence(ColTab::defSeqName()), ch );
    enabled_.insert( ch, true );
    opacity_.insert( ch, 255 );

    update();
}


void ColTabTextureChannel2RGBA::notifyChannelRemove( int ch )
{
    if ( !coltabs_.validIdx(ch) )
	return;

    delete coltabs_.removeSingle( ch );
    enabled_.removeSingle( ch );
    opacity_.removeSingle( ch );

    update();
}


const ColTab::Sequence* ColTabTextureChannel2RGBA::getSequence( int ch ) const
{
    return coltabs_.validIdx(ch) ? coltabs_[ch] : nullptr;
}


bool ColTabTextureChannel2RGBA::isEnabled( int ch ) const
{
    return enabled_.validIdx(ch) ? (bool) enabled_[ch] : false;
}


unsigned char ColTabTextureChannel2RGBA::getTransparency( int ch ) const
{
    return opacity_.validIdx(ch) ? 255-opacity_[ch] : 255;
}


void ColTabTextureChannel2RGBA::getColors( int channelidx,
					   TypeSet<unsigned char>& cols ) const
{
    if ( !coltabs_.validIdx(channelidx) )
    {
	cols.setSize( 256*4, 255 );
	return;
    }

    const ColTab::Sequence& seq = *coltabs_[channelidx];
    if ( cols.size()!=((mNrColors+1)*4) )
	cols.setSize( ((mNrColors+1)*4), 0 );

    unsigned char* arr = cols.arr();
    for ( int idx=0; idx<mNrColors; idx++ )
    {
	const float val = ((float) idx)/(mNrColors-1);
	const OD::Color col = seq.color( val );

	(*arr++) = col.r();
	(*arr++) = col.g();
	(*arr++) = col.b();
	(*arr++) = 255-col.t();
    }

    const OD::Color col = seq.undefColor();
    (*arr++) = col.r();
    (*arr++) = col.g();
    (*arr++) = col.b();
    (*arr++) = 255-col.t();
}


void ColTabTextureChannel2RGBA::setSequence( int ch,
					     const ColTab::Sequence& seq )
{
    if ( !coltabs_.validIdx(ch) || *coltabs_[ch]==seq )
	return;

    *coltabs_[ch] = seq;
    applySequence( ch );
}


void ColTabTextureChannel2RGBA::setEnabled( int ch, bool yn )
{
    if ( !enabled_.validIdx(ch) || enabled_[ch]==yn )
	return;

    enabled_[ch] = yn;
    applyOpacity( ch );
}


void ColTabTextureChannel2RGBA::setTransparency( int ch, unsigned char t )
{
    if ( !opacity_.validIdx(ch) || opacity_[ch]==255-t )
	return;

    opacity_[ch] = 255-t;
    applyOpacity( ch );
}


} // namespace visBase
