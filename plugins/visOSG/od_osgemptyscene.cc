/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 Shows a visBase::Scene made through the backend factory in an OSG window,
 without uiOSG or visSurvey. The scene, camera, transformation, light and
 event catcher are the converted visBase classes. The box is a
 visBase::VisualObjectImpl with a visBase::Material; its shape is a
 visBase::TriangleStripSet with automatic normals and the box edges are a
 visBase::PolyLine3D, both under a visBase::Transformation child. The shape
 inherits the box's material.

 Keys:	B	box on/off
	E	box edges on/off
	T	box transparency 0 / 0.5
	L	directional light of the scene on/off
	H	camera headlight bright/dim
	Esc	quit
 Mouse:	drag to rotate (trackball), clicks are printed.

-*/

#include "prog.h"

#include "applicationdata.h"
#include "callback.h"
#include "indexedshape.h"
#include "keyenum.h"
#include "moddepmgr.h"
#include "osgnodebundle.h"
#include "thread.h"
#include "visbackend.h"
#include "viscamera.h"
#include "viscoord.h"
#include "visevent.h"
#include "vislight.h"
#include "vismaterial.h"
#include "visobject.h"
#include "vispolyline.h"
#include "visscene.h"
#include "vistransform.h"
#include "vistristripset.h"

#include <osg/Camera>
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
    SceneKeys( visBase::Scene& scene, visBase::VisualObjectImpl& box,
	       visBase::VisualObject& edges )
	: scene_(scene)
	, box_(box)
	, edges_(edges)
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
	else if ( key==OD::KB_E || key=='e' )
	    toggleEdges();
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

    void		toggleEdges()
    {
	edges_.turnOn( !edges_.isOn() );
	od_cout() << "Edges " << (edges_.isOn() ? "on" : "off")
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
    visBase::VisualObject&	edges_;
    bool			lighton_ = false;
};


// Survey-like units: osgGeo's tube radius is the line width in scene units
// plus that many pixels, so a box of one unit would vanish in its edges
const double cBoxHalfSize[] = { 50., 50., 25. };


// One strip of two triangles per face, with its own four vertices so that
// the automatic normals are the face normals
RefMan<visBase::TriangleStripSet> makeBox( const char* key )
{
    RefMan<visBase::TriangleStripSet> box =
				visBase::TriangleStripSet::create( key );
    if ( !box )
	return box;

    box->useAutoNormalComputation( true );
    const double corners[4][2] = { {-1.,-1.}, {1.,-1.}, {1.,1.}, {-1.,1.} };
    TypeSet<int> stripidxs;
    visBase::Coordinates* coords = box->getCoordinates();
    for ( int axis=0; axis<3; axis++ )
    {
	const int udim = (axis+1) % 3;
	const int vdim = (axis+2) % 3;
	for ( int sign=-1; sign<=1; sign+=2 )
	{
	    const int firstidx = coords->size();
	    for ( int idx=0; idx<4; idx++ )
	    {
		// Counterclockwise seen from outside
		const int cidx = sign>0 ? idx : 3-idx;
		double pos[3];
		pos[axis] = sign * cBoxHalfSize[axis];
		pos[udim] = corners[cidx][0] * cBoxHalfSize[udim];
		pos[vdim] = corners[cidx][1] * cBoxHalfSize[vdim];
		coords->addPos( Coord3(pos[0],pos[1],pos[2]) );
	    }

	    RefMan<Geometry::IndexedPrimitiveSet> strip =
				Geometry::IndexedPrimitiveSet::create( false );
	    strip->append( firstidx );
	    strip->append( firstidx+1 );
	    strip->append( firstidx+3 );
	    strip->append( firstidx+2 );
	    box->addPrimitiveSet( strip.ptr() );
	}
    }

    box->dirtyCoordinates();
    return box;
}


// The twelve edges of the box, each one a polyline of two corners
RefMan<visBase::PolyLine3D> makeEdges( const char* key )
{
    RefMan<visBase::PolyLine3D> edges = visBase::PolyLine3D::create( key );
    if ( !edges )
	return edges;

    RefMan<visBase::Material> material = visBase::Material::create( key );
    material->setColor( OD::Color(20,20,30) );
    edges->setMaterial( material.ptr() );
    edges->setLineStyle( OD::LineStyle(OD::LineStyle::Solid,3) );

    visBase::Coordinates* coords = edges->getCoordinates();
    for ( int idx=0; idx<8; idx++ )
    {
	coords->addPos( Coord3( (idx&1 ? 1. : -1.) * cBoxHalfSize[0],
				(idx&2 ? 1. : -1.) * cBoxHalfSize[1],
				(idx&4 ? 1. : -1.) * cBoxHalfSize[2] ) );
    }

    for ( int idx=0; idx<8; idx++ )
    {
	for ( int bit=1; bit<8; bit*=2 )
	{
	    if ( idx & bit )
		continue;

	    RefMan<Geometry::IndexedPrimitiveSet> edge =
				Geometry::IndexedPrimitiveSet::create( false );
	    edge->append( idx );
	    edge->append( idx | bit );
	    edges->addPrimitiveSet( edge.ptr() );
	}
    }

    return edges;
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
    scene->setBackgroundColor( OD::Color(95,105,125) );

    // The box: a visual object with a material; its shape and edges are
    // visBase shapes under a visBase::Transformation
    boxtrans->setRotation( Coord3(1.,1.,0.), M_PI/6. );
    boxtrans->setTranslation( Coord3(50.,0.,0.) );
    RefMan<visBase::TriangleStripSet> boxshape = makeBox( key );
    RefMan<visBase::PolyLine3D> boxedges = makeEdges( key );
    if ( !boxshape || !boxedges )
    {
	od_cout() << "The OSG backend could not make the box shapes"
		  << od_endl;
	return 1;
    }

    boxtrans->addObject( boxshape.ptr() );
    boxtrans->addObject( boxedges.ptr() );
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
    // A fixed start view: the home position computed from the scene bound
    // puts the camera inside the box
    osg::ref_ptr<osgGA::TrackballManipulator> manip =
					new osgGA::TrackballManipulator;
    manip->setAutoComputeHomePosition( false );
    manip->setHomePosition( osg::Vec3d(50.,-400.,200.), osg::Vec3d(50.,0.,0.),
			    osg::Vec3d(0.,0.,1.) );
    view->setCameraManipulator( manip.get() );
    viewer->addView( view.get() );
    visBase::OSGNodeBundle::setCommonViewer( viewer.get() );

    SceneKeys keys( *scene, *box, *boxedges );
    od_cout() << "B: box on/off, E: edges on/off, T: transparency, "
		 "L: directional light, "
		 "H: headlight, Esc: quit" << od_endl;

    const int ret = viewer->run();

    visBase::OSGNodeBundle::setCommonViewer( nullptr );
    return ret;
}
