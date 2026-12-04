/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osglight.h"
#include "osgdataobject.h"
#include "visosg.h"
#include <osg/Light>
#include <osg/StateSet>
#include <osgViewer/CompositeViewer>

namespace visBase
{

OSGLight::OSGLight( const char* backendkey )
    : Light(backendkey)
    , OSGNodeState()
{
    light_ = addAttribute( new osg::Light );
    refOsgPtr( light_ );
    initLight();
}


OSGLight::~OSGLight()
{
    unRefOsgPtr( light_ );
}


void OSGLight::applyAttribute( osg::StateSet* ns, osg::StateAttribute* attr )
{
    ns->setAttributeAndModes( attr, osg::StateAttribute::ON );
}


void OSGLight::attach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,osgobj,obj)
    if ( osgobj )
	osgobj->addNodeState( this );
}


void OSGLight::detach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,osgobj,obj)
    if ( osgobj )
	osgobj->removeNodeState( this );
}


void OSGLight::initLight()
{
    if ( !light_ )
	return;

    light_->setSpotExponent( 0.0f );
    light_->setSpotCutoff( 180.0f );
    light_->setConstantAttenuation( 1.0f );
    light_->setLinearAttenuation( 0.0f );
    light_->setQuadraticAttenuation( 0.0f );
    updateLights();
}


void OSGLight::setLightNum( int num )
{
    light_->setLightNum( num );
}


int OSGLight::getLightNum() const
{
    return light_->getLightNum();
}


void OSGLight::updateLights()
{
    float newlight = ison_ ? ambient_ : 0;
    light_->setAmbient( osg::Vec4( newlight,newlight,newlight,1.0f ) );

    newlight = ison_ ? diffuse_ : 0;
    light_->setDiffuse( osg::Vec4( newlight,newlight,newlight,1.0f ) );
    osgViewer::CompositeViewer* viewer = OSGDataObject::getCommonViewer();
    if ( viewer && viewer->getNumViews() )
	viewer->getView(0)->requestRedraw();
}


void OSGLight::setDirection( float x, float y, float z )
{
    osg::Vec3 dir( x, y, z );
    dir.normalize();
    light_->setPosition( osg::Vec4( dir, 0.0 ) );
}


float OSGLight::direction( int dim ) const
{
    const osg::Vec4 dir = light_->getPosition();
    return dir[dim];
}


} // namespace visBase
