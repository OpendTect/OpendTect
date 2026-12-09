/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 visBase::Normals and visBase::TextureCoords keep their logic in visBase and
 store their values through array functions of the backend. Checks that the
 OSG backend makes OSGNormals and OSGTextureCoords and that the OSG arrays
 follow the visBase calls. No viewer, no GPU.

-*/

#include "testprog.h"

#include "osgnormals.h"
#include "osgtexturecoords.h"
#include "stringview.h"
#include "visbackend.h"
#include "vistransform.h"

#include "moddepmgr.h"
#include "thread.h"

#include <osg/Array>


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
	 !testTexCoords(key,*texcoords) )
	return 1;

    return 0;
}
