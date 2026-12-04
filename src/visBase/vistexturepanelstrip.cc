/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistexturepanelstrip.h"
#include "odversion.h"
#include "vistexturechannels.h"

namespace visBase
{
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
