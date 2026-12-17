/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 Classes are created through the backend factory. No viewer, no GPU, no
 survey. Scene, Camera, Transformation, Light, PolygonOffset and
 EventCatcher always run: the scene constructor creates the last three,
 so they are part of this set. DrawStyle (NodeStates) and Normals,
 TextureCoords, VertexShape, Lines, PointSet, PolyLine, PolyLine3D and
 TriangleStripSet (Geometry) are checked too. So are
 RGBATextureChannel2RGBA, VolumeRenderScalarField, TextureRectangle,
 TexturePanelStrip and OrthogonalSlice (Textures) and HorizonSection
 (Horizon). FlatViewer is not a factory class: it stays concrete and
 takes the scene's key.

 Later conversion groups add their checks here when their files are built
 again (see the group tags in src/visBase/CMakeLists.txt):
   Visuals     VisualObject, VisualObjectImpl
   Textures    TextureChannels, SceneColTab

-*/

#include "testprog.h"

#include "visannot.h"
#include "visaxes.h"
#include "visbackend.h"
#include "viscamera.h"
#include "viscoord.h"
#include "visdata.h"
#include "visdrawstyle.h"
#include "visevent.h"
#include "vislight.h"
#include "vislines.h"
#include "visnodebundle.h"
#include "visnormals.h"
#include "vispointset.h"
#include "vispolygonoffset.h"
#include "vispolygonselection.h"
#include "vispolyline.h"
#include "visrgbatexturechannel2rgba.h"
#include "visscene.h"
#include "visshape.h"
#include "vistext.h"
#include "vistexturecoords.h"
#include "vistexturepanelstrip.h"
#include "vistexturerect.h"
#include "visthumbwheel.h"
#include "vistransform.h"
#include "vistristripset.h"
#include "vishorizonsection.h"
#include "visvolorthoslice.h"
#include "visvolrenscalarfield.h"

#include "indexedshape.h"

#include "moddepmgr.h"
#include "thread.h"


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
    mRunStandardTest( !visBase::ThumbWheel::create(nullptr),
		      "No thumb wheel for an empty key" );
    mRunStandardTest( !visBase::Axes::create(""),
		      "No axes for an empty key" );
    mRunStandardTest( !visBase::Text2::create(""),
		      "No text for an empty key" );
    mRunStandardTest( !visBase::Annotation::create(""),
		      "No annotation for an empty key" );
    mRunStandardTest( !visBase::PolygonSelection::create(""),
		      "No polygon selection for an empty key" );
    mRunStandardTest( !visBase::Normals::create(""),
		      "No normals for an empty key" );
    mRunStandardTest( !visBase::TextureCoords::create(nullptr),
		      "No texture coordinates for an empty key" );
    mRunStandardTest( !visBase::VertexShape::create(""),
		      "No vertex shape for an empty key" );
    mRunStandardTest( !visBase::PointSet::create(nullptr),
		      "No point set for an empty key" );
    mRunStandardTest( !visBase::PolyLine::create(""),
		      "No polyline for an empty key" );
    mRunStandardTest( !visBase::PolyLine3D::create(nullptr),
		      "No 3D polyline for an empty key" );
    mRunStandardTest( !visBase::RGBATextureChannel2RGBA::create(""),
		      "No RGBA texture channel mapper for an empty key" );
    mRunStandardTest( !visBase::VolumeRenderScalarField::create(nullptr),
		      "No volume rendering for an empty key" );
    mRunStandardTest( !visBase::TextureRectangle::create(""),
		      "No texture rectangle for an empty key" );
    mRunStandardTest( !visBase::TexturePanelStrip::create(nullptr),
		      "No texture panel strip for an empty key" );
    mRunStandardTest( !visBase::OrthogonalSlice::create(""),
		      "No orthogonal slice for an empty key" );
    mRunStandardTest( !visBase::HorizonSection::create(""),
		      "No horizon section for an empty key" );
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


static bool testHasBundle( const visBase::DataObject& obj, const char* typenm )
{
    mRunStandardTest( obj.nodeBundle(),
		      BufferString("The ",typenm," has a node bundle") );
    return true;
}


static bool testNodeState( visBase::DataObject& obj, visBase::NodeState& ns,
			   const char* typenm )
{
    const BufferString desc( "The ", typenm, " is " );
    mRunStandardTest( obj.getNodeState(0)==&ns,
		      BufferString(desc,"attached through the node bundle") );
    obj.removeNodeState( &ns );
    mRunStandardTest( !obj.getNodeState(0),
		      BufferString(desc,"detached through the node bundle") );
    return true;
}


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

    if ( !testHasBundle(*scene,"scene") || !testHasBundle(*camera,"camera") ||
	 !testHasBundle(*trans,"transformation") ||
	 !testHasBundle(*events,"event catcher") )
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
    light->attach( trans.ptr() );
    if ( !testNodeState(*trans,*light,"light") )
	return false;

    offset->setFactor( 1.5f );
    mRunStandardTest( mIsEqual(offset->getFactor(),1.5f,1e-5f),
		      "Polygon offset keeps its factor" );
    offset->attach( trans.ptr() );
    if ( !testNodeState(*trans,*offset,"polygon offset") )
	return false;
    return true;
}


static bool testDrawStyle( const char* key )
{
    RefMan<visBase::DrawStyle> drawstyle;
    RefMan<visBase::Transformation> trans;
    if ( !testCreate(key,"draw style",drawstyle) ||
	 !testCreate(key,"transformation",trans) )
	return false;

    const OD::LineStyle ls( OD::LineStyle::Dash, 3 );
    drawstyle->setLineStyle( ls );
    mRunStandardTest( drawstyle->lineStyle()==ls,
		      "Draw style keeps its line style" );

    drawstyle->setLineWidth( 5 );
    mRunStandardTest( drawstyle->lineStyle().width_==5,
		      "Draw style keeps its line width" );

    drawstyle->setPointSize( 4.f );
    mRunStandardTest( mIsEqual(drawstyle->getPointSize(),4.f,1e-5f),
		      "Draw style keeps its point size" );

    drawstyle->attach( trans.ptr() );
    if ( !testNodeState(*trans,*drawstyle,"draw style") )
	return false;
    return true;
}


static bool testSceneGroup( const char* key )
{
    RefMan<visBase::ThumbWheel> tw;
    RefMan<visBase::Axes> axes;
    RefMan<visBase::Text2> text2;
    RefMan<visBase::Annotation> annot;
    RefMan<visBase::PolygonSelection> polsel;
    if ( !testCreate(key,"thumb wheel",tw) ||
	 !testCreate(key,"axes",axes) ||
	 !testCreate(key,"text",text2) ||
	 !testCreate(key,"annotation",annot) ||
	 !testCreate(key,"polygon selection",polsel) )
	return false;

    if ( !testHasBundle(*tw,"thumb wheel") || !testHasBundle(*axes,"axes") ||
	 !testHasBundle(*text2,"text") || !testHasBundle(*annot,"annotation") ||
	 !testHasBundle(*polsel,"polygon selection") )
	return false;
    return true;
}


static bool testArrays( const char* key )
{
    RefMan<visBase::Normals> normals;
    RefMan<visBase::TextureCoords> texcoords;
    if ( !testCreate(key,"normals",normals) ||
	 !testCreate(key,"texture coordinates",texcoords) )
	return false;

    const Coord3 normal( 0., 0., 1. );
    normals->setNormal( 0, normal );
    mRunStandardTest( normals->nrNormals()==1 &&
		      normals->getNormal(0).sqDistTo(normal)<1e-6,
		      "Normals keep a normal" );

    const Coord crd( 0.25, 0.75 );
    const int idx = texcoords->addCoord( crd );
    mRunStandardTest( idx==0 && texcoords->size()==1 &&
		      texcoords->getCoord(idx).sqDistTo(Coord3(crd,0.))<1e-6,
		      "Texture coordinates keep a coordinate" );
    return true;
}


template <class T>
static bool testShape( const char* key, const char* typenm )
{
    RefMan<T> shape;
    if ( !testCreate(key,typenm,shape) || !testHasBundle(*shape,typenm) )
	return false;

    shape->getCoordinates()->addPos( Coord3(1.,2.,3.) );
    mRunStandardTest( shape->getCoordinates()->size()==1,
		      BufferString("The ",typenm," keeps its coordinates") );
    return true;
}


static bool testShapes( const char* key )
{
    if ( !testShape<visBase::VertexShape>(key,"vertex shape") ||
	 !testShape<visBase::Lines>(key,"lines") ||
	 !testShape<visBase::PointSet>(key,"point set") ||
	 !testShape<visBase::PolyLine>(key,"polyline") ||
	 !testShape<visBase::PolyLine3D>(key,"3D polyline") ||
	 !testShape<visBase::TriangleStripSet>(key,"triangle strip set") )
	return false;

    RefMan<Geometry::RangePrimitiveSet> rangeset(
				Geometry::RangePrimitiveSet::create() );
    mRunStandardTest( rangeset, "The backend gives range primitive sets" );
    RefMan<Geometry::IndexedPrimitiveSet> indexedset(
				Geometry::IndexedPrimitiveSet::create(false) );
    mRunStandardTest( indexedset, "The backend gives indexed primitive sets" );
    return true;
}


static bool testTextures( const char* key )
{
    RefMan<visBase::RGBATextureChannel2RGBA> rgbamapper;
    RefMan<visBase::VolumeRenderScalarField> volume;
    RefMan<visBase::TextureRectangle> rect;
    RefMan<visBase::TexturePanelStrip> strip;
    RefMan<visBase::OrthogonalSlice> slice;
    if ( !testCreate(key,"RGBA texture channel mapper",rgbamapper) ||
	 !testCreate(key,"volume rendering",volume) ||
	 !testHasBundle(*volume,"volume rendering") ||
	 !testCreate(key,"texture rectangle",rect) ||
	 !testHasBundle(*rect,"texture rectangle") ||
	 !testCreate(key,"texture panel strip",strip) ||
	 !testHasBundle(*strip,"texture panel strip") ||
	 !testCreate(key,"orthogonal slice",slice) ||
	 !testHasBundle(*slice,"orthogonal slice") )
	return false;
    return true;
}


static bool testHorizon( const char* key )
{
    RefMan<visBase::HorizonSection> horizon;
    if ( !testCreate(key,"horizon section",horizon) ||
	 !testHasBundle(*horizon,"horizon section") )
	return false;
    return true;
}


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    const char* osgkey = visBase::sKeyOSGBackend();
    RefMan<visBase::Scene> scene;
    if ( !testBackendLoaded(osgkey) || !testBadKeys() ||
	 !testScene(osgkey,scene) || !testDrawStyle(osgkey) ||
	 !testSceneGroup(osgkey) || !testArrays(osgkey) ||
	 !testShapes(osgkey) || !testTextures(osgkey) ||
	 !testHorizon(osgkey) )
	return 1;

    return 0;
}
