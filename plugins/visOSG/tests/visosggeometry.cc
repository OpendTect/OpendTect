/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 visBase::Normals and visBase::TextureCoords keep their logic in visBase and
 store their values through array functions of the backend. Checks that the
 OSG backend makes OSGNormals and OSGTextureCoords and that the OSG arrays
 follow the visBase calls.
 visBase::VertexShape and its subclasses keep their data in visBase and
 render through the OSG shape part. Checks the node layout, the arrays and
 primitive sets on the geometry, the colours and state the shape and its
 material and draw style set. visBase::PolyLine3D renders through the OSG
 polyline part, whose node is an osgGeo::PolyLineNode. No viewer, no GPU.

-*/

#include "testprog.h"

#include "indexedshape.h"
#include "osgcoord.h"
#include "osgnodebundle.h"
#include "osgnormals.h"
#include "osgpolyline.h"
#include "osgshape.h"
#include "osgtexturecoords.h"
#include "stringview.h"
#include "visbackend.h"
#include "vislines.h"
#include "vismaterial.h"
#include "vispointset.h"
#include "vispolyline.h"
#include "visshape.h"
#include "vistransform.h"
#include "vistristripset.h"

#include "moddepmgr.h"
#include "thread.h"

#include <osg/Array>
#include <osg/BlendFunc>
#include <osg/CullFace>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/LightModel>
#include <osg/LineStipple>
#include <osg/Point>
#include <osgGeo/PolyLine>


static const double sEps = 1e-5;

static bool isSame( const Coord3& a, const Coord3& b )
{
    return a.isDefined() && b.isDefined() && a.sqDistTo(b)<sEps*sEps;
}


static bool isSame( const Coord3& a, const Coord& b )
{
    return isSame( a, Coord3(b,0.) );
}


static Coord3 osgNormal( const visBase::OSGNormals& normals, int idx )
{
    const osg::Vec3f& v = (*normals.osgArray())[idx];
    return Coord3( v[0], v[1], v[2] );
}


static bool testCreate( const char* key, RefMan<visBase::Normals>& normals,
			RefMan<visBase::TextureCoords>& texcoords )
{
    normals = visBase::Normals::create( key );
    mRunStandardTest( dCast(visBase::OSGNormals*,normals.ptr()),
		      "Normals are made as OSGNormals" );
    mRunStandardTest( StringView(normals->backendKey())==key,
		      "OSGNormals report the OSG backend key" );

    texcoords = visBase::TextureCoords::create( key );
    mRunStandardTest( dCast(visBase::OSGTextureCoords*,texcoords.ptr()),
		      "Texture coordinates are made as OSGTextureCoords" );
    mRunStandardTest( StringView(texcoords->backendKey())==key,
		      "OSGTextureCoords report the OSG backend key" );

    mRunStandardTest( normals->nrNormals()==0 && texcoords->size()==0,
		      "New arrays are empty" );
    return true;
}


static bool testNormalValues( visBase::Normals& normals )
{
    const auto& osgnormals = *dCast(visBase::OSGNormals*,&normals);
    const Coord3 n0( 1., 0., 0. );
    const Coord3 n1( 0., 1., 0. );
    const Coord3 n3( 0., 0., 1. );

    normals.addNormal( n0 );
    mRunStandardTest( normals.nrNormals()==1 &&
		      osgnormals.osgArray()->size()==1,
		      "addNormal adds to the OSG array" );
    mRunStandardTest( isSame(normals.getNormal(0),n0),
		      "addNormal and getNormal round trip" );
    mRunStandardTest( isSame(osgNormal(osgnormals,0),n0),
		      "The OSG array holds the added normal" );

    normals.setNormal( 0, n1 );
    mRunStandardTest( isSame(normals.getNormal(0),n1),
		      "setNormal replaces a normal" );

    normals.setNormal( 3, n3 );
    mRunStandardTest( normals.nrNormals()==4 &&
		      osgnormals.osgArray()->size()==4,
		      "setNormal beyond the end grows the OSG array" );
    mRunStandardTest( isSame(normals.getNormal(3),n3),
		      "setNormal beyond the end sets the normal" );
    mRunStandardTest( normals.getNormal(1).isUdf() &&
		      normals.getNormal(2).isUdf(),
		      "The normals in between are undefined" );
    mRunStandardTest( normals.getNormal(4).isUdf(),
		      "A normal beyond the end is undefined" );

    normals.addNormalValue( 1, n0 );
    mRunStandardTest( isSame(normals.getNormal(1),n0),
		      "addNormalValue sets an undefined normal" );
    normals.addNormalValue( 1, n1 );
    mRunStandardTest( isSame(normals.getNormal(1),n0+n1),
		      "addNormalValue adds to a defined normal" );

    normals.inverse();
    mRunStandardTest( isSame(normals.getNormal(0),-n1) &&
		      isSame(normals.getNormal(1),-(n0+n1)) &&
		      isSame(normals.getNormal(3),-n3),
		      "inverse negates the normals" );

    normals.addNormalValue( 4, n3 );
    mRunStandardTest( normals.nrNormals()==5 &&
		      isSame(normals.getNormal(4),n3),
		      "addNormalValue beyond the end adds a normal" );

    normals.removeNormal( 4 );
    mRunStandardTest( normals.nrNormals()==4 &&
		      osgnormals.osgArray()->size()==4,
		      "Removing the last normal shrinks the OSG array" );
    normals.removeNormal( 0 );
    mRunStandardTest( normals.nrNormals()==4 &&
		      normals.getNormal(0).isUdf(),
		      "Removing another normal makes it undefined" );

    normals.clear();
    mRunStandardTest( normals.nrNormals()==0 &&
		      osgnormals.osgArray()->empty(),
		      "clear empties the OSG array" );
    return true;
}


static bool testNormalSetAll( visBase::Normals& normals )
{
    const auto& osgnormals = *dCast(visBase::OSGNormals*,&normals);
    const Coord3 coords[] = { Coord3(1.,0.,0.), Coord3(0.,1.,0.),
			      Coord3(0.,0.,1.) };
    normals.setAll( coords, 3 );
    mRunStandardTest( normals.nrNormals()==3 &&
		      osgnormals.osgArray()->size()==3 &&
		      isSame(normals.getNormal(0),coords[0]) &&
		      isSame(normals.getNormal(2),coords[2]),
		      "setAll with Coord3 array" );

    const Coord3 single( 0., 0., -1. );
    normals.setAll( single, 5 );
    mRunStandardTest( normals.nrNormals()==5 &&
		      isSame(normals.getNormal(0),single) &&
		      isSame(normals.getNormal(4),single),
		      "setAll with a single normal" );

    const float vals[] = { 1.f, 0.f, 0.f, 0.f, 1.f, 0.f };
    normals.setAll( vals, 2 );
    mRunStandardTest( normals.nrNormals()==2 &&
		      osgnormals.osgArray()->size()==2 &&
		      isSame(normals.getNormal(0),coords[0]) &&
		      isSame(normals.getNormal(1),coords[1]),
		      "setAll with float values" );

    normals.clear();
    return true;
}


static bool testNormalTransformation( const char* key,
				      visBase::Normals& normals )
{
    const auto& osgnormals = *dCast(visBase::OSGNormals*,&normals);
    RefMan<visBase::Transformation> trans =
				visBase::Transformation::create( key );
    mRunStandardTest( trans, "Transformation is created" );
    trans->setScale( Coord3(1.,2.,4.) );

    const Coord3 normal = Coord3( 1., 1., 1. ).normalize();
    normals.addNormal( normal );
    normals.setDisplayTransformation( trans.ptr() );
    mRunStandardTest( normals.getDisplayTransformation()==trans.ptr(),
		      "Normals keep the display transformation" );

    const Coord3 stored = osgNormal( osgnormals, 0 );
    mRunStandardTest( !isSame(stored,normal),
		      "The display transformation changes the stored normal" );
    mRunStandardTest( mIsEqual(stored.abs(),1.,sEps),
		      "The transformed normal is stored normalized" );
    mRunStandardTest( isSame(normals.getNormal(0).normalize(),normal),
		      "getNormal transforms the normal back" );

    normals.setNormal( 1, normal );
    mRunStandardTest( isSame(osgNormal(osgnormals,1),stored),
		      "setNormal stores the transformed normal" );
    mRunStandardTest( isSame(normals.getNormal(1).normalize(),normal),
		      "setNormal and getNormal round trip when transformed" );

    normals.setDisplayTransformation( nullptr );
    mRunStandardTest( isSame(osgNormal(osgnormals,0),normal) &&
		      isSame(normals.getNormal(1),normal),
		      "Removing the transformation restores the normals" );

    normals.clear();
    return true;
}


static bool testTexCoords( const char* key, visBase::TextureCoords& tc )
{
    const auto& osgtc = *dCast(visBase::OSGTextureCoords*,&tc);
    const Coord c0( 0., 0. );
    const Coord c1( 0.5, 0.25 );
    const Coord c2( 1., 1. );
    const Coord c3( 0.75, 0.5 );

    mRunStandardTest( tc.addCoord(c0)==0 && tc.addCoord(c1)==1 &&
		      tc.addCoord(Coord3(c2,0.))==2,
		      "addCoord gives consecutive indexes" );
    mRunStandardTest( tc.size()==3 && osgtc.osgArray()->size()==3,
		      "addCoord adds to the OSG array" );
    mRunStandardTest( isSame(tc.getCoord(1),c1) && isSame(tc.getCoord(2),c2),
		      "addCoord and getCoord round trip" );

    tc.setCoord( 0, c3 );
    mRunStandardTest( isSame(tc.getCoord(0),c3),
		      "setCoord replaces a coordinate" );

    tc.removeCoord( 1 );
    mRunStandardTest( tc.size()==2 && tc.size(true)==3 &&
		      osgtc.osgArray()->size()==3,
		      "Removing a coordinate frees its slot" );
    mRunStandardTest( tc.getCoord(1).isUdf(),
		      "A freed coordinate is undefined" );
    mRunStandardTest( tc.nextID(-1)==0 && tc.nextID(0)==2 &&
		      tc.nextID(2)==-1,
		      "nextID skips the freed slot" );

    mRunStandardTest( tc.addCoord(c1)==1 && tc.size()==3,
		      "addCoord reuses the freed slot" );

    tc.removeCoord( 2 );
    mRunStandardTest( tc.size(true)==2 && osgtc.osgArray()->size()==2,
		      "Removing the last coordinate shrinks the OSG array" );

    tc.setCoord( 5, c2 );
    mRunStandardTest( tc.size()==3 && tc.size(true)==6 &&
		      osgtc.osgArray()->size()==6,
		      "setCoord beyond the end adds free slots" );
    mRunStandardTest( tc.nextID(1)==5 && isSame(tc.getCoord(5),c2),
		      "nextID skips the added free slots" );

    RefMan<visBase::TextureCoords> copy =
				visBase::TextureCoords::create( key );
    copy->copyFrom( tc );
    const auto* osgcopy = dCast(visBase::OSGTextureCoords*,copy.ptr());
    mRunStandardTest( osgcopy && osgcopy->osgArray()->size()==6 &&
		      copy->size()==3 && isSame(copy->getCoord(5),c2) &&
		      copy->nextID(1)==5,
		      "copyFrom copies the coordinates and free slots" );

    tc.clear();
    mRunStandardTest( tc.size(true)==0 && osgtc.osgArray()->empty(),
		      "clear empties the OSG array" );
    mRunStandardTest( tc.addCoord(c1)==0,
		      "addCoord starts at 0 after clear" );

    const Coord positions[] = { c0, c1, c2 };
    tc.setPositions( positions, 3, 1 );
    mRunStandardTest( tc.size()==4 && tc.size(true)==4 &&
		      isSame(tc.getCoord(1),c0) && isSame(tc.getCoord(3),c2),
		      "setPositions sets from the start index" );
    return true;
}


static osg::Geometry* getGeometry( visBase::VertexShape& shape )
{
    osg::Node* node = visBase::OSGNodeBundle::node( shape, true );
    osg::Group* root = node ? node->asGroup() : nullptr;
    if ( !root || root->getNumChildren()!=1 )
	return nullptr;

    osg::Geode* geode = root->getChild(0)->asGeode();
    if ( !geode || geode->getNumDrawables()!=1 )
	return nullptr;

    return geode->getDrawable(0)->asGeometry();
}


static osg::PrimitiveSet* osgSet( Geometry::PrimitiveSet* ps )
{
    auto* osgps = dCast(visBase::OSGPrimitiveSet*,ps);
    return osgps ? osgps->getPrimitiveSet() : nullptr;
}


static bool testShapeLayout( const char* key )
{
    RefMan<visBase::VertexShape> shape = visBase::VertexShape::create( key );
    mRunStandardTest( shape, "VertexShape is created" );

    osg::Node* node = visBase::OSGNodeBundle::node( *shape, true );
    osg::Group* root = node ? node->asGroup() : nullptr;
    mRunStandardTest( root && !root->asGeode(),
		      "The shape's node is a group" );
    mRunStandardTest( root->getNumChildren()==1 &&
		      root->getChild(0)->asGeode(),
		      "The group holds one geode" );
    const osg::Geode* geode = root->getChild(0)->asGeode();
    mRunStandardTest( geode->getNumDrawables()==1 &&
		      geode->getDrawable(0)->asGeometry(),
		      "The geode holds one geometry" );

    osg::Geometry* geom = getGeometry( *shape );
    const auto* coords =
		dCast(const visBase::OSGCoordinates*,shape->getCoordinates());
    mRunStandardTest( coords && geom->getVertexArray()==coords->osgArray(),
		      "The geometry has the shape's coordinates" );

    RefMan<visBase::Coordinates> newcoords =
				visBase::Coordinates::create( key );
    shape->setCoordinates( newcoords.ptr() );
    const auto* osgcoords =
		dCast(const visBase::OSGCoordinates*,newcoords.ptr());
    mRunStandardTest( shape->getCoordinates()==newcoords.ptr() &&
		      geom->getVertexArray()==osgcoords->osgArray(),
		      "setCoordinates puts the OSG array on the geometry" );

    RefMan<visBase::Normals> normals = visBase::Normals::create( key );
    shape->setNormalBindType( visBase::VertexShape::BIND_OVERALL );
    shape->setNormals( normals.ptr() );
    const auto* osgnormals = dCast(const visBase::OSGNormals*,normals.ptr());
    mRunStandardTest( geom->getNormalArray()==osgnormals->osgArray(),
		      "setNormals puts the OSG array on the geometry" );
    mRunStandardTest(
	    geom->getNormalBinding()==osg::Geometry::BIND_OVERALL,
	    "setNormals sets the normal binding" );

    shape->setNormals( nullptr );
    mRunStandardTest( !shape->getNormals() && !geom->getNormalArray(),
		      "Removing the normals clears the normal array" );
    return true;
}


template <class T>
static bool testPrimitiveSets( const char* key, const char* typenm,
			       GLenum mode, bool lightingoff )
{
    RefMan<T> shape = T::create( key );
    osg::Geometry* geom = shape ? getGeometry( *shape ) : nullptr;
    const BufferString nm( typenm, ": " );
    mRunStandardTest( geom, BufferString(nm,"made with a geometry") );

    RefMan<Geometry::IndexedPrimitiveSet> indexedset(
			Geometry::IndexedPrimitiveSet::create(false) );
    RefMan<Geometry::RangePrimitiveSet> rangeset(
			Geometry::RangePrimitiveSet::create() );
    shape->addPrimitiveSet( indexedset.ptr() );
    shape->addPrimitiveSet( rangeset.ptr() );
    shape->addPrimitiveSet( indexedset.ptr() );
    mRunStandardTest( shape->nrPrimitiveSets()==2 &&
		      geom->getNumPrimitiveSets()==2,
		      BufferString(nm,"primitive sets are added once") );
    mRunStandardTest( geom->getPrimitiveSet(0)==osgSet(indexedset.ptr()) &&
		      geom->getPrimitiveSet(1)==osgSet(rangeset.ptr()),
		      BufferString(nm,"the geometry has the OSG sets") );
    mRunStandardTest( geom->getPrimitiveSet(0)->getMode()==mode &&
		      geom->getPrimitiveSet(1)->getMode()==mode,
		      BufferString(nm,"the sets get the shape's mode") );

    shape->removePrimitiveSet( indexedset.ptr() );
    mRunStandardTest( shape->nrPrimitiveSets()==1 &&
		      geom->getNumPrimitiveSets()==1 &&
		      geom->getPrimitiveSet(0)==osgSet(rangeset.ptr()),
		      BufferString(nm,"a primitive set is removed") );

    shape->addPrimitiveSet( indexedset.ptr() );
    shape->removeAllPrimitiveSets();
    mRunStandardTest( shape->nrPrimitiveSets()==0 &&
		      geom->getNumPrimitiveSets()==0,
		      BufferString(nm,"all primitive sets are removed") );

    const osg::StateSet* ss = geom->getStateSet();
    const osg::StateAttribute::GLModeValue lighting =
	    ss ? ss->getMode( GL_LIGHTING ) : osg::StateAttribute::INHERIT;
    mRunStandardTest( lightingoff ? lighting==osg::StateAttribute::OFF
				  : lighting==osg::StateAttribute::INHERIT,
		      BufferString(nm,lightingoff ? "lighting is off"
						  : "lighting is inherited") );
    return true;
}


static bool testColors( const char* key )
{
    RefMan<visBase::TriangleStripSet> shape =
				visBase::TriangleStripSet::create( key );
    osg::Geometry* geom = getGeometry( *shape );
    visBase::Coordinates* coords = shape->getCoordinates();
    coords->addPos( Coord3(0.,0.,0.) );
    coords->addPos( Coord3(1.,0.,0.) );
    coords->addPos( Coord3(0.,1.,0.) );

    RefMan<visBase::Material> mat = visBase::Material::create( key );
    mat->setColor( OD::Color(255,0,0), 0 );
    mat->setColor( OD::Color(0,255,0), 1 );
    mat->setColor( OD::Color(0,0,255), 2 );
    shape->setColorBindType( visBase::VertexShape::BIND_OFF );
    shape->setMaterial( mat.ptr() );
    const osg::Array* colors = geom->getColorArray();
    mRunStandardTest( colors && colors->getNumElements()==3 &&
		  geom->getColorBinding()==osg::Geometry::BIND_PER_VERTEX,
		  "A colour per vertex gives per-vertex colours" );

    coords->addPos( Coord3(1.,1.,0.) );
    shape->setColorBindType( visBase::VertexShape::BIND_OFF );
    shape->materialChangeCB( nullptr );
    colors = geom->getColorArray();
    mRunStandardTest( colors && colors->getNumElements()==1 &&
		      geom->getColorBinding()==osg::Geometry::BIND_OVERALL,
		      "Fewer colours than vertices give one overall colour" );
    return true;
}


static bool isTransparent( const osg::StateSet& ss )
{
    return ss.getRenderingHint()==osg::StateSet::TRANSPARENT_BIN &&
	   ss.getAttribute( osg::StateAttribute::BLENDFUNC );
}


static bool isOpaque( const osg::StateSet& ss )
{
    return ss.getRenderingHint()==osg::StateSet::OPAQUE_BIN &&
	   !ss.getAttribute( osg::StateAttribute::BLENDFUNC );
}


static bool testTransparency( const char* key )
{
    RefMan<visBase::Lines> shape = visBase::Lines::create( key );
    RefMan<visBase::Material> mat = visBase::Material::create( key );
    mat->setTransparency( 0.5f );
    shape->setMaterial( mat.ptr() );
    const osg::StateSet* ss = visBase::OSGNodeBundle::stateSet( *shape );
    mRunStandardTest( ss && isTransparent(*ss),
		      "A transparent material makes the shape transparent" );

    mat->setTransparency( 0.f );
    mRunStandardTest( isOpaque(*ss),
		      "An opaque material makes the shape opaque again" );

    mat->setTransparency( 0.25f );
    mRunStandardTest( isTransparent(*ss),
		      "A later transparency change reaches the shape" );
    return true;
}


static bool testRenderMode( const char* key )
{
    RefMan<visBase::TriangleStripSet> shape =
				visBase::TriangleStripSet::create( key );
    const osg::StateSet* ss = visBase::OSGNodeBundle::stateSet( *shape );
    mRunStandardTest( ss, "The shape has a state set" );

    shape->setRenderMode( visBase::RenderFrontSide );
    const auto* cullface = dCast(const osg::CullFace*,
		ss->getAttribute(osg::StateAttribute::CULLFACE));
    const auto* lightmodel = dCast(const osg::LightModel*,
		ss->getAttribute(osg::StateAttribute::LIGHTMODEL));
    mRunStandardTest( cullface && cullface->getMode()==osg::CullFace::FRONT,
		      "Render front side culls the front faces" );
    mRunStandardTest( lightmodel && lightmodel->getTwoSided(),
		      "The render mode sets a two-sided light model" );

    shape->setRenderMode( visBase::RenderBackSide );
    cullface = dCast(const osg::CullFace*,
		     ss->getAttribute(osg::StateAttribute::CULLFACE));
    mRunStandardTest( cullface && cullface->getMode()==osg::CullFace::BACK,
		      "Render back side culls the back faces" );

    shape->setRenderMode( visBase::RenderBothSides );
    mRunStandardTest( !ss->getAttribute(osg::StateAttribute::CULLFACE),
		      "Render both sides culls nothing" );

    shape->enableRenderLighting( false );
    mRunStandardTest( ss->getMode(GL_LIGHTING)==osg::StateAttribute::OFF,
		      "enableRenderLighting(false) turns lighting off" );
    shape->enableRenderLighting( true );
    mRunStandardTest( ss->getMode(GL_LIGHTING)==osg::StateAttribute::ON,
		      "enableRenderLighting(true) turns lighting on" );
    return true;
}


static bool testAutoNormals( const char* key )
{
    RefMan<visBase::TriangleStripSet> shape =
				visBase::TriangleStripSet::create( key );
    osg::Geometry* geom = getGeometry( *shape );
    visBase::Coordinates* coords = shape->getCoordinates();
    coords->addPos( Coord3(0.,0.,0.) );
    coords->addPos( Coord3(1.,0.,0.) );
    coords->addPos( Coord3(0.,1.,0.) );
    coords->addPos( Coord3(1.,1.,0.) );
    RefMan<Geometry::IndexedPrimitiveSet> ps(
			Geometry::IndexedPrimitiveSet::create(false) );
    const int idxs[] = { 0, 1, 2, 3 };
    ps->set( idxs, 4 );
    shape->addPrimitiveSet( ps.ptr() );
    mRunStandardTest( isSame(shape->getComputedNormal(0),Coord3(0.,0.,0.)),
		      "No computed normals without auto normals" );

    shape->useAutoNormalComputation( true );
    mRunStandardTest( shape->useAutoNormalComputation(),
		      "The shape keeps the auto normal setting" );
    shape->dirtyCoordinates();
    const osg::Array* normals = geom->getNormalArray();
    mRunStandardTest( normals && normals->getNumElements()==4,
		      "Auto normals fill the normal array" );
    const Coord3 up( 0., 0., 1. );
    mRunStandardTest( isSame(shape->getComputedNormal(0),up) &&
		      isSame(shape->getComputedNormal(3),up),
		      "getComputedNormal returns the computed normals" );
    return true;
}


static bool testPointSize( const char* key )
{
    RefMan<visBase::PointSet> pointset = visBase::PointSet::create( key );
    pointset->setPointSize( 7 );
    mRunStandardTest( pointset->getPointSize()==7,
		      "The point set keeps its point size" );

    const osg::StateSet* ss = visBase::OSGNodeBundle::stateSet( *pointset );
    const auto* point = ss ? dCast(const osg::Point*,
			ss->getAttribute(osg::StateAttribute::POINT)) : nullptr;
    mRunStandardTest( point && mIsEqual(point->getSize(),7.f,1e-5f),
		      "The draw style puts the point size on the state set" );
    return true;
}


static bool testPrimitiveSetCreator()
{
    RefMan<Geometry::IndexedPrimitiveSet> indexedset(
			Geometry::IndexedPrimitiveSet::create(true) );
    RefMan<Geometry::RangePrimitiveSet> rangeset(
			Geometry::RangePrimitiveSet::create() );
    mRunStandardTest( osgSet(indexedset.ptr()),
		      "Indexed primitive sets are made as OSG sets" );
    mRunStandardTest( osgSet(rangeset.ptr()),
		      "Range primitive sets are made as OSG sets" );

    rangeset->setPrimitiveType( Geometry::PrimitiveSet::Lines );
    rangeset->setRange( Interval<int>(2,5) );
    const auto* drawarrays =
		dCast(const osg::DrawArrays*,osgSet(rangeset.ptr()));
    mRunStandardTest( drawarrays && drawarrays->getMode()==GL_LINES &&
		      drawarrays->getFirst()==2 && drawarrays->getCount()==4,
		      "A range set keeps its mode and range in OSG" );
    return true;
}


static bool testPolyLine( const char* key )
{
    RefMan<visBase::PolyLine> line = visBase::PolyLine::create( key );
    osg::Geometry* geom = line ? getGeometry( *line ) : nullptr;
    mRunStandardTest( geom, "PolyLine is made with a geometry" );
    mRunStandardTest( line->nrPrimitiveSets()==1 &&
		      geom->getNumPrimitiveSets()==1 &&
		      geom->getPrimitiveSet(0)->getMode()==GL_LINE_STRIP,
		      "PolyLine has one line strip primitive set" );

    line->addPoint( Coord3(0.,0.,0.) );
    line->addPoint( Coord3(1.,0.,0.) );
    line->addPoint( Coord3(1.,1.,0.) );
    const auto* range =
		dCast(const osg::DrawArrays*,geom->getPrimitiveSet(0));
    mRunStandardTest( line->size()==3 && range && range->getFirst()==0 &&
		      range->getCount()==3,
		      "Adding points keeps the range" );
    line->removePoint( 1 );
    mRunStandardTest( line->size()==2 && range->getCount()==2 &&
		      isSame(line->getPoint(1),Coord3(1.,1.,0.)),
		      "Removing a point keeps the range" );

    line->setLineStyle( OD::LineStyle(OD::LineStyle::Dash,2) );
    mRunStandardTest( line->isOn(), "A line with a width is on" );
    const osg::StateSet* ss = geom->getStateSet();
    mRunStandardTest( ss && ss->getAttribute(osg::StateAttribute::LINESTIPPLE),
		      "The geometry has the line stipple" );
    mRunStandardTest( ss->getMode(GL_LINE_STIPPLE) &
				osg::StateAttribute::ON,
		      "The line stipple mode is on" );
    mRunStandardTest( ss->getMode(GL_LINE_STIPPLE) &
				osg::StateAttribute::OVERRIDE,
		      "The line stipple mode overrides the parents" );
    mRunStandardTest( line->lineStyle().type_==OD::LineStyle::Dash,
		      "The line keeps its style" );

    line->setLineStyle( OD::LineStyle(OD::LineStyle::Solid,0) );
    mRunStandardTest( !line->isOn(), "A line without width is off" );
    return true;
}


static bool testPolyLine3D( const char* key )
{
    RefMan<visBase::PolyLine3D> line = visBase::PolyLine3D::create( key );
    mRunStandardTest( line, "PolyLine3D is created" );

    osg::Node* node = visBase::OSGNodeBundle::node( *line, true );
    auto* polyline = dCast(osgGeo::PolyLineNode*,node);
    mRunStandardTest( polyline, "The node is an osgGeo::PolyLineNode" );

    RefMan<Geometry::IndexedPrimitiveSet> first(
			Geometry::IndexedPrimitiveSet::create(false) );
    RefMan<Geometry::IndexedPrimitiveSet> second(
			Geometry::IndexedPrimitiveSet::create(false) );
    line->addPrimitiveSet( first.ptr() );
    line->addPrimitiveSet( second.ptr() );
    mRunStandardTest( line->nrPrimitiveSets()==2 &&
		      polyline->getPrimitiveSetIndex(osgSet(first.ptr()))==0 &&
		      polyline->getPrimitiveSetIndex(osgSet(second.ptr()))==1,
		      "The primitive sets go to the polyline node" );
    line->touchPrimitiveSet( 0 );
    line->removePrimitiveSet( first.ptr() );
    mRunStandardTest( line->nrPrimitiveSets()==1 &&
		      polyline->getPrimitiveSetIndex(osgSet(first.ptr()))<0 &&
		      polyline->getPrimitiveSetIndex(osgSet(second.ptr()))==0,
		      "A primitive set is removed from the polyline node" );
    line->removeAllPrimitiveSets();
    mRunStandardTest( line->nrPrimitiveSets()==0 &&
		      polyline->getPrimitiveSetIndex(osgSet(second.ptr()))<0,
		      "All primitive sets are removed from the polyline node" );

    const float defdensity = visBase::DataObject::getDefaultPixelDensity();
    line->setLineStyle( OD::LineStyle(OD::LineStyle::Solid,4) );
    mRunStandardTest( mIsEqual(polyline->getRadius(),4.f,1e-5f),
		      "The radius is the line width" );
    line->setPixelDensity( 2.f * defdensity );
    mRunStandardTest( mIsEqual(polyline->getRadius(),8.f,1e-5f) &&
		      mIsEqual(line->getPixelDensity(),2.f*defdensity,1e-5f),
		      "The radius follows the pixel density" );

    line->setResolution( 12 );
    mRunStandardTest( line->getResolution()==12 &&
		      polyline->getResolution()==12,
		      "The resolution goes to the polyline node" );

    line->getCoordinates()->addPos( Coord3(1.,2.,3.) );
    RefMan<visBase::Transformation> trans =
				visBase::Transformation::create( key );
    trans->setTranslation( Coord3(1.,0.,0.) );
    line->setDisplayTransformation( trans.ptr() );
    mRunStandardTest( line->getDisplayTransformation()==trans.ptr(),
		      "The 3D polyline keeps its display transformation" );
    return true;
}


static bool testNormalFixes( const char* key )
{
    RefMan<visBase::Normals> normals = visBase::Normals::create( key );
    const Coord3 n( 0., 0., 1. );
    for ( int idx=0; idx<5; idx++ )
	normals->addNormal( n );

    normals->removeNormal( 1 );
    normals->removeNormal( 2 );
    mRunStandardTest( normals->nrNormals()==5 &&
		      normals->getNormal(1).isUdf() &&
		      normals->getNormal(2).isUdf(),
		      "Removing inner normals makes them undefined" );

    // Without the increment in nextID this loop never ends at an unused slot
    TypeSet<int> ids;
    for ( int id=normals->nextID(-1); id!=-1 && ids.size()<10;
	  id=normals->nextID(id) )
	ids += id;

    mRunStandardTest( ids.size()==3 && ids[0]==0 && ids[1]==3 && ids[2]==4,
		      "nextID walks over the used normals only" );

    normals->inverse();
    mRunStandardTest( isSame(normals->getNormal(0),-n) &&
		      normals->getNormal(1).isUdf() &&
		      normals->getNormal(2).isUdf(),
		      "inverse leaves undefined normals undefined" );

    RefMan<visBase::Transformation> trans =
				visBase::Transformation::create( key );
    trans->setScale( Coord3(1.,2.,4.) );
    normals->setDisplayTransformation( trans.ptr() );
    mRunStandardTest( normals->getNormal(0).isDefined() &&
		      normals->getNormal(1).isUdf() &&
		      normals->getNormal(2).isUdf() &&
		      normals->getNormal(3).isDefined(),
		      "The display transformation skips undefined normals" );

    const auto usedIDs = [&normals]()
    {
	TypeSet<int> res;
	for ( int id=normals->nextID(-1); id!=-1 && res.size()<20;
	      id=normals->nextID(id) )
	    res += id;
	return res;
    };

    // The ids an add returns are not checked against fixed numbers: any
    // free id works, so an implementation that reuses free slots (as
    // Coordinates::addPos does) is correct too.
    normals->setNormal( 1, n );
    TypeSet<int> expected;
    expected += 0; expected += 1; expected += 3; expected += 4;
    mRunStandardTest( usedIDs()==expected,
		      "Setting a removed normal makes its slot used again" );

    normals->setNormal( 8, n );
    expected += 8;
    mRunStandardTest( usedIDs()==expected &&
		      normals->getNormal(8).isDefined() &&
		      normals->getNormal(6).isUdf() &&
		      normals->getNormal(7).isUdf(),
		      "setNormal past the end lists the skipped slots unused" );

    const int newid = normals->addNormal( n );
    TypeSet<int> used = usedIDs();
    mRunStandardTest( newid>=0 && isSame(normals->getNormal(newid),n) &&
		      used.isPresent(newid) && used.size()==expected.size()+1,
		      "addNormal returns the id of the new normal" );

    // Several adds, so that a stale unused list would hide one of them
    normals->clear();
    TypeSet<int> added;
    for ( int idx=0; idx<3; idx++ )
	added += normals->addNormal( n );

    used = usedIDs();
    mRunStandardTest( used.size()==3 && used.isPresent(added[0]) &&
		      used.isPresent(added[1]) && used.isPresent(added[2]),
		      "clear forgets the unused slots" );

    normals->setAll( n, 4 );
    normals->removeNormal( 1 );
    normals->setAll( n, 4 );
    expected.setEmpty();
    expected += 0; expected += 1; expected += 2; expected += 3;
    mRunStandardTest( usedIDs()==expected,
		      "setAll makes all slots used" );

    normals->removeNormal( 2 );
    normals->removeNormal( 3 );
    normals->removeNormal( 2 );
    const int lastid = normals->addNormal( n );
    used = usedIDs();
    mRunStandardTest( lastid>=0 && used.size()==3 && used.isPresent(0) &&
		      used.isPresent(1) && used.isPresent(lastid),
		      "Removing the last normal takes it off the unused list" );
    return true;
}


static bool testMaterialOutlivesShape( const char* key )
{
    RefMan<visBase::Material> mat = visBase::Material::create( key );
    mat->setColor( OD::Color(255,0,0), 0 );
    mat->setColor( OD::Color(0,255,0), 1 );

    osg::ref_ptr<osg::Geometry> geom;
    {
	RefMan<visBase::Lines> shape = visBase::Lines::create( key );
	shape->getCoordinates()->addPos( Coord3(0.,0.,0.) );
	shape->getCoordinates()->addPos( Coord3(1.,0.,0.) );
	shape->setMaterial( mat.ptr() );
	geom = getGeometry( *shape );
	mRunStandardTest( geom && geom->getColorArray(),
			  "The material puts its colours on the shape" );
    }

    mRunStandardTest( !geom->getColorArray(),
		      "A deleted shape detaches the colours of its material" );

    // Reaches OSGMaterial::setColorArray, which re-attaches all its geometries
    RefMan<visBase::Material> other = visBase::Material::create( key );
    other->setColor( OD::Color(0,0,255), 0 );
    other->setColor( OD::Color(255,255,0), 1 );
    mat->setFrom( *other );
    mRunStandardTest( !geom->getColorArray(),
		      "The material does not attach a deleted shape again" );
    return true;
}


static bool testIndexedSetEmpty()
{
    RefMan<Geometry::IndexedPrimitiveSetImpl> ps =
				new Geometry::IndexedPrimitiveSetImpl;
    const int idxs[] = { 0, 1, 2, 3 };
    ps->set( idxs, 4 );
    mRunStandardTest( ps->size()==4, "The index set has its indices" );
    ps->setEmpty();
    mRunStandardTest( ps->size()==0, "setEmpty empties the index set" );
    return true;
}


static bool testShapes( const char* key )
{
    return testShapeLayout( key ) &&
	testPrimitiveSets<visBase::Lines>( key, "Lines", GL_LINES, true ) &&
	testPrimitiveSets<visBase::TriangleStripSet>( key, "TriangleStripSet",
						GL_TRIANGLE_STRIP, false ) &&
	testPrimitiveSets<visBase::PointSet>( key, "PointSet", GL_POINTS,
					      true ) &&
	testColors( key ) && testTransparency( key ) &&
	testRenderMode( key ) && testAutoNormals( key ) &&
	testPointSize( key ) && testPolyLine( key ) &&
	testPolyLine3D( key ) && testPrimitiveSetCreator() &&
	testMaterialOutlivesShape( key );
}


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Normals> normals;
    RefMan<visBase::TextureCoords> texcoords;
    if ( !testCreate(key,normals,texcoords) ||
	 !testNormalValues(*normals) || !testNormalSetAll(*normals) ||
	 !testNormalTransformation(key,*normals) ||
	 !testTexCoords(key,*texcoords) || !testNormalFixes(key) ||
	 !testIndexedSetEmpty() || !testShapes(key) )
	return 1;

    return 0;
}
