/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 Shows a visBase::Scene made through the backend factory in an OSG window,
 without uiOSG or visSurvey. The scene, camera, transformation, light and
 event catcher are the converted visBase classes. The box is a
 visBase::VisualObjectImpl with a visBase::Material; its shape is plain OSG
 geometry under a visBase::Transformation child.

 Keys:	B	box on/off
	T	box transparency 0 / 0.5
	L	directional light of the scene on/off
	H	camera headlight bright/dim
	Esc	quit
 Mouse:	drag to rotate (trackball), clicks are printed.

-*/

#include "prog.h"

#include "applicationdata.h"
#include "callback.h"
#include "keyenum.h"
#include "moddepmgr.h"
#include "osgnodebundle.h"
#include "thread.h"
#include "visbackend.h"
#include "viscamera.h"
#include "visevent.h"
#include "vislight.h"
#include "vismaterial.h"
#include "visobject.h"
#include "visscene.h"
#include "vistransform.h"

#include <osg/Geode>
#include <osg/ShapeDrawable>
#include <osgGA/TrackballManipulator>
#include <osgViewer/CompositeViewer>
#include <osgViewer/View>


namespace
{

class BoxVisual : public visBase::VisualObjectImpl
{
public:
    BoxVisual( const char* key, visBase::Transformation& shape )
	: visBase::VisualObjectImpl(key,false)
    {
	addChild( &shape );
	getMaterial()->setColor( OD::Color(230,150,50) );
    }
};


class SceneKeys : public CallBacker
{
public:
    SceneKeys( visBase::Scene& scene, visBase::VisualObjectImpl& box )
	: scene_(scene)
	, box_(box)
    {
	mAttachCB( scene_.eventCatcher().eventhappened,
		   SceneKeys::eventCB );
    }

    ~SceneKeys()
    {
	detachAllNotifiers();
    }

private:

    void		eventCB( CallBacker* cb )
    {
	mCBCapsuleUnpack(const visBase::EventInfo&,info,cb);
	if ( info.type == visBase::MouseClick && !info.pressed )
	{
	    od_cout() << "Click at " << info.mousepos.toString()
		      << od_endl;
	    return;
	}

	if ( info.type != visBase::Keyboard || !info.pressed )
	    return;

	const int key = int( info.key_ );
	if ( key==OD::KB_B || key=='b' )
	    toggleBox();
	else if ( key==OD::KB_L || key=='l' )
	    toggleLight();
	else if ( key==OD::KB_H || key=='h' )
	    toggleHeadlight();
	else if ( key==OD::KB_T || key=='t' )
	    toggleTransparency();
    }

    void		toggleTransparency()
    {
	visBase::Material* mat = box_.getMaterial();
	const float transp = mat->getTransparency() > 0.f ? 0.f : 0.5f;
	mat->setTransparency( transp );
	od_cout() << "Box transparency " << transp << od_endl;
    }

    void		toggleBox()
    {
	box_.turnOn( !box_.isOn() );
	od_cout() << "Box " << (box_.isOn() ? "on" : "off")
		  << od_endl;
    }

    void		toggleLight()
    {
	visBase::Light* light = scene_.getDirectionalLight();
	if ( !light )
	    return;

	lighton_ = !lighton_;
	light->turnOn( lighton_ );
	od_cout() << "Directional light "
		  << (lighton_ ? "on" : "off") << od_endl;
    }

    void		toggleHeadlight()
    {
	const bool dim = scene_.getCameraLightIntensity() > 0.5f;
	scene_.setCameraLightIntensity( dim ? 0.2f : 1.f );
	od_cout() << "Headlight " << (dim ? "dim" : "bright")
		  << od_endl;
    }

    visBase::Scene&		scene_;
    visBase::VisualObjectImpl&	box_;
    bool			lighton_ = false;
};


osg::Node* makeBox()
{
    auto* shape = new osg::ShapeDrawable(
			new osg::Box(osg::Vec3(0.f,0.f,0.f),1.f,1.f,0.5f) );
    auto* geode = new osg::Geode;
    geode->addDrawable( shape );
    return geode;
}

} // namespace


int mProgMainFnName( int argc, char** argv )
{
    mInitProg( OD::RunCtxt::StandAloneCtxt )
    SetProgramArgs( argc, argv, false );

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Scene> scene = visBase::Scene::create( key );
    RefMan<visBase::Camera> camera = visBase::Camera::create( key );
    RefMan<visBase::Transformation> boxtrans =
				visBase::Transformation::create( key );
    if ( !scene || !camera || !boxtrans )
    {
	od_cout() << "The OSG backend could not make the scene objects"
		  << od_endl;
	return 1;
    }

    scene->setCamera( camera.ptr() );
    scene->setBackgroundColor( OD::Color(40,45,60) );

    // The box: a visual object with a material; its shape is plain OSG
    // geometry under a visBase::Transformation
    boxtrans->setRotation( Coord3(1.,1.,0.), M_PI/6. );
    boxtrans->setTranslation( Coord3(0.5,0.,0.) );
    osg::Node* transnode = visBase::OSGNodeBundle::node( *boxtrans, true );
    if ( !transnode || !transnode->asGroup() )
	return 1;

    transnode->asGroup()->addChild( makeBox() );
    RefMan<BoxVisual> box = new BoxVisual( key, *boxtrans );
    scene->addObject( box.ptr() );

    if ( visBase::Light* light = scene->getDirectionalLight() )
	light->setDirection( 1.f, -1.f, -1.f );

    auto* osgcamera = dCast(osg::Camera*,
			    visBase::OSGNodeBundle::node(*camera,true));
    if ( !osgcamera )
	return 1;

    // The 3D viewer's own manipulator sets the projection; the plain OSG
    // trackball doesn't, and a new osg::Camera has none (identity)
    osgcamera->setProjectionMatrixAsPerspective( 30., 900./650., 1., 1000. );
    osgcamera->setProjectionResizePolicy( osg::Camera::HORIZONTAL );

    osg::ref_ptr<osgViewer::CompositeViewer> viewer =
					new osgViewer::CompositeViewer;
    osg::ref_ptr<osgViewer::View> view = new osgViewer::View;
    view->setCamera( osgcamera );
    view->setUpViewInWindow( 100, 100, 900, 650 );
    view->setSceneData( visBase::OSGNodeBundle::node(*scene) );
    view->setCameraManipulator( new osgGA::TrackballManipulator );
    viewer->addView( view.get() );
    visBase::OSGNodeBundle::setCommonViewer( viewer.get() );

    SceneKeys keys( *scene, *box );
    od_cout() << "B: box on/off, T: transparency, L: directional light, "
		 "H: headlight, Esc: quit" << od_endl;

    const int ret = viewer->run();

    visBase::OSGNodeBundle::setCommonViewer( nullptr );
    return ret;
}
