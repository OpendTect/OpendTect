/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgtransform.h"

#include "osgdataobject.h"
#include "visosg.h"

#include <cmath>

#include <osg/StateAttribute>


namespace visBase
{

OSGTransformation::OSGTransformation()
    : DataObject(sKeyOSGBackend())
    , DataObjectGroup(sKeyOSGBackend())
    , Transformation(sKeyOSGBackend())
    , OSGDataObjectGroup(sKeyOSGBackend())
    , node_(new osg::MatrixTransform)
    , curscale_(1,1,1)
    , curtrans_(0,0,0)
    , currot_(0,0,0,1)
    , curso_(0,0,0,1)
{
    ref();
    setGroup( node_.get() );
    reset();
    unRefNoDelete();
}


OSGTransformation::~OSGTransformation()
{
}


void OSGTransformation::reset()
{
    curtrans_.set( 0, 0, 0 );
    currot_.set( 0, 0, 0, 1 );
    curso_.set( 0, 0, 0, 1 );
    curscale_.set( 1, 1, 1 );
    if ( node_ )
	node_->setMatrix( osg::Matrix::identity() );

    requestSingleRedraw();
}


Transformation& OSGTransformation::operator*=( const Transformation& nt )
{
    mDynamicCastGet(const OSGTransformation*,other,&nt)
    if ( node_ && other && other->node_ )
    {
	node_->setMatrix( node_->getMatrix() * other->node_->getMatrix() );
	requestSingleRedraw();
    }

    return *this;
}


void OSGTransformation::setA( double a11, double a12, double a13, double a14,
			      double a21, double a22, double a23, double a24,
			      double a31, double a32, double a33, double a34,
			      double a41, double a42, double a43, double a44 )
{
    if ( !node_ )
	return;

    node_->setMatrix( osg::Matrix(
			a11, a21, a31, a41,
			a12, a22, a32, a42,
			a13, a23, a33, a43,
			a14, a24, a34, a44 ) );
    node_->getMatrix().decompose( curtrans_, currot_, curscale_, curso_ );
    updateNormalization();
}


void OSGTransformation::updateMatrix()
{
    if ( !node_ )
	return;

    osg::Matrix mat = osg::Matrix::scale( curscale_ );
    if ( !curso_.zeroRotation() )
    {
	mat.preMult( osg::Matrix::inverse(osg::Matrix::rotate(curso_)) );
	mat *= osg::Matrix::rotate( curso_ );
    }

    mat *= osg::Matrix::rotate( currot_ );
    mat *= osg::Matrix::translate( curtrans_ );
    node_->setMatrix( mat );
    requestSingleRedraw();
}


void OSGTransformation::updateNormalization()
{
    if ( !node_ )
	return;

    const double eps = 1e-5;
    const osg::Vec3d scl = node_->getMatrix().getScale();
    if ( node_->getStateSet() )
    {
	node_->getStateSet()->removeMode( GL_NORMALIZE );
	node_->getStateSet()->removeMode( GL_RESCALE_NORMAL );
    }

    if ( fabs(scl.x()-scl.y())>eps || fabs(scl.y()-scl.z())>eps ||
	 fabs(scl.z()-scl.x())>eps )
	node_->getOrCreateStateSet()->setMode( GL_NORMALIZE,
						osg::StateAttribute::ON );
    else if ( fabs(scl.x()-1.)>eps || fabs(scl.y()-1.)>eps ||
	      fabs(scl.z()-1.)>eps )
	node_->getOrCreateStateSet()->setMode( GL_RESCALE_NORMAL,
						osg::StateAttribute::ON );

    requestSingleRedraw();
}


void OSGTransformation::setMatrix( const Coord3& trans, const Coord3& rotvec,
				   double rotangle, const Coord3& scl )
{
    curtrans_ = Conv::to<osg::Vec3d>( trans );
    currot_ = osg::Quat( rotangle, Conv::to<osg::Vec3d>(rotvec) );
    curscale_ = Conv::to<osg::Vec3d>( scl );
    curso_.set( 0, 0, 0, 1 );
    updateMatrix();
    updateNormalization();
}


void OSGTransformation::setTranslation( const Coord3& vec )
{
    curtrans_ = Conv::to<osg::Vec3d>( vec );
    updateMatrix();
}


void OSGTransformation::setRotation( const Coord3& vec, double angle )
{
    currot_ = osg::Quat( angle, Conv::to<osg::Vec3d>(vec) );
    updateMatrix();
}


void OSGTransformation::setScale( const Coord3& vec )
{
    curscale_ = Conv::to<osg::Vec3d>( vec );
    updateMatrix();
    updateNormalization();
}


void OSGTransformation::setScaleOrientation( const Coord3& vec, double angle )
{
    curso_ = osg::Quat( angle, Conv::to<osg::Vec3d>(vec) );
    updateMatrix();
}


Coord3 OSGTransformation::getTranslation() const
{
    return Conv::to<Coord3>( curtrans_ );
}


Coord3 OSGTransformation::getScale() const
{
    return Conv::to<Coord3>( curscale_ );
}


void OSGTransformation::getRotation( Coord3& vec, double& angle ) const
{
    osg::Vec3d osgvec;
    currot_.getRotate( angle, osgvec );
    vec = Conv::to<Coord3>( osgvec );
}


void OSGTransformation::setAbsoluteReferenceFrame()
{
    if ( node_ )
	node_->setReferenceFrame( osg::Transform::ABSOLUTE_RF );
}


#define mAbs3 to[0]=fabs(to[0]); to[1]=fabs(to[1]); to[2]=fabs(to[2]);

#define mXform( func, mat, post, postproc ) \
void OSGTransformation::func( Coord3& to ) const \
{ \
    to = Conv::to<Coord3>( node_->mat().preMult( Conv::to<osg::Vec3d>(to) ) \
			   post ); \
    postproc; \
} \
void OSGTransformation::func( const Coord3& inp, Coord3& to ) const \
{ \
    to = Conv::to<Coord3>( node_->mat().preMult( Conv::to<osg::Vec3d>(inp) ) \
			   post ); \
    postproc; \
}

mXform( transform, getMatrix, , )
mXform( transformBack, getInverseMatrix, , )
mXform( transformDir, getMatrix, -node_->getMatrix().getTrans(), )
mXform( transformBackDir, getInverseMatrix,
	-node_->getInverseMatrix().getTrans(), )
mXform( transformSize, getMatrix, -node_->getMatrix().getTrans(), mAbs3 )
mXform( transformBackSize, getInverseMatrix,
	-node_->getInverseMatrix().getTrans(), mAbs3 )
mXform( transformNormal, getInverseMatrix,
	-node_->getInverseMatrix().getTrans(), )
mXform( transformBackNormal, getMatrix, -node_->getMatrix().getTrans(), )

#undef mXform
#undef mAbs3

} // namespace visBase
