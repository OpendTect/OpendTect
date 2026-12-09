/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgcamera.h"

#include "visosg.h"

#include <osg/Light>
#include <osg/View>


namespace visBase
{

OSGCamera::OSGCamera()
    : Camera(sKeyOSGBackend())
{
    ref();
    oscam_ = new osg::Camera;
    predraw_ = new DrawCB( *this, true );
    postdraw_ = new DrawCB( *this, false );
    oscam_->getOrCreateStateSet()->setGlobalDefaults();
    oscam_->setProjectionResizePolicy( osg::Camera::FIXED );
    oscam_->setPreDrawCallback( predraw_.get() );
    oscam_->setPostDrawCallback( postdraw_.get() );
    OSGNodeBundle::setNode( *this, oscam_.get() );
    unRefNoDelete();
}


OSGCamera::~OSGCamera()
{
}


void OSGCamera::onDraw( bool pre, const osg::RenderInfo& ri ) const
{
    const_cast<OSGCamera*>(this)->notifyDraw( pre, ri );
}


void OSGCamera::setBackgroundColor( const OD::Color& col )
{
    if ( !oscam_ )
	return;

#define mCol(comp) float(col.comp())/255.f
    oscam_->setClearColor( osg::Vec4(mCol(r),mCol(g),mCol(b),1.f) );
#undef mCol
}


OD::Color OSGCamera::getBackgroundColor() const
{
    if ( !oscam_ )
	return OD::Color::NoColor();

    const osg::Vec4 col = oscam_->getClearColor();
    return OD::Color( mNINT32(col.r()*255), mNINT32(col.g()*255),
		      mNINT32(col.b()*255) );
}


void OSGCamera::decompose( osg::Vec3d& trans, osg::Quat& rot,
			   osg::Vec3d& scale ) const
{
    osg::Quat so;
    if ( oscam_ )
	oscam_->getViewMatrix().decompose( trans, rot, scale, so );
}


Coord3 OSGCamera::getTranslation() const
{
    osg::Vec3d trans, scale;
    osg::Quat rot;
    decompose( trans, rot, scale );
    return Conv::to<Coord3>( trans );
}


Coord3 OSGCamera::getScale() const
{
    osg::Vec3d trans, scale;
    osg::Quat rot;
    decompose( trans, rot, scale );
    return Conv::to<Coord3>( scale );
}


void OSGCamera::getRotation( Coord3& vec, double& angle ) const
{
    osg::Vec3d trans, scale, osgvec;
    osg::Quat rot;
    decompose( trans, rot, scale );
    rot.getRotate( angle, osgvec );
    vec = Conv::to<Coord3>( osgvec );
}


void OSGCamera::getLookAtMatrix( Coord3& eye, Coord3& center, Coord3& up ) const
{
    if ( !oscam_ )
	return;

    osg::Vec3d osgeye, osgcenter, osgup;
    oscam_->getViewMatrixAsLookAt( osgeye, osgcenter, osgup );
    eye = Conv::to<Coord3>( osgeye );
    center = Conv::to<Coord3>( osgcenter );
    up = Conv::to<Coord3>( osgup );
}


osg::Camera* OSGCamera::osgCamera() const
{
    return oscam_.get();
}


osg::Camera* OSGCamera::osgCamera( const Camera* cam )
{
    const auto* osgcam = dCast(const OSGCamera*,cam);
    return osgcam ? osgcam->osgCamera() : nullptr;
}


osg::Light* OSGCamera::headlight( const Camera* cam )
{
    osg::Camera* osgcam = osgCamera( cam );
    osg::View* view = osgcam ? osgcam->getView() : nullptr;
    return view ? view->getLight() : nullptr;
}


void OSGCamera::notifyDraw( bool pre, const osg::RenderInfo& ri )
{
    renderinfo_ = &ri;
    if ( pre )
	preDraw.trigger();
    else
	postDraw.trigger();

    renderinfo_ = nullptr;
}

} // namespace visBase


void initVisOSGCamera()
{
    visBase::OSGCamera::initClass();
}
