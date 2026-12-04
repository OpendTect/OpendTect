/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdataobject.h"
#include "visdragger.h"
#include "visosg.h"
#include "visevent.h"
#include <osg/Switch>
#include <osgGeo/Draggers>
#include <osg/Material>
#include <osg/MatrixTransform>
#include <osg/AutoTransform>
#include <osg/ShapeDrawable>
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/LineWidth>
#include <osgManipulator/Projector>

mCreateFactoryEntry( visBase::Dragger );

namespace visBase
{
class DraggerCallbackHandler : public osgManipulator::DraggerCallback
{
public:
    DraggerCallbackHandler( DraggerBase& dragger )
	: dragger_( dragger )
    {}

    using		osgManipulator::DraggerCallback::receive;
    bool		receive(const osgManipulator::MotionCommand&) override;

protected:

    void		constrain();

    DraggerBase&	dragger_;
    osg::Matrix		startmatrix_;
};



bool DraggerCallbackHandler::receive( const osgManipulator::MotionCommand& cmd )
{
    if ( cmd.getStage()==osgManipulator::MotionCommand::START )
    {
	startmatrix_ = dragger_.osgdragger_->getMatrix();
	dragger_.notifyStart();
    }
    else if ( cmd.getStage()==osgManipulator::MotionCommand::MOVE )
    {
	constrain();
	dragger_.notifyMove();
    }
    else if ( cmd.getStage()==osgManipulator::MotionCommand::FINISH )
    {
	dragger_.notifyStop();
	if ( startmatrix_ != dragger_.osgdragger_->getMatrix() )
	    dragger_.changed.trigger();
    }

    return true;
}


void DraggerCallbackHandler::constrain()
{
    Coord3 pos;
    osg::Vec3d osgpos = dragger_.osgdragger_->getMatrix().getTrans();
    mVisTrans::transformBack( dragger_.displaytrans_.ptr(),
			      Conv::to<Coord3>(osgpos), pos );

    for ( int dim=0; dim<3; dim++ )
    {
	if ( !mIsUdf(dragger_.spaceranges_[dim].start_) &&
	     dragger_.spaceranges_[dim].start_>pos[dim] )
	{
	    pos[dim] = dragger_.spaceranges_[dim].start_;
	}
	if ( !mIsUdf(dragger_.spaceranges_[dim].stop_) &&
	     dragger_.spaceranges_[dim].stop_<pos[dim] )
	{
	    pos[dim] = dragger_.spaceranges_[dim].stop_;
	}
    }

    Coord3 osgposc;
    mVisTrans::transform( dragger_.displaytrans_.ptr(), pos, osgposc );
    osgpos = Conv::to<osg::Vec3d>( osgposc );
    osg::Matrix mat = dragger_.osgdragger_->getMatrix();
    mat.setTrans( osgpos );
    dragger_.osgdragger_->setMatrix( mat );
}


DraggerBase::DraggerBase( const char* backendkey )
    : DataObject( backendkey )
    , started(this)
    , motion(this)
    , finished(this)
    , changed(this)
    , osgroot_(new osg::Group)
{
    OSGDataObject::setNode(*this,  osgroot_ );
    setPickable( true );

    for ( int dim=0; dim<3; dim++ )
	spaceranges_[dim].setUdf();
}


DraggerBase::~DraggerBase()
{
    unRefOsgPtr( cbhandler_ );
    osgdragger_->removeDraggerCallback( cbhandler_ );
    unRefOsgPtr( osgdragger_ );
}


void DraggerBase::initDragger( osgManipulator::Dragger* d )
{
    if ( osgdragger_ && cbhandler_ )
	osgdragger_->removeDraggerCallback( cbhandler_ );

    unRefOsgPtr( osgdragger_ );
    unRefAndNullOsgPtr( cbhandler_ );
    osgdragger_ = d;
    refOsgPtr( osgdragger_ );

    if ( osgdragger_ )
    {
	osgroot_->removeChildren( 0, osgroot_->getNumChildren() );
	osgroot_->addChild( osgdragger_ );

	cbhandler_ = new DraggerCallbackHandler( *this );
	refOsgPtr( cbhandler_ );
	osgdragger_->setHandleEvents(true);
	osgdragger_->addDraggerCallback( cbhandler_ );
	osgdragger_->setIntersectionMask( cDraggerIntersecTraversalMask() );
    }
}


void DraggerBase::handleEvents( bool yn )
{
    if ( osgdragger_ ) osgdragger_->setHandleEvents( yn );
}


bool DraggerBase::isHandlingEvents() const
{
    return osgdragger_ ? osgdragger_->getHandleEvents() : true;
}


void Dragger::setDraggerType( Type tp )
{
    if ( tp==Translate1D )
    {
	osgGeo::Translate1DDragger* dragger = new osgGeo::Translate1DDragger;
	dragger->setInactivationModKeyMask( sCast(unsigned int,~0) );
	initDragger( dragger );
	is2dtranslate_ = false;
    }
    else if ( tp==Translate2D )
    {
	osgGeo::Translate2DDragger* dragger = new osgGeo::Translate2DDragger;
	dragger->setInactivationModKeyMask( sCast(unsigned int,~0) );
	initDragger( dragger );
	is2dtranslate_ = true;
    }
    else if ( tp==Translate3D || tp==Scale3D )
    {
	pErrMsg("Not impl");
    }
}


void Dragger::updateDragger( bool ismarkershape )
{
    ismarkershape_ = ismarkershape;
    osgdragger_->removeChildren( 0 , osgdragger_->getNumChildren() );

    if ( ismarkershape && inactiveshape_ )
	osgdragger_->addChild( inactiveshape_.ptr() );
    else
	osgdragger_->addChild( createDefaultDraggerGeometry() );
    setScaleAndTranslation();
}


void Dragger::setPos( const Coord3& pos )
{
    if ( !osgdragger_ ) return;
    Coord3 newpos;
    mVisTrans::transform( displaytrans_.ptr(), pos, newpos );
    markerpos_ = newpos;
    updateDragger( true );
}


void Dragger::setScaleAndTranslation( bool move )
{
    const float scale = ismarkershape_ ? 1.0f : draggersizescale_;

    osg::Vec3 trans;
    if ( !move )
	trans = Conv::to<osg::Vec3>( markerpos_ );
    else
	trans = osgdragger_->getMatrix().getTrans();

    osgdragger_->setMatrix( osg::Matrix::scale(scale, scale, scale ) *
	osg::Matrix::rotate( M_PI_2, osg::Vec3(1,0,0) ) *
	osg::Matrix::rotate( rotangle_, Conv::to<osg::Vec3>(rotation_) ) *
	osg::Matrix::translate( Conv::to<osg::Vec3>( trans ) ) );
}


Coord3 Dragger::getPos() const
{
    if ( !osgdragger_ )
	return Coord3( 0, 0, 0 );

    osg::Vec3d pos = osgdragger_->getMatrix().getTrans();
    Coord3 coord;
    mVisTrans::transformBack( displaytrans_.ptr(), Conv::to<Coord3>(pos),
			      coord );
    return coord;
}


osg::MatrixTransform* Dragger::createDefaultDraggerGeometry()
{
    return createTranslateDefaultGeometry();
}


osg::MatrixTransform* Dragger::createTranslateDefaultGeometry()
{
    // Create a line.
    osg::ref_ptr<osg::Geode> linegeode = new osg::Geode;
    {
	osg::ref_ptr<osg::Geometry> geometry = new osg::Geometry();
	osg::ref_ptr<osg::Vec3Array> vertices = new osg::Vec3Array( 2 );
	(*vertices)[0] = osg::Vec3( 0.0f,0.0f,-0.5f );
	(*vertices)[1] = osg::Vec3( 0.0f,0.0f,0.5f );
	geometry->setVertexArray( vertices );

	osg::ref_ptr<osg::Vec4Array> colors = new osg::Vec4Array;
	colors->push_back( Conv::to<osg::Vec4>(arrowcolor_) );
	geometry->setColorArray( colors );
	geometry->setColorBinding( osg::Geometry::BIND_OVERALL );

	geometry->addPrimitiveSet(
	    new osg::DrawArrays(osg::PrimitiveSet::LINES,0,2) );
	linegeode->addDrawable( geometry );
    }

    // Turn off lighting for line and set line width.
    osg::LineWidth* linewidth = new osg::LineWidth();
    linewidth->setWidth(4.0f);
    linegeode->getOrCreateStateSet()->setAttributeAndModes(
	linewidth, osg::StateAttribute::ON);
    linegeode->getOrCreateStateSet()->setMode(
	GL_LIGHTING,osg::StateAttribute::OFF);

    osg::ref_ptr<osg::Geode> geode = new osg::Geode;
    osg::ref_ptr<osg::Material> material = new osg::Material;
    material->setDiffuse( osg::Material::FRONT_AND_BACK,
			  Conv::to<osg::Vec4>(arrowcolor_) );
    geode->getOrCreateStateSet()->setAttribute( material );

    // Create left cone.
    {
	osg::Cone* cone = new osg::Cone ( osg::Vec3(0.0f, 0.0f, -0.5f),
	    4*defaultdraggergeomsize_, 0.2 );
	osg::Quat rotation; rotation.makeRotate(
	    osg::Vec3(0.0f,0.0f,-1.0f), osg::Vec3( 0.0f, 0.0f, 1.0f) );
	cone->setRotation( rotation );
	osg::ShapeDrawable* conedrawble = new osg::ShapeDrawable( cone );
	osg::TessellationHints* hint = new osg::TessellationHints;
	hint->setDetailRatio( 0.8 );
	conedrawble->setTessellationHints( hint );
	geode->addDrawable( conedrawble ) ;
    }

    // Create right cone.
    {
	osg::Cone* cone = new osg::Cone (
	    osg::Vec3( 0.0f, 0.0f, 0.5f ), 4*defaultdraggergeomsize_, 0.2 );
	osg::ShapeDrawable* conedrawble = new osg::ShapeDrawable( cone );
	osg::TessellationHints* hint = new osg::TessellationHints;
	hint->setDetailRatio( 0.8 );
	conedrawble->setTessellationHints( hint );
	geode->addDrawable( conedrawble ) ;
    }

    // Create an invisible cylinder for picking the line.
    {
	osg::Cylinder* cylinder = new osg::Cylinder (
	    osg::Vec3( 0.0f,0.0f,0.0f ), 0.015f, 1.0f );
	osg::Drawable* drawable = new osg::ShapeDrawable( cylinder );
	osgManipulator::setDrawableToAlwaysCull( *drawable );
	geode->addDrawable( drawable );
    }

    geode->getOrCreateStateSet()->setMode(GL_NORMALIZE,osg::StateAttribute::ON);

    // MatrixTransform to rotate the geometry according to the normal of the
    // plane.
    osg::MatrixTransform* xform = new osg::MatrixTransform;
    // Create an arrow in the X axis.
    {
	osg::MatrixTransform* arrow = new osg::MatrixTransform;
	arrow->addChild( linegeode );
	arrow->addChild( geode );

	// Rotate X-axis arrow appropriately.
	osg::Quat rotation; rotation.makeRotate(
	    osg::Vec3( 1.0f, 0.0f, 0.0f ), osg::Vec3( 0.0f, 0.0f, 1.0f ) );
	arrow->setMatrix( osg::Matrix( rotation ) );

	xform->addChild( arrow );
    }

    if ( is2dtranslate_ )
    // Create an arrow in the Z axis.
    {
	osg::Group* arrow = new osg::Group;
	arrow->addChild( linegeode );
	arrow->addChild( geode );
	xform->addChild( arrow );
    }

    // Rotate the xform so that the geometry lies on the plane.
    {
	osg::ref_ptr<osgManipulator::PlaneProjector >projector =
	    new osgManipulator::PlaneProjector( osg::Plane( 0.0,1.0,0.0,0.0 ) );
	osg::Vec3 normal = projector->getPlane().getNormal();
	normal.normalize();
	osg::Quat rotation; rotation.makeRotate(
	    osg::Vec3( 0.0f, 1.0f, 0.0f ), normal );
	xform->setMatrix( osg::Matrix( rotation ) );
    }

    return xform;
}


} // namespace visBase
