/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgboxdragger.h"

#include "dragcontroller.h"
#include "mouseevent.h"
#include "osgnodebundle.h"
#include "survinfo.h"
#include "visosg.h"
#include "vistransform.h"

#include <osg/CullFace>
#include <osg/Geode>
#include <osg/Material>
#include <osg/ShapeDrawable>
#include <osg/Version>
#include <osgGA/GUIEventAdapter>
#include <osgGeo/TabBoxDragger>
#include <osgManipulator/Dragger>
#include <osgManipulator/TabPlaneDragger>
#include <osgManipulator/TranslatePlaneDragger>
#include <osgManipulator/Scale1DDragger>
#include <osgManipulator/Scale2DDragger>
#include <osgManipulator/Command>


namespace visBase
{

class BoxDraggerCallbackHandler : public osgManipulator::DraggerCallback
{
public:
				BoxDraggerCallbackHandler(
				    OSGBoxDragger& dragger )
				    : dragger_( dragger )
				    , dodragcontrol_(false)
				{}

    using		osgManipulator::DraggerCallback::receive;
    bool		receive(const osgManipulator::MotionCommand&) override;

protected:

    void		adjustPolygonOffset(bool start);
    void		constrain(Coord3 center,Coord3 scale,bool translated);
    void		initDragControl();
    void		applyDragControl(Coord3& displacement);

    OSGBoxDragger&	dragger_;
    osg::Matrix		initialosgmatrix_;
    Coord3		initialcenter_;

    DragController	dragcontroller_;
    double		maxdragdist_;
    bool		dodragcontrol_;
};


bool BoxDraggerCallbackHandler::receive(
				    const osgManipulator::MotionCommand& cmd )
{
    if ( cmd.getStage()==osgManipulator::MotionCommand::START )
    {
	initialosgmatrix_ = dragger_.osgboxdragger_->getMatrix();
	initialcenter_ = dragger_.center();
    }

    const auto* s1d = dCast( const osgManipulator::Scale1DCommand*, &cmd );
    const auto* s2d = dCast( const osgManipulator::Scale2DCommand*, &cmd );
    const auto* translatedinline =
	    dCast( const osgManipulator::TranslateInLineCommand*, &cmd );
    const auto* translatedinplane =
	    dCast( const osgManipulator::TranslateInPlaneCommand*, &cmd );

    if ( !dragger_.useindepthtransforresize_ )
	translatedinline = nullptr;

    if ( !s1d && !s2d && !translatedinline && !translatedinplane )
    {
	dragger_.osgboxdragger_->setMatrix( initialosgmatrix_ );
	return true;
    }

    if ( cmd.getStage()==osgManipulator::MotionCommand::START )
    {
	initDragControl();
	adjustPolygonOffset( true );
	dragger_.started.trigger();
    }
    else if ( cmd.getStage()==osgManipulator::MotionCommand::MOVE )
    {
	Coord3 scale = dragger_.width();
	Coord3 center = dragger_.center();
	if ( translatedinline )
	{
	    // transform box displacement into push/pull of manipulated plane
	    Coord3 displacement = center - initialcenter_;
	    applyDragControl( displacement );
	    center = initialcenter_ + 0.5*displacement;

	    if ( dragger_.osgboxdragger_->getEventHandlingTabPlaneIdx()%2 )
		displacement = -displacement;
	    if ( !dragger_.isRightHandSystem() )
		displacement.z_ = -displacement.z_;

	    scale += displacement;
	}

	constrain( center, scale, translatedinplane );
	dragger_.motion.trigger();
    }
    else if ( cmd.getStage()==osgManipulator::MotionCommand::FINISH )
    {
	adjustPolygonOffset( false );
	dragger_.finished.trigger();
	if ( initialosgmatrix_ != dragger_.osgboxdragger_->getMatrix() )
	    dragger_.changed.trigger();
    }

    return true;
}


void BoxDraggerCallbackHandler::adjustPolygonOffset( bool start )
{
    for ( int idx=dragger_.osgboxdragger_->getNumDraggers()-1; idx>=0; idx-- )
    {
	auto* tpd = dCast( osgManipulator::TabPlaneDragger*,
			   dragger_.osgboxdragger_->getDragger(idx) );
	if ( !tpd )
	    continue;

	for ( int idy=tpd->getNumDraggers()-1; idy>=0; idy-- )
	{
	    auto* planedragger =
		    dCast( osgManipulator::TranslatePlaneDragger*,
			   tpd->getDragger(idy) );
	    if ( !planedragger )
		continue;

	    osg::StateSet* ss = planedragger->getTranslate2DDragger()
					    ->getOrCreateStateSet();

	    if ( !start )
		ss->removeAttribute( osg::StateAttribute::POLYGONOFFSET );
	    else if ( !ss->getAttribute(osg::StateAttribute::POLYGONOFFSET) )
	    {
		ss->setAttributeAndModes(
		    new osg::PolygonOffset(0.0,0.0),
		    osg::StateAttribute::PROTECTED | osg::StateAttribute::ON );
	    }
	}
    }
}


void BoxDraggerCallbackHandler::constrain( Coord3 center, Coord3 scale,
					   bool translated )
{
    for ( int dim=0; dim<3; dim++ )
    {
	if ( dragger_.spaceranges_[dim].width(false) > 0.0 )
	{
	    double diff = center[dim] - 0.5*scale[dim] -
			  dragger_.spaceranges_[dim].start_;
	    if ( diff < 0.0 )
	    {
		center[dim] -= translated ? diff : 0.5*diff;
		if ( !translated )
		    scale[dim] += diff;
	    }

	    diff = center[dim] + 0.5*scale[dim] -
		   dragger_.spaceranges_[dim].stop_;
	    if ( diff > 0.0 )
	    {
		center[dim] -= translated ? diff : 0.5*diff;
		if ( !translated )
		    scale[dim] -= diff;
	    }
	}

	if ( !translated && dragger_.widthranges_[dim].width(false)>0.0 )
	{
	    double diff = scale[dim] - dragger_.widthranges_[dim].start_;
	    if ( diff < 0 )
	    {
		if ( center[dim] < initialcenter_[dim] )
		    center[dim] -= 0.5*diff;
		else
		    center[dim] += 0.5*diff;

		scale[dim] -= diff;
	    }

	    diff = scale[dim] - dragger_.widthranges_[dim].stop_;
	    if ( diff > 0 )
	    {
		if ( center[dim] > initialcenter_[dim] )
		    center[dim] -= 0.5*diff;
		else
		    center[dim] += 0.5*diff;

		scale[dim] -= diff;
	    }
	}
    }

    dragger_.setMatrix( scale, center );
}


#define mGetEventHandlingTabPlaneInfo( tpd, dim, sense, mousepos ) \
    const osgGeo::TabPlaneDragger* tpd = \
			dragger_.osgboxdragger_->getEventHandlingTabPlane(); \
    if ( !tpd ) return; \
\
    const int tpidx = dragger_.osgboxdragger_->getEventHandlingTabPlaneIdx(); \
    const int dim = ((tpidx/2)+1) % 3; \
    int sense = tpidx%2 ? -1 : 1; \
    if ( dim==2 && !SI().isRightHandSystem() ) \
	sense = -sense; \
\
    const Coord mousepos = Conv::to<Coord>( tpd->getPositionOnScreen() );


void BoxDraggerCallbackHandler::initDragControl()
{
    if ( !dodragcontrol_ )
    {
	for ( int idx=0; idx<3; idx++ )
	{
	    if ( dragger_.dragctrlspacing_[idx].isUdf() )
		return;
	}

	dodragcontrol_ = true;
    }

    mGetEventHandlingTabPlaneInfo( tpd, dim, sense, mousepos );

    const double scalefactor = dragger_.dragctrlspacing_[dim].step_;
    const Coord3 dragdir( dim==0, dim==1, dim==2 );
    dragcontroller_.init( mousepos, scalefactor, dragdir );
    maxdragdist_ = mUdf(double);

    const bool frontalview = tpd->getPlaneNormalAngleToCamera() < M_PI/18.0;

    Coord screendragprojvec = Conv::to<Coord>( frontalview ?
				    tpd->getUpwardPlaneAxisProjOnScreen() :
				    tpd->getPlaneNormalProjOnScreen() );

    if ( screendragprojvec.sqAbs() )
    {
	screendragprojvec /= screendragprojvec.sqAbs();

	const float dragdepth = dragger_.dragctrlspacing_[dim].width();
	screendragprojvec *= sense * fabs(dragdepth) / scalefactor;
	dragcontroller_.dragInScreenSpace( frontalview, screendragprojvec );
    }
}


void BoxDraggerCallbackHandler::applyDragControl( Coord3& displacement )
{
    if ( !dodragcontrol_ )
	return;

    mGetEventHandlingTabPlaneInfo( tpd, dim, sense, mousepos );
    dragcontroller_.transform( displacement, mousepos, maxdragdist_ );

    const float width = dragger_.width()[dim];
    double maxboxdragdist = dragger_.widthranges_[dim].stop_ - width;
    double offset = 0.5 * width;

    if ( sense*displacement[dim] < 0.0 )
    {
	maxboxdragdist = width - dragger_.widthranges_[dim].start_;
	offset = -offset;
    }

    maxdragdist_ = mMIN( maxboxdragdist,
			 dragger_.spaceranges_[dim].stop_
			 - initialcenter_[dim] - offset );

    if ( displacement[dim] < 0.0 )
    {
	maxdragdist_ = -1 * mMIN( maxboxdragdist,
				  initialcenter_[dim]
				  - dragger_.spaceranges_[dim].start_
				  - offset );
    }
}


OSGBoxDragger::OSGBoxDragger()
    : BoxDragger(sKeyOSGBackend())
{
    ref();
    osgboxdragger_ = new osgGeo::TabBoxDragger( 12.0 );
    OSGNodeBundle::setNode( *this, osgboxdragger_ );
    osgboxdragger_->setupDefaultGeometry();
    osgboxdragger_->setHandleEvents( true );

    osgcallbackhandler_ = new BoxDraggerCallbackHandler( *this );
    osgboxdragger_->addDraggerCallback( osgcallbackhandler_ );

    showScaleTabs( true );

    osgboxdragger_->getOrCreateStateSet()->setAttributeAndModes(
		    new osg::PolygonOffset(-1.0,-1.0),
		    osg::StateAttribute::PROTECTED | osg::StateAttribute::ON );

#if OSG_MIN_VERSION_REQUIRED(3,1,3)
    osgboxdragger_->setIntersectionMask( cDraggerIntersecTraversalMask() );
    osgboxdragger_->setActivationMouseButtonMask(
				osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON |
				osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON );
#endif

    osgboxdragger_->getOrCreateStateSet()->setRenderingHint(
					    osg::StateSet::TRANSPARENT_BIN );

    osg::ref_ptr<osg::Geode> geode = new osg::Geode;
    osgdraggerbox_ = new osg::ShapeDrawable;
    osgdraggerbox_->setShape( new osg::Box(osg::Vec3(0.0,0.0,0.0), 1.0) );

    geode->addDrawable( osgdraggerbox_ );
    geode->getOrCreateStateSet()->setMode( GL_BLEND, osg::StateAttribute::ON );
    geode->getStateSet()->setMode( GL_LIGHTING, osg::StateAttribute::OFF );
    geode->getStateSet()->setAttributeAndModes(
		    new osg::PolygonOffset(1.0,1.0),
		    osg::StateAttribute::PROTECTED | osg::StateAttribute::ON );
    geode->getStateSet()->setRenderingHint( osg::StateSet::TRANSPARENT_BIN );
    geode->setNodeMask( Math::SetBits( geode->getNodeMask(),
			    cDraggerIntersecTraversalMask(), false ) );

    osg::ref_ptr<osg::CullFace> cullface = new osg::CullFace;
    cullface->setMode( osg::CullFace::FRONT );
    geode->getStateSet()->setAttributeAndModes( cullface,
						osg::StateAttribute::ON );

    osgboxdragger_->getOrCreateStateSet()->setAttributeAndModes(
	new osg::Material(),
	osg::StateAttribute::PROTECTED|osg::StateAttribute::ON);
    osgboxdragger_->addChild( geode );

    showDraggerBorder( true );

    for ( int dim=0; dim<3; dim++ )
	dragctrlspacing_[dim].setUdf();

    unRefNoDelete();
}


OSGBoxDragger::~OSGBoxDragger()
{
    osgboxdragger_->removeDraggerCallback( osgcallbackhandler_ );
}


void OSGBoxDragger::setMatrix( const Coord3& worldscale,
			       const Coord3& worldtrans )
{
    Coord3 scalec, transc;
    mVisTrans::transformSize( transform_.ptr(), worldscale, scalec );
    mVisTrans::transform( transform_.ptr(), worldtrans, transc );
    const osg::Vec3d scale = Conv::to<osg::Vec3d>( scalec );
    const osg::Vec3d trans = Conv::to<osg::Vec3d>( transc );

    osg::Matrix mat;
    mat *= osg::Matrix::scale( scale );
    mat *= osg::Matrix::translate( trans );
    osgboxdragger_->setMatrix( mat );
}


void OSGBoxDragger::applyBoxTransparency( float transparency )
{
    osgdraggerbox_->setColor( osg::Vec4(0.7,0.7,0.7,1.0-transparency) );
}


void OSGBoxDragger::applyScaleTabs( bool yn )
{
    const float tabopacity = yn ? 1.0f : 0.0f;

    for ( int idx=osgboxdragger_->getNumDraggers()-1; idx>=0; idx-- )
    {
	auto* tpd = dCast( osgManipulator::TabPlaneDragger*,
			   osgboxdragger_->getDragger(idx) );
	if ( !tpd )
	    continue;

	for ( int idy=tpd->getNumDraggers()-1; idy>=0; idy-- )
	{
	    osgManipulator::Dragger* dragger = tpd->getDragger( idy );
	    auto* s1dd = dCast( osgManipulator::Scale1DDragger*, dragger );
	    if ( s1dd )
	    {
		s1dd->setColor( osg::Vec4(0.0,0.7,0.0,tabopacity) );
		s1dd->setPickColor( osg::Vec4(0.0,1.0,0.0,tabopacity) );
	    }
	    auto* s2dd = dCast( osgManipulator::Scale2DDragger*, dragger );
	    if ( s2dd )
	    {
		s2dd->setColor( osg::Vec4(0.0,0.7,0.0,tabopacity) );
		s2dd->setPickColor( osg::Vec4(0.0,1.0,0.0,tabopacity) );
	    }
	}
    }
}


Coord3 OSGBoxDragger::centerImpl() const
{
    Coord3 trans;
    mVisTrans::transformBack( transform_.ptr(),
			      Conv::to<Coord3>(osgboxdragger_->getMatrix()
								.getTrans()),
			      trans );
    return trans;
}


Coord3 OSGBoxDragger::widthImpl() const
{
    Coord3 scale;
    mVisTrans::transformBackSize( transform_.ptr(),
				  Conv::to<Coord3>(osgboxdragger_->getMatrix()
								.getScale()),
				  scale );
    return scale;
}


void OSGBoxDragger::applyDraggerBorder( bool yn )
{
    const float borderopacity = yn ? 1.0f : 0.0f;
    for ( int idx=osgboxdragger_->getNumDraggers()-1; idx>=0; idx-- )
    {
	auto* tpd = dCast( osgManipulator::TabPlaneDragger*,
			   osgboxdragger_->getDragger(idx) );
	if ( !tpd )
	    continue;

	for ( int idy=tpd->getNumDraggers()-1; idy>=0; idy-- )
	{
	    auto* planedragger =
		    dCast( osgManipulator::TranslatePlaneDragger*,
			   tpd->getDragger(idy) );
	    if ( !planedragger )
		continue;

	    const osg::Vec4 col( 0.5f, 0.5f, 0.5f, borderopacity );
	    if ( col != planedragger->getTranslate2DDragger()->getColor() )
		planedragger->getTranslate2DDragger()->setColor( col );

	    const osg::Vec4 pickcol( 1.0f, 1.0f, 1.0f, borderopacity );
	    if ( pickcol !=
		 planedragger->getTranslate2DDragger()->getPickColor() )
		planedragger->getTranslate2DDragger()->setPickColor( pickcol );
	}
    }
}


bool OSGBoxDragger::draggerBorderShown() const
{
    for ( int idx=osgboxdragger_->getNumDraggers()-1; idx>=0; idx-- )
    {
	auto* tpd = dCast( osgManipulator::TabPlaneDragger*,
			   osgboxdragger_->getDragger(idx) );
	if ( !tpd )
	    continue;

	for ( int idy=tpd->getNumDraggers()-1; idy>=0; idy-- )
	{
	    auto* planedragger =
		    dCast( osgManipulator::TranslatePlaneDragger*,
			   tpd->getDragger(idy) );
	    if ( planedragger )
		return planedragger->getTranslate2DDragger()->getColor()[3];
	}
    }

    return false;
}


void OSGBoxDragger::applyPlaneTransDragKeys( bool depth, int ns )
{
    int mask = osgGA::GUIEventAdapter::NONE;

    if ( ns & OD::ControlButton )
	mask |= osgGA::GUIEventAdapter::MODKEY_CTRL;
    if ( ns & OD::ShiftButton )
	mask |= osgGA::GUIEventAdapter::MODKEY_SHIFT;
    if ( ns & OD::AltButton )
	mask |= osgGA::GUIEventAdapter::MODKEY_ALT;

    if ( depth )
	osgboxdragger_->set1DTranslateModKeyMaskOfPlanes( mask );
    else
	osgboxdragger_->set2DTranslateModKeyMaskOfPlanes( mask );
}


int OSGBoxDragger::planeTransDragKeys( bool depth ) const
{
    const int mask = depth ? osgboxdragger_->get1DTranslateModKeyMaskOfPlanes()
			   : osgboxdragger_->get2DTranslateModKeyMaskOfPlanes();

    int state = OD::NoButton;

    if ( mask & osgGA::GUIEventAdapter::MODKEY_CTRL )
	state |= OD::ControlButton;

    if ( mask & osgGA::GUIEventAdapter::MODKEY_SHIFT )
	state |= OD::ShiftButton;

    if ( mask & osgGA::GUIEventAdapter::MODKEY_ALT )
	state |= OD::AltButton;

    return sCast(OD::ButtonState,state);
}

} // namespace visBase
