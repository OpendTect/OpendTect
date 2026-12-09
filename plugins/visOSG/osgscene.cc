/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgcamera.h"
#include "osgscene.h"
#include "osgnodebundle.h"
#include "osgpolygonoffset.h"
#include "visscene.h"

#include "visbackend.h"
#include "visosg.h"

#include "viscamera.h"
#include "visevent.h"
#include "vislight.h"
#include "vispolygonoffset.h"

#include <osg/Group>
#include <osg/Camera>
#include <osg/Light>


namespace visBase
{

OSGScene::OSGScene()
    : Scene(sKeyOSGBackend())
{
    osg::ref_ptr<osg::Group> innergroup = new osg::Group;
    OSGNodeBundle::setNode( *this, innergroup.get() );

    // On main, Scene's constructor did addNodeState( light_ )
    if ( Light* light = getDirectionalLight() )
	light->attach( this );

    osgsceneroot_ = new osg::Group;
    if ( osg::Node* curnode = OSGNodeBundle::node(*this) )
	osgsceneroot_->addChild( curnode );

    osg::Node* eventnode = events_ ? OSGNodeBundle::node( *events_ ) : nullptr;
    if ( eventnode )
	osgsceneroot_->addChild( eventnode );

    refOsgPtr( osgsceneroot_ );
    OSGNodeBundle::setNode( *this, osgsceneroot_ );
    OSGNodeBundleGroup::setChildGroup( *this, innergroup.get() );
    auto* osgoffset = dCast(OSGPolygonOffset*,getPolygonOffset());
    if ( osgoffset )
	osgoffset->attachStateSet(
				osgsceneroot_->getOrCreateStateSet() );
}


OSGScene::~OSGScene()
{
    unRefOsgPtr( osgsceneroot_ );
}


void OSGScene::setCameraLightIntensity( float value )
{
    osg::Light* light = OSGCamera::headlight( getCamera() );
    if ( !light )
	return;

    light->setDiffuse( osg::Vec4(value,value,value,1.0f) );
    requestSingleRedraw();
}


float OSGScene::getCameraLightIntensity() const
{
    const osg::Light* light = OSGCamera::headlight( getCamera() );
    return light ? light->getDiffuse()[0] : 1.0f;
}


void OSGScene::setCameraAmbientLight( float value )
{
    osg::Light* light = OSGCamera::headlight( getCamera() );
    if ( !light )
	return;

    light->setAmbient( osg::Vec4(value,value,value,1.0f) );
    requestSingleRedraw();
}


float OSGScene::getCameraAmbientLight() const
{
    const osg::Light* light = OSGCamera::headlight( getCamera() );
    return light ? light->getAmbient()[0] : 1.0f;
}

} // namespace visBase
