/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgvolorthoslice.h"

#include "osgtexturechannels.h"
#include "vistexturerect.h"
#include <osgGeo/LayeredTexture>

namespace visBase
{

OSGOrthogonalSlice::OSGOrthogonalSlice()
    : OrthogonalSlice(sKeyOSGBackend())
{}


OSGOrthogonalSlice::~OSGOrthogonalSlice()
{}


void OSGOrthogonalSlice::applyDim( int dim )
{
    TextureChannels* channels = slice_->getTextureChannels();
    if ( !channels )
	return;

    const osgGeo::ImageDataOrder dataorder = dim==2 ? osgGeo::TRS :
					     dim==1 ? osgGeo::SRT :
					     osgGeo::STR;

    auto* osgchannels = dCast(OSGTextureChannels*,channels);
    osgGeo::LayeredTexture* laytex = osgchannels->getOsgTexture();

    for ( int channel=0; channel<channels->nrChannels(); channel++ )
    {
	const TypeSet<int>& osgids =
			*osgchannels->getOsgIDs( channel );
	for ( int idx=0; laytex && idx<osgids.size(); idx++ )
	    laytex->setDataLayerImageOrder( osgids[idx], dataorder );
    }
}


void OSGOrthogonalSlice::applySliceNr( int nr )
{
    TextureChannels* channels = slice_->getTextureChannels();
    if ( !channels )
	return;

    auto* osgchannels = dCast(OSGTextureChannels*,channels);
    osgGeo::LayeredTexture* laytex = osgchannels->getOsgTexture();

    for ( int channel=0; channel<channels->nrChannels(); channel++ )
    {
	const TypeSet<int>& osgids =
			*osgchannels->getOsgIDs( channel );
	for ( int idx=0; laytex && idx<osgids.size(); idx++ )
	    laytex->setDataLayerSliceNr( osgids[idx], nr );
    }
}

} // namespace visBase
