/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vislight.h"
#include "iopar.h"
#include "keystrs.h"
#include "osgdataobject.h"
#include "osgnodestate.h"
#include "visbackend.h"
#include "visosg.h"
#include <osg/Light>
#include <osg/StateSet>
#include <osgViewer/CompositeViewer>

namespace visBase
{
#define mSetGet( var, key ) \
void Light::set##key(float n) \
{ \
    var = n; \
    updateLights(); \
} \
 \
\
float Light::get##key() const \
{ return var; }
class OSGLight : public Light
		, public OSGNodeState
{
public:
			OSGLight()
			    : Light()
			    , OSGNodeState()
			{
			    light_ = addAttribute( new osg::Light );
			    refOsgPtr( light_ );
			    initLight();
			}

protected:
    void		applyAttribute( osg::StateSet* ns,
					osg::StateAttribute* attr ) override
			{
			    ns->setAttributeAndModes( attr,
						      osg::StateAttribute::ON );
			}
};


RefMan<Light> Light::create( const char* )
{
    return new OSGLight;
}


Light::~Light()
{
    unRefOsgPtr( light_ );
}


void Light::attach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,dataobj,obj)
    mDynamicCastGet(OSGNodeState*,ns,this)
    if ( dataobj && ns )
	dataobj->addNodeState( ns );
}


void Light::detach( DataObject* obj )
{
    mDynamicCastGet(OSGDataObject*,dataobj,obj)
    mDynamicCastGet(OSGNodeState*,ns,this)
    if ( dataobj && ns )
	dataobj->removeNodeState( ns );
}


void Light::initLight()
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


void Light::setLightNum( int num )
{
    light_->setLightNum( num );
}


int Light::getLightNum() const
{
    return light_->getLightNum();
}

mSetGet( ambient_, Ambient )
mSetGet( diffuse_, Diffuse )


void Light::updateLights()
{
    float newlight = ison_ ? ambient_ : 0;
    light_->setAmbient( osg::Vec4( newlight,newlight,newlight,1.0f ) );

    newlight = ison_ ? diffuse_ : 0;
    light_->setDiffuse( osg::Vec4( newlight,newlight,newlight,1.0f ) );
    osgViewer::CompositeViewer* viewer = OSGDataObject::getCommonViewer();
    if ( viewer && viewer->getNumViews() )
	viewer->getView(0)->requestRedraw();
}


void Light::setDirection( float x, float y, float z )
{
    osg::Vec3 dir( x, y, z );
    dir.normalize();
    light_->setPosition( osg::Vec4( dir, 0.0 ) );
}


float Light::direction( int dim ) const
{
    const osg::Vec4 dir = light_->getPosition();
    return dir[dim];
}


} // namespace visBase
