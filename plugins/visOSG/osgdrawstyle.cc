/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visdrawstyle.h"
#include "iopar.h"
#include "osgdataobject.h"
#include "osgnodestate.h"
#include "visbackend.h"
#include <osg/StateSet>
#include <osg/LineStipple>
#include <osg/Point>
#include <osg/LineWidth>

namespace visBase
{
class OSGDrawStyle : public DrawStyle
		   , public OSGNodeState
{
public:
			OSGDrawStyle()
			    : DrawStyle()
			    , OSGNodeState()
			{}
};


RefMan<DrawStyle> DrawStyle::create( const char* )
{
    return new OSGDrawStyle;
}


void DrawStyle::attach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,dataobj,obj)
    mDynamicCastGet(OSGNodeState*,ns,this)
    if ( dataobj && ns )
	dataobj->addNodeState( ns );
}


void DrawStyle::detach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,dataobj,obj)
    mDynamicCastGet(OSGNodeState*,ns,this)
    if ( dataobj && ns )
	dataobj->removeNodeState( ns );
}


void DrawStyle::setPointSize( float nsz )
{
    if ( !pointsizeattrib_ )
	pointsizeattrib_ = addAttribute( new osg::Point );

    pointsize_ = nsz;

    pointsizeattrib_->setSize(
		nsz * pixeldensity_ / DataObject::getDefaultPixelDensity());
}


void DrawStyle::updateLineStyle()
{
    if ( linestyle_.width_ == 0 )
    {
	if ( linestippleattrib_ )
	    removeAttribute( linestippleattrib_ );
	if ( linewidthattrib_ )
	    removeAttribute( linewidthattrib_ );
	linestippleattrib_ = 0;
	linewidthattrib_ = 0;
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

    if ( linestyle_.type_==OD::LineStyle::None )      pattern = 0;
    else if ( linestyle_.type_==OD::LineStyle::Solid )pattern = 0xFFFF;
    else if ( linestyle_.type_==OD::LineStyle::Dash ) pattern = 0xF0F0;
    else if ( linestyle_.type_==OD::LineStyle::Dot )  pattern = 0xAAAA;
    else if ( linestyle_.type_==OD::LineStyle::DashDot ) pattern = 0xF6F6;
    else pattern = 0xEAEA;

    linestippleattrib_->setPattern( pattern );
}


void DrawStyle::setPixelDensity( float dpi )
{
    if ( dpi == pixeldensity_ )
	return;

    pixeldensity_ = dpi;
    updateLineStyle();

    if ( pointsizeattrib_ )
	setPointSize( getPointSize() );
}

} // namespace visBase
