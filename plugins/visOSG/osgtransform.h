#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"
#include "osgnodebundle.h"
#include "vistransform.h"
#include "visbackend.h"

#include <osg/MatrixTransform>
#include <osg/Quat>


namespace visBase
{

#define mOverrideTrans( func ) \
    void func( Coord3& ) const override; \
    void func( const Coord3&, Coord3& ) const override;

mExpClass(visOSG) OSGTransformation : public Transformation
{
public:
			mDefaultFactoryInstantiation( Transformation,
				OSGTransformation, sKeyOSGBackend(),
				::toUiString("OSG") )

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
			OSGTransformation();
			~OSGTransformation();

private:

    void		updateMatrix();
    void		updateNormalization();

    osg::ref_ptr<osg::MatrixTransform>	node_;
    osg::Vec3d		curscale_;
    osg::Vec3d		curtrans_;
    osg::Quat		currot_;
    osg::Quat		curso_;
};

} // namespace visBase

#undef mOverrideTrans
