/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgfontcreator.h"

#include "ptrman.h"

#include <osgText/Font>


namespace visBase
{

PtrMan<OsgFontCreator> creator;


osgText::Font* OsgFontCreator::create( const FontData& fd )
{
    return creator ? creator->createFont(fd) : nullptr;
}


void OsgFontCreator::setCreator( OsgFontCreator* cr )
{
    creator = cr;
}

} // namespace visBase
