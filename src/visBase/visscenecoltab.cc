/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visscenecoltab.h"
#include "coltabindex.h"
#include "coltabmapper.h"
#include "coltabsequence.h"
#include "fontdata.h"
#include "vistext.h"

namespace visBase
{
void SceneColTab::setPixelDensity( float dpi )
{
    if ( dpi==pixeldensity_ )
	return;

    VisualObjectImpl::setPixelDensity( dpi );

    pixeldensity_ = dpi;

    FontData fd;
    fd.setPointSize( fontsize_ );

    setAnnotFont( fd );
}


void SceneColTab::setColTabSequence( const ColTab::Sequence& ctseq )
{
    if ( sequence_==ctseq )
	return;

    sequence_ = ctseq;
    updateSequence();
}


void SceneColTab::setWindowSize( int winx, int winy )
{
    winx_ = winx;
    winy_ = winy;
    setPos( getPos() );
}


void SceneColTab::setPos( Pos pos )
{
    pos_ = pos;
    if ( pos_ == Left )
    {
	setOrientation( false );
	setPos( 10, winy_/2 - width_/2 );
    }
    else if ( pos_ == Right )
    {
	setOrientation( false );
	setPos( winx_-(height_*1.5+getMinLabelWidth()), winy_/2 - width_/2 );
    }
    else if ( pos_ == Top )
    {
	setOrientation( true );
	setPos( winx_/2 - width_/2, winy_ - (height_+35) );
    }
    else if ( pos_ == Bottom )
    {
	setOrientation( true );
	setPos( winx_/2 - width_/2, 10 );
    }

    requestSingleRedraw();
}


Geom::Size2D<int> SceneColTab::getSize() const
{
    Geom::Size2D<int> sz;
    sz.setWidth( horizontal_ ? width_ : height_ );
    sz.setHeight( horizontal_ ? height_ : width_ );
    return sz;
}


void SceneColTab::getSizeLimits( bool horizontal, Interval<int>& width,
				 Interval<int>& height ) const
{
    if ( horizontal )
    {
	width.set( ColorBarBounds::minHorWidth(),
		   ColorBarBounds::maxHorWidth() );
	height.set( ColorBarBounds::minHorHeight(),
		    ColorBarBounds::maxHorHeight() );
    }
    else
    {
	width.set( ColorBarBounds::minVertWidth(),
		   ColorBarBounds::maxVertWidth() );
	height.set( ColorBarBounds::minVertHeight(),
		    ColorBarBounds::maxVertHeight() );
    }
}


void SceneColTab::setColTabMapperSetup( const ColTab::MapperSetup& ms )
{
    const Interval<float> rg = ms.range_;
    if ( rg.isUdf() || (rg==rg_ && flipseq_==ms.flipseq_) )
	return;

    rg_ = rg;
    flipseq_ = ms.flipseq_;

    updateSequence();
}


bool SceneColTab::turnOn( bool yn )
{
    const bool res = VisualObjectImpl::turnOn( yn );
    updateSequence();
    return res;
}


bool SceneColTab::isOn() const
{
    return VisualObjectImpl::isOn();
}


} // namespace visBase
