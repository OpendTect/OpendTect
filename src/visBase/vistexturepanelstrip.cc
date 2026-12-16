/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturepanelstrip.h"
#include "vistexturechannels.h"

mCreateBackendFactoryEntry( visBase::TexturePanelStrip );

namespace visBase
{
TexturePanelStrip::TexturePanelStrip( const char* backendkey )
    : VisualObjectImpl( backendkey, false )
    , pathcoords_(new TypeSet<Coord>)
    , pathtexoffsets_(new TypeSet<float>)
{}


TexturePanelStrip::~TexturePanelStrip()
{}


void TexturePanelStrip::setTextureChannels( TextureChannels* channels )
{
    channels_ = channels;
    attachTexture();
}


TextureChannels* TexturePanelStrip::getTextureChannels()
{
    return channels_.ptr();
}


void TexturePanelStrip::setPath( const TypeSet<Coord>& coords )
{
    *pathcoords_ = coords;
    updatePath();
}


const TypeSet<Coord>& TexturePanelStrip::getPath() const
{ return *pathcoords_; }


void TexturePanelStrip::setPath2TextureMapping( const TypeSet<float>& offsets )
{
    *pathtexoffsets_ = offsets;
    updatePath2TextureMapping();
}


const TypeSet<float>& TexturePanelStrip::getPath2TextureMapping() const
{ return *pathtexoffsets_; }


void TexturePanelStrip::setDisplayTransformation( const mVisTrans* tr )
{
    Coord3 dummy( 0.0, 0.0, 1.0 );
    mVisTrans::transformDir( displaytrans_.ptr(), dummy );
    if ( fabs(dummy.normalize().z_) < 1.0 )
    {
	pErrMsg( "Display transformation violates assumed orthogonality "
		 "between xy and z." );
    }

    Interval<float> zrange = getZRange();
    displaytrans_ = tr;
    setZRange( zrange );
    updatePath();
}


const mVisTrans* TexturePanelStrip::getDisplayTransformation() const
{
    return displaytrans_.ptr();
}


} // namespace visBase
