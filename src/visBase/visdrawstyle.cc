/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visdrawstyle.h"

#include "stringview.h"
#include "visbackend.h"

mImplFactory1Param( visBase::DrawStyle, const char*,
		    visBase::DrawStyle::factory )

namespace visBase
{

RefMan<DrawStyle> DrawStyle::create( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    return factory().create( backendkey, backendkey );
}


DrawStyle::DrawStyle( const char* backendkey )
    : backendkey_(backendkey)
{
}


DrawStyle::~DrawStyle()
{
}


const char* DrawStyle::backendKey() const
{
    return backendkey_.buf();
}


void DrawStyle::setDrawStyle( Style )
{
    pErrMsg( "Set drawstyle" );
}


DrawStyle::Style DrawStyle::getDrawStyle() const
{
    pErrMsg( "Implement" );
    return Filled;
}


void DrawStyle::setPointSize( float nsz )
{
    pointsize_ = nsz;
    updatePointSize();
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
