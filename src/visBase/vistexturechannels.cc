/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturechannels.h"
#include "vistexturechannelinfo.h"
#include "coord.h"
#include "coltabmapper.h"
#include "valseriesimpl.h"
#include "vistexturechannel2rgba.h"

#define mNrColors	255
mCreateBackendFactoryEntry( visBase::TextureChannels );

namespace visBase
{

TextureChannels::TextureChannels( const char* backendkey )
    : DataObject( backendkey )
{}


TextureChannels::~TextureChannels()
{}


ChannelInfo::ChannelInfo( TextureChannels& nc )
    : texturechannels_(nc)
    , histogram_( mNrColors, 0 )
    , origin_( 0.0, 0.0 )
    , scale_( 1.0, 1.0 )
{
    size_[0] = 0;
    size_[1] = 0;
    size_[2] = 0;

    mappeddata_.setNullAllowed();
    unmappeddata_.setNullAllowed();
    setNrVersions( 1 );
}


ChannelInfo::~ChannelInfo()
{
    setNrVersions( 0 );
}


void ChannelInfo::setSize( int s0, int s1, int s2 )
{
    if ( size_[0]==s0 && size_[1]==s1 && size_[2]==s2 )
	return;

    size_[0]=s0;
    size_[1]=s1;
    size_[2]=s2;

    removeCaches();
}


int ChannelInfo::getSize( unsigned char dim ) const
{ return size_[dim]; }


void ChannelInfo::setOrigin( const Coord& origin )
{ origin_ = origin; }


const Coord& ChannelInfo::getOrigin() const
{ return origin_; }


void ChannelInfo::setScale( const Coord& scale )
{ scale_ = scale; }


const Coord& ChannelInfo::getScale() const
{ return scale_; }


od_int64 ChannelInfo::nrElements( bool percomponent ) const
{
    od_int64 nrelements = size_[0];
    nrelements *= size_[1];
    nrelements *= size_[2];
    if ( !percomponent )
	nrelements *= nrComponents();

    return nrelements;
}


const ColTab::Mapper& ChannelInfo::getColTabMapper( int version ) const
{ return *mappers_[version]; }


void ChannelInfo::setColTabMapperSetup( const ColTab::MapperSetup& setup )
{
    if ( mappers_.isEmpty() )
    {
	pErrMsg("No mappers");
	return;
    }

    const int current = getCurrentVersion();
    if ( mappers_[current]->setup_==setup )
	return;

    bool autoscalechange = false;
    for ( int idx=0; idx<mappers_.size(); idx++ )
    {
	if ( mappers_[idx]->setup_.type_ != setup.type_ )
	    autoscalechange = true;

	mappers_[idx]->setup_ = setup;
    }

    if ( autoscalechange )
	mappers_[current]->setup_.triggerAutoscaleChange();
    else
	mappers_[current]->setup_.triggerRangeChange();
}


const ColTab::MapperSetup& ChannelInfo::getColTabMapperSetup(int version) const
{
    if ( mappers_.validIdx(version) )
	return mappers_[version]->setup_;

    pErrMsg( "version >= mappers_.size()" );
    if ( mappers_.isEmpty() )
    {
	mDefineStaticLocalObject( ColTab::MapperSetup, ctms, );
	return ctms;
    }

    return mappers_.last()->setup_;
}


void ChannelInfo::clipData( int version, TaskRunner* tr )
{
    for ( int idx=0; idx<nrVersions(); idx++ )
    {
	if ( version!=-1 && idx!=version )
	    continue;

	if ( !unmappeddata_[idx] )
	    continue;

	mappers_[idx]->setData( *unmappeddata_[idx], tr );
	mappers_[idx]->setup_.triggerRangeChange();
    }
}


bool ChannelInfo::reMapData(bool dontreclip,TaskRunner* tr )
{
    for ( int idx=nrVersions()-1; idx>=0; idx-- )
    {
	if ( !dontreclip &&
	    mappers_[idx]->setup_.type_!=ColTab::MapperSetup::Fixed )
	    clipData( idx, tr );

	if ( !mapData( idx, tr ) )
	    return false;
    }

    return true;
}


void ChannelInfo::removeCaches()
{
    ObjectSet<unsigned char> mappeddata = mappeddata_;
    ObjectSet<const ValueSeries<float> > unmappeddata = unmappeddata_;
    for ( int idx=0; idx<ownsmappeddata_.size(); idx++ )
    {
	mappeddata_.replace( idx, nullptr );
	unmappeddata_.replace( idx, nullptr );
    }

    removeImages();

    texturechannels_.update( this );

    for ( int idx=0; idx<ownsmappeddata_.size(); idx++ )
    {
	if ( ownsmappeddata_[idx] )
	    delete [] mappeddata[idx];
	if ( ownsunmappeddata_[idx] )
	    delete unmappeddata[idx];
    }
}


void ChannelInfo::setNrVersions( int nsz )
{
    if ( nsz && currentversion_>=nsz )
	setCurrentVersion( nsz-1 );

    while ( nsz<mappeddata_.size() )
    {
	if ( ownsmappeddata_[nsz] )
	    delete [] mappeddata_[nsz];
	if ( ownsunmappeddata_[nsz] )
	    delete unmappeddata_[nsz];

	mappeddata_.removeSingle( nsz );
	unmappeddata_.removeSingle( nsz );
	ownsmappeddata_.removeSingle( nsz );
	ownsunmappeddata_.removeSingle( nsz );
	delete mappers_.removeSingle( nsz );
    }

    const ColTab::MapperSetup* templ = mappers_.size()
	? &mappers_[0]->setup_
	: nullptr;

    while ( mappeddata_.size()<nsz )
    {
	mappeddata_ += nullptr;
	unmappeddata_ += nullptr;
	ownsmappeddata_ += false;
	ownsunmappeddata_ += false;

	auto* mapper = new ColTab::Mapper;
	if ( templ )
	    mapper->setup_ = *templ;
	mappers_ += mapper;
    }
}


int ChannelInfo::nrVersions() const
{ return ownsmappeddata_.size(); }


bool ChannelInfo::setUnMappedData( int version, const ValueSeries<float>* data,
			  OD::PtrPolicy policy, TaskRunner* tr, bool skipclip )
{
    if ( version<0 || version>=nrVersions() )
    {
	if ( policy==OD::TakeOverPtr ) delete [] data;
	return false;
    }

    const od_int64 nrelements = nrElements( false );

    if ( unmappeddata_[version] )
    {
	if ( ownsunmappeddata_[version] )
	    delete unmappeddata_[version];

	unmappeddata_.replace( version, nullptr );
    }

    if ( policy==OD::UsePtr || policy==OD::TakeOverPtr )
    {
	unmappeddata_.replace( version, data );
	ownsunmappeddata_[version] = policy==OD::TakeOverPtr;
    }
    else if ( policy==OD::CopyPtr )
    {
	if ( data )
	{
	    ValueSeries<float>* newdata =
		new MultiArrayValueSeries<float,float>(nrelements);
	    if ( !newdata || !newdata->isOK() ) return false;
	    data->getValues( *newdata, nrelements );
	    unmappeddata_.replace( version, newdata );
	}
	else
	{
	    unmappeddata_.replace( version, nullptr );
	}

	ownsunmappeddata_[version] = true;
    }

    const ColTab::MapperSetup& ms = mappers_[version]->setup_;
    if ( !skipclip && ms.type_!=ColTab::MapperSetup::Fixed )
	clipData( version, tr );

    return mapData( version, tr );
}


bool ChannelInfo::mapData( int version, TaskRunner* tr )
{
    if ( version<0 || version>=unmappeddata_.size() )
	return true;

    //Make sure old data is alive until it's replaced in Coin
    ArrPtrMan<unsigned char> oldptr;

    if ( mappeddata_[version] &&
	 (!ownsmappeddata_[version] || !unmappeddata_[version] ) )
    {
	if ( ownsmappeddata_[version] )
	    oldptr = mappeddata_[version];

	mappeddata_.replace( version, nullptr );
    }

    if ( !unmappeddata_[version] )
    {
	texturechannels_.update( this );
	removeImages();
	return true;
    }

    const od_int64 nrelements = nrElements( false );
    const unsigned char spacing = texturechannels_.nrTextureBands();

    if ( !mappeddata_[version] )
    {
	mDeclareAndTryAlloc(unsigned char*, mappeddata,
			    unsigned char[nrelements*spacing] );
	if ( !mappeddata ) return false;

	mappeddata_.replace( version, mappeddata );
	ownsmappeddata_[version] = true;
    }

    unsigned char* mappedudfs = nullptr;
    if ( texturechannels_.nrUdfBands() )
	mappedudfs = mappeddata_[version] + texturechannels_.nrDataBands();

    ColTab::MapperTask< unsigned char>	maptask( *mappers_[version], nrelements,
	    mNrColors, *unmappeddata_[version],
	    mappeddata_[version], spacing,
	    mappedudfs, spacing );

    if ( TaskRunner::execute( tr, maptask ) )
    {
	int max = 0;
	const unsigned int* histogram = maptask.getHistogram();
	for ( int idx=mNrColors-1; idx>=0; idx-- )
	{
	    if ( histogram[idx]>max )
		max = histogram[idx];
	}

	if ( max == 0 )
	    OD::memZero( histogram_.arr(), histogram_.size()*sizeof(float) );
	else
	{
	    for ( int idx=mNrColors-1; idx>=0; idx-- )
		histogram_[idx] = (float) histogram[idx]/max;
	}

	texturechannels_.update( this );
	return true;
    }

    return false;
}


bool ChannelInfo::setMappedData( int version, unsigned char* data,
				  OD::PtrPolicy policy )
{
    if ( mappeddata_.size()<version )
	{ pErrMsg("nrVersions not set" ); return false; }

    if ( mappeddata_[version] )
    {
	if (  ownsmappeddata_[version] )
	    delete mappeddata_[version];
	mappeddata_.replace( version, nullptr );
    }

    if ( policy==OD::UsePtr || policy==OD::TakeOverPtr )
    {
	mappeddata_.replace( version, data );
	ownsmappeddata_[version] = policy==OD::TakeOverPtr;
    }
    else if ( policy==OD::CopyPtr )
    {
	const od_int64 nrelements = nrElements( false );

	if ( data )
	{
	    mDeclareAndTryAlloc(unsigned char*, newdata,
				unsigned char[nrelements] );
	    if ( !newdata ) return false;
	    OD::memCopy( newdata, data, nrelements*sizeof(unsigned char) );
	    mappeddata_.replace( version, newdata );
	}
	else
	{
	    mappeddata_.replace( version, nullptr );
	}

	ownsmappeddata_[version] = true;
    }

    texturechannels_.update( this );
    return true;
}


int ChannelInfo::getCurrentVersion() const { return currentversion_; }


void ChannelInfo::setCurrentVersion( int nidx )
{
    if ( mappeddata_.size() && (nidx<0 || nidx>=mappeddata_.size() ) )
	{ pErrMsg("Invalid index"); return; }

    currentversion_ = nidx;
    texturechannels_.update( this );
}


bool ChannelInfo::isCurrentDataPremapped() const
{
    if ( !unmappeddata_.validIdx(currentversion_) )
	return false;

    return !unmappeddata_[currentversion_];
}



void TextureChannels::setSize( int channel, int s0, int s1, int s2 )
{
    if ( !channelinfo_.validIdx(channel) )
	return;

    channelinfo_[channel]->setSize( s0, s1, s2 );
}


int TextureChannels::getSize( int channel, unsigned char dim ) const
{
    if ( !channelinfo_.validIdx(channel) )
	return -1;

    return channelinfo_[channel]->getSize( dim );
}


void TextureChannels::setOrigin( int channel, const Coord& origin )
{
    if ( channelinfo_.validIdx(channel) )
	channelinfo_[channel]->setOrigin( origin );
}


const Coord& TextureChannels::getOrigin( int channel ) const
{
    if ( !channelinfo_.validIdx(channel) )
	return Coord::udf();

    return channelinfo_[channel]->getOrigin();
}


void TextureChannels::setScale( int channel, const Coord& scale )
{
    if ( channelinfo_.validIdx(channel) )
	channelinfo_[channel]->setScale( scale );
}


const Coord& TextureChannels::getScale( int channel ) const
{
    if ( !channelinfo_.validIdx(channel) )
	return Coord::udf();

    return channelinfo_[channel]->getScale();
}


int TextureChannels::nrChannels() const
{
    return channelinfo_.size();
}


bool TextureChannels::validIdx( int idx ) const
{
    return channelinfo_.validIdx( idx );
}


int TextureChannels::addChannel()
{
    ChannelInfo* newchannel = createChannelInfo();

    const int res = channelinfo_.size();
    if ( res )
    {
	newchannel->setSize( channelinfo_[0]->getSize(0),
			     channelinfo_[0]->getSize(1),
			     channelinfo_[0]->getSize(2) );
	newchannel->setOrigin( channelinfo_[0]->getOrigin() );
	newchannel->setScale( channelinfo_[0]->getScale() );
    }

    channelinfo_.add( newchannel );
    newchannel->initComponents();

    update( res );

    if ( tc2rgba_ )
	tc2rgba_->notifyChannelInsert( res );

    return res;
}


void TextureChannels::swapChannels( int t0, int t1 )
{
    if ( t0<0 || t1<0 || t0>=channelinfo_.size() || t1>=channelinfo_.size() )
	return;

    channelinfo_.swap( t0, t1 );


    update( t0 );
    update( t1 );

    if ( tc2rgba_ )
	tc2rgba_->swapChannels( t0, t1 );
}


int TextureChannels::insertChannel( int channel )
{
    if ( channel>=channelinfo_.size() )
	return addChannel();

    if ( channel<0 )
	{ pErrMsg("Negative index"); channel=0; }

    ChannelInfo* newchannel = createChannelInfo();
    channelinfo_.insertAt( newchannel, channel );
    for ( int idy=channel; idy<nrChannels(); idy++ )
	update( idy );

    if ( tc2rgba_ )
	tc2rgba_->notifyChannelInsert( channel );

    return channel;
}


void TextureChannels::removeChannel( int channel )
{
    if ( !channelinfo_.validIdx(channel) )
	return;

    channelinfo_.get(channel)->removeComponents();

    delete channelinfo_.removeSingle(channel);

    if ( tc2rgba_ )
	tc2rgba_->notifyChannelRemove( channel );
}


void TextureChannels::setColTabMapperSetup( int channel,
					    const ColTab::MapperSetup& setup )
{
    if ( channel<0 || channel>=channelinfo_.size() )
	{ pErrMsg("Index out of bounds"); return; }

    channelinfo_[channel]->setColTabMapperSetup( setup );
}


void TextureChannels::reMapData( int channel, bool dontreclip, TaskRunner* tr )
{
    if ( channel<0 || channel>=channelinfo_.size() )
	{ pErrMsg("Index out of bounds"); return; }

    channelinfo_[channel]->reMapData( dontreclip, tr );
}


const TypeSet<float>* TextureChannels::getHistogram( int channel ) const
{
    if ( !channelinfo_.validIdx(channel) )
	return 0;

    return &channelinfo_[channel]->getHistogram();
}


const ColTab::MapperSetup&
TextureChannels::getColTabMapperSetup( int channel, int version ) const
{ return channelinfo_[channel]->getColTabMapperSetup( version ); }


const ColTab::Mapper&
TextureChannels::getColTabMapper( int channel, int version ) const
{ return channelinfo_[channel]->getColTabMapper( version ); }


int TextureChannels::getNrComponents( int channel ) const
{ return channelinfo_[channel]->nrComponents(); }


void TextureChannels::setNrComponents( int channel, int newsz )
{
    if ( !channelinfo_.validIdx(channel) )
	return;

    if ( newsz==channelinfo_[channel]->nrComponents() )
	return;

    channelinfo_[channel]->setNrComponents( newsz );
}


int TextureChannels::nrVersions( int channel ) const
{ return channelinfo_[channel]->nrVersions(); }


void TextureChannels::setNrVersions( int channel, int newsz )
{
    if ( !channelinfo_.validIdx(channel) )
	return;

    channelinfo_[channel]->setNrVersions( newsz );
}


int TextureChannels::currentVersion( int channel ) const
{
    if ( !channelinfo_.validIdx(channel) )
	channel = 0;

    return channelinfo_[channel]->getCurrentVersion();
}


void TextureChannels::setCurrentVersion( int channel, int version )
{
    if ( !channelinfo_.validIdx(channel) )
	channel = 0;

    channelinfo_[channel]->setCurrentVersion( version );
}


bool TextureChannels::isCurrentDataPremapped( int channel ) const
{
    if ( !channelinfo_.validIdx(channel) )
	return false;

    return channelinfo_[channel]->isCurrentDataPremapped();
}


bool TextureChannels::setUnMappedVSData( int channel, int version,
			    const ValueSeries<float>* data, OD::PtrPolicy cp,
			    TaskRunner* tr, bool skipclip )
{
    if ( channel<0 || channel>=channelinfo_.size() )
    {
	if ( cp==OD::TakeOverPtr ) delete data;
	return false;
    }

    return channelinfo_[channel]->setUnMappedData( version, data, cp,
						   tr, skipclip );
}


bool TextureChannels::setUnMappedData( int channel, int version,
	const float* data, OD::PtrPolicy cp, TaskRunner* tr, bool skipclip )
{
    if ( !channelinfo_.validIdx(channel) )
    {
	if ( cp==OD::TakeOverPtr ) delete [] data;
	return false;
    }

    const od_int64 nrelements = channelinfo_[channel]->nrElements( false );
    const float* useddata = data;
    if ( useddata && cp==OD::CopyPtr )
    {
	mDeclareAndTryAlloc( float*, newdata, float[nrelements] );
	if ( !useddata )
	    return false;

	OD::memCopy( newdata, data, nrelements * sizeof(float) );
	cp = OD::TakeOverPtr;
	useddata = newdata;
    }

    ValueSeries<float>* vs = useddata
	? new ArrayValueSeries<float,float>(
	    const_cast<float*>(useddata), cp==OD::TakeOverPtr, nrelements )
	: nullptr;

    return channelinfo_[channel]->setUnMappedData( version, vs, OD::TakeOverPtr,
						   tr, skipclip );
}


bool TextureChannels::setMappedData( int channel, int version,
				     unsigned char* data,
				     OD::PtrPolicy cp )
{
    setUnMappedData( channel, version, nullptr, OD::UsePtr, nullptr );

    if ( channel<0 || channel>=channelinfo_.size() )
    {
	if ( cp==OD::TakeOverPtr ) delete [] data;
	return false;
    }

    return channelinfo_[channel]->setMappedData( version, data, cp );
}


bool TextureChannels::setChannels2RGBA( TextureChannel2RGBA* nt )
{
    const int oldnrtexturebands = nrTextureBands();

    if ( tc2rgba_ )
	tc2rgba_->setChannels( nullptr );

    tc2rgba_ = nt;

    if ( tc2rgba_ )
    {
	tc2rgba_->setChannels( this );
	for ( int channel=0; channel<nrChannels(); channel++ )
	{
	    if ( oldnrtexturebands != nrTextureBands() )
		reMapData( channel, true, nullptr );

	    update( channel );
	}
    }

    return true;
}


const TextureChannel2RGBA* TextureChannels::getChannels2RGBA() const
{ return tc2rgba_.ptr(); }


TextureChannel2RGBA* TextureChannels::getChannels2RGBA()
{ return tc2rgba_.ptr(); }


const SbImagei32* TextureChannels::getChannels() const
{ return nullptr; }

SbImagei32* TextureChannels::getChannels()
{ return nullptr; }


void TextureChannels::update( ChannelInfo* ti )
{
    const int channel= channelinfo_.indexOf( ti );
    if ( channel==-1 )
	return;

    update( channel );
}


unsigned char TextureChannels::nrDataBands() const
{
    const bool uselowressignalpower = true;    // tuneable

    unsigned char nrdatabands = 1;
    // Improve color table mapping quality of mipmapped fragment shader
    if ( tc2rgba_ && tc2rgba_->canSetSequence() && tc2rgba_->canUseShading() )
	nrdatabands += uselowressignalpower ? 1 : 2;

    return nrdatabands;
}


void TextureChannels::update( int channel, bool freezeifnodata )
{
    channelinfo_[channel]->handOver( freezeifnodata );

    if ( getChannels2RGBA() )
	getChannels2RGBA()->setChannels( this );
}


void TextureChannels::touchMappedData()
{
    pErrMsg("Is this function needed?");
}


void TextureChannels::enableTextureInterpolation( bool yn )
{
    interpolatetexture_ = yn;
    applyTextureInterpolation();
}


bool TextureChannels::textureInterpolationEnabled() const
{
    return interpolatetexture_;
}


void TextureChannels::unfreezeOldData( int channel )
{
    if ( channelinfo_.validIdx(channel) )
	update( channel, false );
}

} // namespace visBase
