/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgcamera.h"
#include "osgdatagroup.h"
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
#include <osg/View>


namespace visBase
{

OSGScene::OSGScene()
    : DataObject(sKeyOSGBackend())
    , DataObjectGroup(sKeyOSGBackend())
    , Scene(sKeyOSGBackend())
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
    OSGNodeBundle::setChildGroup( *this, innergroup.get() );
    auto* osgoffset = dCast(OSGPolygonOffset*,polygonoffset_.ptr());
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
    if ( !getCamera() ) return;
    osg::Light* headlight = OSGCamera::osgCamera(getCamera())->getView()->getLight();
    headlight->setDiffuse( osg::Vec4( value, value, value, 1.0 ) );
    requestSingleRedraw();
}


float OSGScene::getCameraLightIntensity() const
{
    if ( !getCamera() ) return 1.0f;
    const osg::Light* headlight =
	OSGCamera::osgCamera(getCamera())->getView()->getLight();
    const osg::Vec4 diffuse = headlight->getDiffuse();
    return diffuse[0];
}


void OSGScene::setCameraAmbientLight( float value )
{
    if ( !getCamera() )
	return;

    osg::Light* headlight = OSGCamera::osgCamera(getCamera())->getView()->getLight();
    headlight->setAmbient( osg::Vec4( value, value, value, 1.0 ) );
    requestSingleRedraw();
}


float OSGScene::getCameraAmbientLight() const
{
    if ( !getCamera() ) return 1.0f;
    const osg::Light* headlight =
	OSGCamera::osgCamera(getCamera())->getView()->getLight();
    const osg::Vec4 ambient = headlight->getAmbient();
    return ambient[0];
}

} // namespace visBase
