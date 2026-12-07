#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"
#include "vsgnodebundle.h"
#include "vistransform.h"
#include "visbackend.h"

#include <vsg/maths/mat4.h>
#include <vsg/maths/quat.h>
#include <vsg/maths/vec3.h>

namespace vsg { class AbsoluteTransform; class MatrixTransform; }


namespace visBase
{

#define mOverrideTrans( func ) \
    void func( Coord3& ) const override; \
    void func( const Coord3&, Coord3& ) const override;

mExpClass(visVSG) VSGTransformation : public Transformation
{
public:
			mDefaultFactoryInstantiation( Transformation,
				VSGTransformation, sKeyVSGBackend(),
				::toUiString("VSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

    void		reset() override;
    void		setA(double,double,double,double,
			     double,double,double,double,
			     double,double,double,double,
			     double,double,double,double) override;
    void		setMatrix(const Coord3&,const Coord3&,double,
				  const Coord3&) override;
    void		setTranslation(const Coord3&) override;
    void		setRotation(const Coord3&,double) override;
    void		setScale(const Coord3&) override;
    void		setScaleOrientation(const Coord3&,double) override;
    Coord3		getTranslation() const override;
    Coord3		getScale() const override;
    void		getRotation(Coord3&,double&) const override;
    void		setAbsoluteReferenceFrame() override;

			mOverrideTrans( transform )
			mOverrideTrans( transformBack )
			mOverrideTrans( transformDir )
			mOverrideTrans( transformBackDir )
			mOverrideTrans( transformSize )
			mOverrideTrans( transformBackSize )
			mOverrideTrans( transformNormal )
			mOverrideTrans( transformBackNormal )

    Transformation&	operator*=(const Transformation&) override;

protected:
			VSGTransformation();
			~VSGTransformation();

private:

    enum class Kind	{ Point, Dir, Size, Normal };
    vsg::dvec3		doTransform(const vsg::dvec3&,bool back,Kind) const;
    void		updateMatrix();
    void		setMatrixInternal(const vsg::dmat4&);

    vsg::MatrixTransform*	mtnode_ = nullptr;
    vsg::AbsoluteTransform*	absnode_ = nullptr;
    vsg::dmat4		matrix_;
    vsg::dmat4		invmatrix_;
    vsg::dvec3		curtrans_;
    vsg::dvec3		curscale_;
    vsg::dquat		currot_;
    vsg::dquat		curso_;
};

} // namespace visBase

#undef mOverrideTrans
