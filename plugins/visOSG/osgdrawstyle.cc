/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdrawstyle.h"

#include "osgdataobject.h"
#include "visdata.h"

#include <osg/LineStipple>
#include <osg/LineWidth>
#include <osg/Point>

namespace visBase
{

OSGDrawStyle::OSGDrawStyle( const char* backendkey )
    : DrawStyle(backendkey)
    , OSGNodeState()
    , pixeldensity_(DataObject::getDefaultPixelDensity())
{
}


OSGDrawStyle::~OSGDrawStyle()
{
}


void OSGDrawStyle::attach( DataObject* obj )
{
    auto* osgobj = dCast(OSGDataObject*,obj);
    if ( osgobj )
	osgobj->addNodeState( this );
}


void OSGDrawStyle::detach( DataObject* obj )
{
    auto* osgobj = dCast(OSGDataObject*,obj);
    if ( osgobj )
	osgobj->removeNodeState( this );
}


void OSGDrawStyle::updatePointSize()
{
    if ( !pointsizeattrib_ )
	pointsizeattrib_ = addAttribute( new osg::Point );

    pointsizeattrib_->setSize(
	pointsize_ * pixeldensity_ / DataObject::getDefaultPixelDensity() );
}


void OSGDrawStyle::updateLineStyle()
{
    if ( linestyle_.width_ == 0 )
    {
	if ( linestippleattrib_ )
	    removeAttribute( linestippleattrib_ );
	if ( linewidthattrib_ )
	    removeAttribute( linewidthattrib_ );

	linestippleattrib_ = nullptr;
	linewidthattrib_ = nullptr;
	return;
    }

    if ( !linestippleattrib_ )
	linestippleattrib_ = addAttribute( new osg::LineStipple );
    if ( !linewidthattrib_ )
	linewidthattrib_ = addAttribute( new osg::LineWidth );

    const float widthfactor =
	pixeldensity_ / DataObject::getDefaultPixelDensity();
    linewidthattrib_->setWidth( linestyle_.width_ * widthfactor );

    unsigned short pattern;
    if ( linestyle_.type_==OD::LineStyle::None )	 pattern = 0;
    else if ( linestyle_.type_==OD::LineStyle::Solid )	 pattern = 0xFFFF;
    else if ( linestyle_.type_==OD::LineStyle::Dash )	 pattern = 0xF0F0;
    else if ( linestyle_.type_==OD::LineStyle::Dot )	 pattern = 0xAAAA;
    else if ( linestyle_.type_==OD::LineStyle::DashDot ) pattern = 0xF6F6;
    else pattern = 0xEAEA;

    linestippleattrib_->setPattern( pattern );
}


void OSGDrawStyle::setPixelDensity( float dpi )
{
    if ( dpi == pixeldensity_ )
	return;

    pixeldensity_ = dpi;
    updateLineStyle();
    if ( pointsizeattrib_ )
	updatePointSize();
}

} // namespace visBase
