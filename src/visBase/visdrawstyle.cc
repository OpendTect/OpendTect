/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visdrawstyle.h"
#include "iopar.h"
#include "visbackend.h"

namespace visBase
{
DrawStyle::DrawStyle()
    : pixeldensity_(DataObject::getDefaultPixelDensity())
{
}


DrawStyle::~DrawStyle()
{
}


const char* DrawStyle::backendKey() const
{
    return sKeyOSGBackend();
}


void DrawStyle::setDrawStyle( Style s )
{
    pErrMsg( "Set drawstyle");
}


DrawStyle::Style DrawStyle::getDrawStyle() const
{
    pErrMsg("Implement");
    return Filled;
}


float DrawStyle::getPointSize() const
{
    return pointsize_;
}


void DrawStyle::setLineStyle( const OD::LineStyle& nls )
{
    if ( linestyle_ == nls )
	return;

    linestyle_ = nls;
    updateLineStyle();
}


void DrawStyle::setLineWidth( int width )
{
    if ( linestyle_.width_ == width )
	return;

    linestyle_.width_ = width;
    updateLineStyle();
}



} // namespace visBase
