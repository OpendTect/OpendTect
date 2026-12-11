/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgaxes.h"

#include "fontdata.h"
#include "osgcamera.h"
#include "osgfontcreator.h"
#include "osgnodebundle.h"
#include "visaxes.h"
#include "visbackend.h"

#include <osg/Vec2>
#include <osg/Vec4>


namespace visBase
{

void OSGAxesPart::initClass()
{
    AxesPart::factory().addCreator( createPart, sKeyOSGBackend() );
}


AxesPart* OSGAxesPart::createPart( Axes& axes )
{
    return new OSGAxesPart( axes );
}


OSGAxesPart::OSGAxesPart( Axes& owner )
    : AxesPart(owner)
    , node_(new osgGeo::AxesNode)
{
    OSGNodeBundle::setNode( owner_, node_ );
}


OSGAxesPart::~OSGAxesPart()
{
}


float OSGAxesPart::getRadius() const
{
    return node_ ? node_->getRadius() : 0.f;
}


void OSGAxesPart::setRadius( float rad )
{
    if ( node_ )
	node_->setRadius( rad );
}


float OSGAxesPart::getLength() const
{
    return node_ ? node_->getLength() : 0.f;
}


void OSGAxesPart::setLength( float len )
{
    if ( node_ )
	node_->setLength( len );
}


void OSGAxesPart::setPosition( float x, float y )
{
    if ( node_ )
	node_->setPosition( osg::Vec2(x,y) );
}


void OSGAxesPart::setSize( float rad, float len )
{
    if ( node_ )
	node_->setSize( osg::Vec2(rad,len) );
}


void OSGAxesPart::setAnnotationColor( const OD::Color& annotcolor )
{
    if ( !node_ )
	return;

#define mColTof(c) float( c/255.0f )

    osg::Vec4 anncol( mColTof(annotcolor.r()),
		      mColTof(annotcolor.g()),
		      mColTof(annotcolor.b()), 1.0f );
    node_->setAnnotationColor( anncol );
}


void OSGAxesPart::setAnnotationTextSize( float scaled )
{
    if ( node_ )
	node_->setAnnotationTextSize( scaled );
}


void OSGAxesPart::setAnnotationFont( const FontData& fd )
{
    if ( !node_ )
	return;

    osgText::Font* newfont = OsgFontCreator::create( fd );
    node_->setAnnotationFont( newfont );
}


void OSGAxesPart::setPrimaryCamera( Camera* camera )
{
    if ( node_ )
	node_->setPrimaryCamera( OSGCamera::osgCamera(camera) );
}

} // namespace visBase
