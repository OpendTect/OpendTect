/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturerect.h"
#include "coord.h"
#include "vistexturechannels.h"

mCreateBackendFactoryEntry( visBase::TextureRectangle );

namespace visBase
{
TextureRectangle::TextureRectangle( const char* backendkey )
    : VisualObjectImpl( backendkey, false )
    , spanvec0_( 0.0, 0.0, 0.0 )
    , spanvec1_( 0.0, 0.0, 0.0 )
{}


TextureRectangle::~TextureRectangle()
{}


void TextureRectangle::setTextureChannels( TextureChannels* channels )
{
    channels_ = channels;
    attachTexture();
}


TextureChannels* TextureRectangle::getTextureChannels()
{
    return channels_.ptr();
}


const Coord3& TextureRectangle::getSpanningVector( int idx ) const
{
    return idx<1 ? spanvec0_ : spanvec1_;
}


void TextureRectangle::setDisplayTransformation( const mVisTrans* tr )
{
    if ( tr == displaytrans_.ptr() )
	return;

    const Coord3 center = getCenter();
    const Coord3 width = getWidth();

    displaytrans_ = tr;

    setCenter( center );
    setWidth( width );
    setRotation( spanvec0_, spanvec1_ );
}


const mVisTrans* TextureRectangle::getDisplayTransformation() const
{
    return displaytrans_.ptr();
}


} // namespace visBase
