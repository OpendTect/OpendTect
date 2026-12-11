/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgannot.h"

#include "bufstring.h"
#include "osgnodebundle.h"
#include "string2.h"
#include "visosg.h"

#include <osg/Array>
#include <osg/GL>
#include <osg/PrimitiveSet>
#include <osg/Program>
#include <osg/Shader>
#include <osg/StateAttribute>
#include <osg/StateSet>
#include <osgGeo/Line3>
#include <osgGeo/VolumeTechniques>


namespace visBase
{

OSGAnnotation::OSGAnnotation()
    : Annotation(sKeyOSGBackend())
{
    ref();
    geode_ = new osg::Geode;
    gridlines_ = new osgGeo::OneSideRender;
    box_ = new osg::Geometry;
    box_->setName( "Box" );
    gridlinecoords_ = new osg::Vec3Array;

    osg::StateSet* ss = OSGNodeBundle::stateSet( *this );
    if ( ss )
	ss->setMode( GL_LIGHTING, osg::StateAttribute::OFF );

    osg::ref_ptr<osg::Vec3Array> coords = new osg::Vec3Array( 8 );
    box_->setVertexArray( coords.get() );

    GLubyte indices[] = { 0, 1, 1, 2, 2, 3, 3, 0,
			   4, 5, 5, 6, 6, 7, 7, 4,
			   0, 4, 1, 5, 2, 6, 3, 7 };
    box_->addPrimitiveSet(
	    new osg::DrawElementsUByte( GL_LINES, 24, indices ) );
    geode_->addDrawable( box_ );
    OSGNodeBundleGroup::addChildNode( *this, geode_ );
    applyBox( corners_ );
    unRefNoDelete();
}


OSGAnnotation::~OSGAnnotation()
{
}


void OSGAnnotation::applyBox( const Coord3* corners )
{
    if ( !box_ || !geode_ )
	return;

    auto* verts = dCast(osg::Vec3Array*,box_->getVertexArray());
    if ( !verts )
    {
	verts = new osg::Vec3Array( 8 );
	box_->setVertexArray( verts );
    }

    verts->resize( 8 );
    for ( int idx=0; idx<8; idx++ )
	(*verts)[idx] = Conv::to<osg::Vec3>( corners[idx] );

    box_->dirtyBound();
    box_->dirtyDisplayList();
    geode_->dirtyBound();
}


void OSGAnnotation::applyGridLines( const TypeSet<Coord3>& coords,
				   const TypeSet<int>* faceidxs )
{
    if ( !gridlines_ )
	return;

    for ( int idx=gridlines_->getNumDrawables()-1; idx>=0; idx-- )
	gridlines_->removeDrawable( gridlines_->getDrawable(idx) );

    gridlinecoords_->resize( 0 );
    for ( int idx=0; idx<coords.size(); idx++ )
	gridlinecoords_->push_back( Conv::to<osg::Vec3>(coords[idx]) );

    for ( int idx=0; idx<6; idx++ )
    {
	osg::Geometry* geometry = new osg::Geometry;
	gridlines_->addDrawable( geometry );
	geometry->setVertexArray( gridlinecoords_.get() );
	auto* elems =
	    new osg::DrawElementsUByte( osg::PrimitiveSet::LINES );
	if ( faceidxs )
	{
	    const TypeSet<int>& idxs = faceidxs[idx];
	    for ( int idy=0; idy<idxs.size(); idy++ )
		elems->push_back( sCast(GLubyte,idxs[idy]) );
	}

	geometry->addPrimitiveSet( elems );
	if ( elems->empty() )
	    geometry->removePrimitiveSet( 0 );

	geometry->dirtyDisplayList();
    }

    gridlines_->dirtyBound();
}


void OSGAnnotation::applyGridLinePlane( int idx, const Coord3& origin,
					const Coord3& dir )
{
    if ( !gridlines_ )
	return;

    const osgGeo::Line3 line( Conv::to<osg::Vec3>(origin),
			      Conv::to<osg::Vec3>(dir) );
    gridlines_->setLine( idx, line );
}


void OSGAnnotation::showGridLinesImpl( bool yn )
{
    if ( yn )
	OSGNodeBundleGroup::addChildNode( *this, gridlines_ );
    else
	OSGNodeBundleGroup::removeChildNode( *this, gridlines_ );
}


bool OSGAnnotation::gridLinesShown() const
{
    return OSGNodeBundleGroup::childNodeIndex(*this,gridlines_)!=-1;
}


void OSGAnnotation::enableShading()
{
    if ( !gridlines_ || !osgGeo::RayTracedTechnique::isShadingSupported() )
	return;

    osg::ref_ptr<osg::Program> program = new osg::Program;

    BufferString code =
	"void main(void)\n"
	"{\n"
	"	 gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;"
	"	 gl_FrontColor = gl_FrontMaterial.diffuse;"
	"}\n";

    osg::ref_ptr<osg::Shader> vertexshader =
		new osg::Shader( osg::Shader::VERTEX, code.str() );
    program->addShader( vertexshader.get() );

    const float factor = 1.1f;
    code = "void main(void)\n"
	   "{\n"
	   "    gl_FragDepth = gl_FragCoord.z";

    code.add( " * " ).add( toStringDec(factor,1) );
    code.add( ";\n" );
    code.add( ""
	     "    if ( gl_FragDepth>0.999999 ) gl_FragDepth = 0.999999; \n"
	     "    gl_FragColor.a = gl_FrontMaterial.diffuse.a;\n"
	     "    gl_FragColor.rgb = gl_Color.rgb;\n"
	     "}\n" );

    osg::ref_ptr<osg::Shader> fragmentshader =
		new osg::Shader( osg::Shader::FRAGMENT, code.str() );
    program->addShader( fragmentshader.get() );

    gridlines_->getOrCreateStateSet()->setAttributeAndModes( program.get() );
}

} // namespace visBase
