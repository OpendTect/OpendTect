/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 Classes are created through the backend factory. No viewer, no GPU, no
 survey. Scene, Camera, Transformation, Light, PolygonOffset and
 EventCatcher always run: the scene constructor creates the last three,
 so they are part of this set.

 The macros below stay at 0 until that set creates, carries the backend
 key, and can be put in a scene. The calls are not compiled until then.

-*/

#include "testprog.h"

#include "visannot.h"
#include "visaxes.h"
#include "visbackend.h"
#include "visboxdragger.h"
#include "viscamera.h"
#include "visdata.h"
#include "visdepthtabplanedragger.h"
#include "visdragger.h"
#include "visdrawstyle.h"
#include "visevent.h"
#include "visgeomindexedshape.h"
#include "vishorizonsection.h"
#include "visimagerect.h"
#include "vislight.h"
#include "vislines.h"
#include "vismarkerset.h"
#include "visnormals.h"
#include "visobject.h"
#include "vispointset.h"
#include "vispolygonoffset.h"
#include "vispolygonselection.h"
#include "vispolyline.h"
#include "visrandomtrackdragger.h"
#include "visscene.h"
#include "visscenecoltab.h"
#include "visshape.h"
#include "vistext.h"
#include "vistexturechannels.h"
#include "vistexturecoords.h"
#include "vistexturepanelstrip.h"
#include "vistexturerect.h"
#include "visthumbwheel.h"
#include "vistopbotimage.h"
#include "vistransform.h"
#include "vistristripset.h"
#include "visvolrenscalarfield.h"
#include "viswell.h"

#include "moddepmgr.h"
#include "thread.h"


// DrawStyle only. Light and PolygonOffset are tested with the scene.
#define mTestVisNodeStates 0

// Arrays. Normals, TextureCoords.
#define mTestVisArrays 0

// One node. Axes, ThumbWheel, Text2, MarkerSet, ImageRect,
// TextureRectangle.
#define mTestVisSimpleNodes 0

// Draggers. Dragger, BoxDragger, RandomTrackDragger,
// DepthTabPlaneDragger.
#define mTestVisDraggers 0

// Textures and images. TextureChannels, TexturePanelStrip,
// TopBotImage, SceneColTab.
#define mTestVisTextures 0

// Larger leaves. Annotation, PolygonSelection, GeomIndexedShape,
// VolumeRenderScalarField, Well, HorizonSection.
#define mTestVisLeaves 0

// Shape family. VertexShape, PolyLine, PolyLine3D, PointSet, Lines,
// TriangleStripSet.
#define mTestVisShapes 0


static bool testBackendLoaded( const char* key )
{
    const BufferString desc( "Backend ", key, " is loaded" );
    mRunStandardTestWithError( visBase::hasBackend(key), desc.buf(),
		"Its plugin library is not in the library folder" );
    return true;
}


static bool testBadKeys()
{
    mRunStandardTest( !visBase::Scene::create(nullptr),
		      "No scene for an empty key" );
    mRunStandardTest( !visBase::Camera::create(""),
		      "No camera for an empty key" );
    mRunStandardTest( !visBase::Transformation::create("NoSuchBackend"),
		      "No transformation for an unknown key" );
    return true;
}


template <class T>
static bool testCreate( const char* key, const char* typenm, RefMan<T>& obj )
{
    obj = T::create( key );
    const BufferString created( key, " ", typenm );
    mRunStandardTest( obj.ptr()!=nullptr, BufferString(created," is created") );
    mRunStandardTestWithError( StringView(obj->backendKey())==key,
		BufferString(created," has its backend key"), obj->backendKey());
    return true;
}


#if mTestVisArrays || mTestVisSimpleNodes || mTestVisDraggers \
 || mTestVisTextures || mTestVisLeaves || mTestVisShapes
// A scene is passed only when the object may be a visual object. One that
// is not is left out of the scene.
template <class T>
static bool testDataObject( const char* key, const char* typenm,
			    visBase::Scene* scene )
{
    RefMan<T> obj;
    if ( !testCreate(key,typenm,obj) )
	return false;

    const BufferString created( key, " ", typenm );
    mRunStandardTestWithError( obj->isOK(),
		BufferString(created," is OK"), obj->errMsg() );

    if ( !scene )
	return true;

    RefMan<visBase::VisualObject> vo =
			dCast(visBase::VisualObject*,obj.ptr());
    if ( !vo )
	return true;

    scene->addObject( vo.ptr() );
    const int idx = scene->getFirstIdx( vo.ptr() );
    mRunStandardTest( idx>=0,
		BufferString(created," is added to the scene") );

    scene->removeObject( idx );
    mRunStandardTest( scene->getFirstIdx(vo.ptr())<0,
		BufferString(created," is removed from the scene") );
    return true;
}
#endif


static bool testScene( const char* key, RefMan<visBase::Scene>& scene )
{
    RefMan<visBase::Camera> camera;
    RefMan<visBase::Transformation> trans;
    RefMan<visBase::Light> light;
    RefMan<visBase::PolygonOffset> offset;
    RefMan<visBase::EventCatcher> events;
    if ( !testCreate(key,"scene",scene) ||
	 !testCreate(key,"camera",camera) ||
	 !testCreate(key,"transformation",trans) ||
	 !testCreate(key,"light",light) ||
	 !testCreate(key,"polygon offset",offset) ||
	 !testCreate(key,"event catcher",events) )
	return false;

    mRunStandardTestWithError(
		StringView(scene->eventCatcher().backendKey())==key,
		"The scene's event catcher has the backend key",
		scene->eventCatcher().backendKey() );

    scene->setCamera( camera.ptr() );
    mRunStandardTest( scene->getCamera()==camera.ptr(),
		      "The scene has the camera" );

    scene->addObject( trans.ptr() );
    const int idx = scene->getFirstIdx( trans.ptr() );
    mRunStandardTest( idx>=0, "The transformation is added to the scene" );

    scene->removeObject( idx );
    mRunStandardTest( scene->getFirstIdx(trans.ptr())<0,
		      "The transformation is removed from the scene" );

    const Coord3 pos( 1., 2., 3. );
    trans->setTranslation( pos );
    Coord3 res( pos );
    trans->transform( res );
    mRunStandardTest( res.sqDistTo(pos)>1e-6,
		      "Transform moves the position" );
    trans->transformBack( res );
    mRunStandardTest( res.sqDistTo(pos)<1e-6,
		      "Transform and transform back give the position" );

    light->setAmbient( 0.5f );
    mRunStandardTest( mIsEqual(light->getAmbient(),0.5f,1e-5f),
		      "Light keeps its ambient" );
    light->attach( scene.ptr() );
    light->detach( scene.ptr() );

    offset->setFactor( 1.5f );
    mRunStandardTest( mIsEqual(offset->getFactor(),1.5f,1e-5f),
		      "Polygon offset keeps its factor" );
    offset->attach( scene.ptr() );
    offset->detach( scene.ptr() );
    return true;
}


#if mTestVisNodeStates
static bool testDrawStyle( const char* key, visBase::Scene& scene )
{
    RefMan<visBase::DrawStyle> obj;
    if ( !testCreate(key,"draw style",obj) )
	return false;

    obj->setPointSize( 4.f );
    mRunStandardTest( mIsEqual(obj->getPointSize(),4.f,1e-5f),
		      "Draw style keeps its point size" );
    obj->attach( &scene );
    obj->detach( &scene );
    return true;
}
#endif


#if mTestVisArrays
static bool testArrays( const char* key )
{
    bool allok = true;
    allok = testDataObject<visBase::Normals>( key, "normals", nullptr )
	    && allok;
    allok = testDataObject<visBase::TextureCoords>(
				key, "texture coordinates", nullptr ) && allok;
    return allok;
}
#endif


#if mTestVisSimpleNodes
static bool testSimpleNodes( const char* key, visBase::Scene& scene )
{
    bool allok = true;
    allok = testDataObject<visBase::Axes>( key, "axes", nullptr ) && allok;
    allok = testDataObject<visBase::ThumbWheel>(
				key, "thumb wheel", nullptr ) && allok;
    allok = testDataObject<visBase::Text2>( key, "text", &scene ) && allok;
    allok = testDataObject<visBase::MarkerSet>(
				key, "marker set", &scene ) && allok;
    allok = testDataObject<visBase::ImageRect>(
				key, "image rectangle", &scene ) && allok;
    allok = testDataObject<visBase::TextureRectangle>(
				key, "texture rectangle", &scene ) && allok;
    return allok;
}
#endif


#if mTestVisDraggers
static bool testDraggers( const char* key, visBase::Scene& scene )
{
    bool allok = true;
    allok = testDataObject<visBase::Dragger>( key, "dragger", nullptr )
	    && allok;
    allok = testDataObject<visBase::BoxDragger>(
				key, "box dragger", &scene ) && allok;
    allok = testDataObject<visBase::RandomTrackDragger>(
				key, "random track dragger", &scene ) && allok;
    allok = testDataObject<visBase::DepthTabPlaneDragger>(
				key, "depth tab plane dragger", &scene )
	    && allok;
    return allok;
}
#endif


#if mTestVisTextures
static bool testTextures( const char* key, visBase::Scene& scene )
{
    bool allok = true;
    allok = testDataObject<visBase::TextureChannels>(
				key, "texture channels", nullptr ) && allok;
    allok = testDataObject<visBase::TexturePanelStrip>(
				key, "texture panel strip", &scene ) && allok;
    allok = testDataObject<visBase::TopBotImage>(
				key, "top bot image", &scene ) && allok;
    allok = testDataObject<visBase::SceneColTab>(
				key, "scene colour table", &scene ) && allok;
    return allok;
}
#endif


#if mTestVisLeaves
static bool testLeaves( const char* key, visBase::Scene& scene )
{
    bool allok = true;
    allok = testDataObject<visBase::Annotation>(
				key, "annotation", &scene ) && allok;
    allok = testDataObject<visBase::PolygonSelection>(
				key, "polygon selection", &scene ) && allok;
    allok = testDataObject<visBase::GeomIndexedShape>(
				key, "indexed shape", &scene ) && allok;
    allok = testDataObject<visBase::VolumeRenderScalarField>(
				key, "volume render scalar field", nullptr )
	    && allok;
    allok = testDataObject<visBase::Well>( key, "well", &scene ) && allok;
    allok = testDataObject<visBase::HorizonSection>(
				key, "horizon section", &scene ) && allok;
    return allok;
}
#endif


#if mTestVisShapes
static bool testShapes( const char* key, visBase::Scene& scene )
{
    bool allok = true;
    allok = testDataObject<visBase::VertexShape>(
				key, "vertex shape", &scene ) && allok;
    allok = testDataObject<visBase::PolyLine>(
				key, "polyline", &scene ) && allok;
    allok = testDataObject<visBase::PolyLine3D>(
				key, "polyline 3d", &scene ) && allok;
    allok = testDataObject<visBase::PointSet>(
				key, "point set", &scene ) && allok;
    allok = testDataObject<visBase::Lines>( key, "lines", &scene ) && allok;
    allok = testDataObject<visBase::TriangleStripSet>(
				key, "triangle strip set", &scene ) && allok;
    return allok;
}
#endif


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    const char* osgkey = visBase::sKeyOSGBackend();
    RefMan<visBase::Scene> scene;
    if ( !testBackendLoaded(osgkey) || !testBadKeys() ||
	 !testScene(osgkey,scene) )
	return 1;

    bool allok = true;
#if mTestVisNodeStates
    allok = testDrawStyle( osgkey, *scene ) && allok;
#endif
#if mTestVisArrays
    allok = testArrays( osgkey ) && allok;
#endif
#if mTestVisSimpleNodes
    allok = testSimpleNodes( osgkey, *scene ) && allok;
#endif
#if mTestVisDraggers
    allok = testDraggers( osgkey, *scene ) && allok;
#endif
#if mTestVisTextures
    allok = testTextures( osgkey, *scene ) && allok;
#endif
#if mTestVisLeaves
    allok = testLeaves( osgkey, *scene ) && allok;
#endif
#if mTestVisShapes
    allok = testShapes( osgkey, *scene ) && allok;
#endif
    return allok ? 0 : 1;
}
