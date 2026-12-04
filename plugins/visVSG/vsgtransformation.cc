/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgtransformation.h"

#include "math2.h"

#include <vsg/maths/transform.h>
#include <vsg/nodes/AbsoluteTransform.h>
#include <vsg/nodes/MatrixTransform.h>


namespace
{

vsg::dvec3 toD( const Coord3& c )
{
    return vsg::dvec3( c.x_, c.y_, c.z_ );
}

Coord3 fromD( const vsg::dvec3& v )
{
    return Coord3( v.x, v.y, v.z );
}

bool isZeroRotation( const vsg::dquat& q )
{
    return q.x==0.0 && q.y==0.0 && q.z==0.0;
}

} // namespace


namespace visBase
{

VSGTransformation::VSGTransformation()
    : DataObject(sKeyVSGBackend())
    , DataObjectGroup(sKeyVSGBackend())
    , Transformation(sKeyVSGBackend())
    , VSGDataObjectGroup(sKeyVSGBackend())
    , curtrans_(0.0,0.0,0.0)
    , curscale_(1.0,1.0,1.0)
{
    ref();
    vsg::ref_ptr<vsg::MatrixTransform> mt = vsg::MatrixTransform::create();
    mtnode_ = mt.get();
    setGroup( mtnode_ );

    reset();
    unRefNoDelete();
}


VSGTransformation::~VSGTransformation()
{
}


void VSGTransformation::reset()
{
    curtrans_ = vsg::dvec3( 0.0, 0.0, 0.0 );
    currot_ = curso_ = vsg::dquat();
    curscale_ = vsg::dvec3( 1.0, 1.0, 1.0 );
    setMatrixInternal( vsg::dmat4() );
}


Transformation& VSGTransformation::operator*=( const Transformation& nt )
{
    mDynamicCastGet(const VSGTransformation*,other,&nt)
    if ( !other )
	return *this;

    setMatrixInternal( other->matrix_ * matrix_ );
    vsg::decompose( matrix_, curtrans_, currot_, curscale_ );
    curso_ = vsg::dquat();
    return *this;
}


void VSGTransformation::setA( double a11, double a12, double a13, double a14,
			      double a21, double a22, double a23, double a24,
			      double a31, double a32, double a33, double a34,
			      double a41, double a42, double a43, double a44 )
{
    const vsg::dmat4 mat( a11, a21, a31, a41,
			  a12, a22, a32, a42,
			  a13, a23, a33, a43,
			  a14, a24, a34, a44 );
    setMatrixInternal( mat );
    vsg::decompose( matrix_, curtrans_, currot_, curscale_ );
    curso_ = vsg::dquat();
}


void VSGTransformation::updateMatrix()
{
    vsg::dmat4 mat = vsg::scale( curscale_ );
    if ( !isZeroRotation(curso_) )
	mat = vsg::rotate( curso_ ) * mat * vsg::rotate( vsg::inverse(curso_) );

    mat = vsg::translate( curtrans_ ) * vsg::rotate( currot_ ) * mat;
    setMatrixInternal( mat );
}


void VSGTransformation::setMatrixInternal( const vsg::dmat4& mat )
{
    matrix_ = mat;
    invmatrix_ = vsg::inverse( mat );
    if ( mtnode_ )
	mtnode_->matrix = matrix_;

    if ( absnode_ )
	absnode_->matrix = matrix_;

    requestSingleRedraw();
}


void VSGTransformation::setMatrix( const Coord3& trans, const Coord3& rotvec,
				   double rotangle, const Coord3& scale )
{
    curtrans_ = toD( trans );
    currot_ = vsg::dquat( rotangle, toD(rotvec) );
    curscale_ = toD( scale );
    curso_ = vsg::dquat();
    updateMatrix();
}


void VSGTransformation::setTranslation( const Coord3& vec )
{
    curtrans_ = toD( vec );
    updateMatrix();
}


void VSGTransformation::setRotation( const Coord3& vec, double angle )
{
    currot_ = vsg::dquat( angle, toD(vec) );
    updateMatrix();
}


void VSGTransformation::getRotation( Coord3& vec, double& angle ) const
{
    const double sinhalfangle = Math::Sqrt( currot_.x*currot_.x +
					    currot_.y*currot_.y +
					    currot_.z*currot_.z );
    angle = 2.0 * Math::Atan2( sinhalfangle, currot_.w );
    if ( sinhalfangle > 0.0 )
	vec = Coord3( currot_.x/sinhalfangle, currot_.y/sinhalfangle,
		      currot_.z/sinhalfangle );
    else
	vec = Coord3( 0.0, 0.0, 1.0 );
}


void VSGTransformation::setScale( const Coord3& vec )
{
    curscale_ = toD( vec );
    updateMatrix();
}


void VSGTransformation::setScaleOrientation( const Coord3& vec, double angle )
{
    curso_ = vsg::dquat( angle, toD(vec) );
    updateMatrix();
}


Coord3 VSGTransformation::getTranslation() const
{
    return fromD( curtrans_ );
}


Coord3 VSGTransformation::getScale() const
{
    return fromD( curscale_ );
}


void VSGTransformation::setAbsoluteReferenceFrame()
{
    if ( absnode_ )
	return;

    vsg::ref_ptr<vsg::AbsoluteTransform> absnode =
				vsg::AbsoluteTransform::create( matrix_ );
    if ( mtnode_ )
    {
	for ( auto& child : mtnode_->children )
	    absnode->addChild( child );
    }

    absnode_ = absnode.get();
    mtnode_ = nullptr;
}


vsg::dvec3 VSGTransformation::doTransform( const vsg::dvec3& inp, bool back,
					   Kind kind ) const
{
    const bool useinverse = kind==Kind::Normal ? !back : back;
    const vsg::dmat4& mat = useinverse ? invmatrix_ : matrix_;
    vsg::dvec3 res = mat * inp;
    if ( kind != Kind::Point )
	res -= vsg::dvec3( mat[3][0], mat[3][1], mat[3][2] );

    if ( kind == Kind::Size )
	res.set( Math::Abs(res.x), Math::Abs(res.y), Math::Abs(res.z) );

    return res;
}


#define mDeclTrans( func, back, kind ) \
void VSGTransformation::func( Coord3& to ) const \
{ to = fromD( doTransform(toD(to),back,Kind::kind) ); } \
void VSGTransformation::func( const Coord3& inp, Coord3& to ) const \
{ to = fromD( doTransform(toD(inp),back,Kind::kind) ); }

mDeclTrans( transform, false, Point )
mDeclTrans( transformBack, true, Point )
mDeclTrans( transformDir, false, Dir )
mDeclTrans( transformBackDir, true, Dir )
mDeclTrans( transformSize, false, Size )
mDeclTrans( transformBackSize, true, Size )
mDeclTrans( transformNormal, false, Normal )
mDeclTrans( transformBackNormal, true, Normal )

#undef mDeclTrans

} // namespace visBase
