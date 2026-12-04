/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistext.h"
#include "dirlist.h"
#include "iopar.h"
#include "filepath.h"
#include "keystrs.h"
#include "oddirs.h"
#include "separstr.h"
#include "texttranslator.h"
#include "vismaterial.h"

namespace visBase
{

static const wchar_t emptystring[] =  { 0 } ;
void Text::setDisplayTransformation( const mVisTrans* newtrans )
{
    const Coord3 oldpos = getPosition();
    displaytrans_ = newtrans;
    setPosition( oldpos );
}



const Text* Text2::text( int idx ) const
{
    return texts_.validIdx( idx ) ? texts_[idx] : nullptr;
}


Text* Text2::text( int idx )
{
    if ( !idx && !texts_.size() )
	addText();

    return texts_.validIdx( idx ) ? texts_[idx] : nullptr;
}


void Text2::setFontData( const FontData& fd )
{
    for ( int idx=0; idx<texts_.size(); idx++ )
	texts_[idx]->setFontData( fd, pixeldensity_ );
}


void Text2::setDisplayTransformation( const mVisTrans* newtr )
{
    displaytransform_ = newtr;
    for ( int idx=0; idx<texts_.size(); idx++ )
	texts_[idx]->setDisplayTransformation( newtr );
}


void Text2::setPixelDensity( float dpi )
{
    if ( mIsEqual(pixeldensity_,dpi,0.1f) )
	return;

    pixeldensity_ = dpi;

    for ( int idx=0; idx<texts_.size(); idx++ )
	texts_[idx]->updateFontSize( pixeldensity_ );
}


void Text2::translationChangeCB(CallBacker *)
{
    for ( int idx=0; idx<texts_.size(); idx++ )
        texts_[idx]->setText( texts_[idx]->getText() );
}


} // namespace visBase
