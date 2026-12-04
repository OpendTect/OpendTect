/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdataobject.h"
#include "visvolorthoslice.h"
#include "iopar.h"
#include "visdepthtabplanedragger.h"
#include "vistexturechannels.h"
#include "vistexturerect.h"
#include <osgGeo/LayeredTexture>

namespace visBase
{
void OrthogonalSlice::setDim( int dim )
{
    if ( dim<0 || dim>2 )
	return;

    TextureChannels* channels = slice_->getTextureChannels();
    if ( channels )
    {
	const osgGeo::ImageDataOrder dataorder = dim==2 ? osgGeo::TRS :
						 dim==1 ? osgGeo::SRT :
						 osgGeo::STR;

	osgGeo::LayeredTexture* laytex = channels->getOsgTexture();

	for ( int channel=0; channel<channels->nrChannels(); channel++ )
	{
	    const TypeSet<int>& osgids = *channels->getOsgIDs( channel );
	    for ( int idx=0; laytex && idx<osgids.size(); idx++ )
		laytex->setDataLayerImageOrder( osgids[idx], dataorder );
	}
    }

    curdim_ = dim;

    dragger_->setDim( dim );
    draggerMovementCB(0);
}


void OrthogonalSlice::setSliceNr( int nr, int dim )
{
    if ( dim<0 || dim>2 )
	dim = curdim_;

    TextureChannels* channels = slice_->getTextureChannels();
    if ( channels && dim==curdim_ )
    {
	osgGeo::LayeredTexture* laytex = channels->getOsgTexture();

	for ( int channel=0; channel<channels->nrChannels(); channel++ )
	{
	    const TypeSet<int>& osgids = *channels->getOsgIDs( channel );
	    for ( int idx=0; laytex && idx<osgids.size(); idx++ )
		laytex->setDataLayerSliceNr( osgids[idx], nr );
	}
    }

    slicenr_[dim] = nr;
}


} // namespace visBase
