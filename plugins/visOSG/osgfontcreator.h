#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "fontdata.h"

namespace osgText { class Font; }


namespace visBase
{

mExpClass(visOSG) OsgFontCreator
{
public:
    virtual			~OsgFontCreator()			{}
    static osgText::Font*	create(const FontData&);
protected:
    static void			setCreator(OsgFontCreator*);
    virtual osgText::Font*	createFont(const FontData&)		= 0;
};

} // namespace visBase
