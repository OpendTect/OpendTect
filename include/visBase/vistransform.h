#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "coord.h"
#include "factory.h"
#include "visdatagroup.h"


namespace visBase
{

/*! \brief
The Transformation is an object that transforms everything following the
node.

The transformation is denoted:

Aq=b

Where A is the transformation matrix, q is a column vector with { x, y, z, 1 }
and b is the transformed column vector { x'', y'', z'', m }. The output coords
can be calculated by:

x' = x''/m; y' = y''/m; z'=z''/m;

The one-argument forms update the Coord3 in place. The two-argument forms
read the first coordinate and write the second. A static call with a null
pointer leaves an in-place value unchanged and copies the input to the
output. transform() and transformBack() include translation. Directions,
sizes and normals do not.
*/


mExpClass(visBase) Transformation : public virtual DataObjectGroup
{
public:
			mCreateDataObj(Transformation);
			mDefineFactoryInClass(Transformation,factory);

    virtual void	reset()					= 0;

    virtual void	setA(double a11,double a12,double a13,double a14,
			     double a21,double a22,double a23,double a24,
			     double a31,double a32,double a33,double a34,
			     double a41,double a42,double a43,double a44 ) = 0;

    virtual void	setMatrix(const Coord3& trans,
				  const Coord3& rotvec,double rotangle,
				  const Coord3& scale)		= 0;

    virtual void	setTranslation(const Coord3&)		= 0;
    virtual void	setRotation(const Coord3& vec,double angle) = 0;
    virtual void	setScale(const Coord3&)			= 0;
    virtual void	setScaleOrientation(const Coord3& vec,
					    double angle)	= 0;

    virtual Coord3	getTranslation() const			= 0;
    virtual Coord3	getScale() const			= 0;
    virtual void	getRotation(Coord3& vec,double& angle) const = 0;

    virtual void	setAbsoluteReferenceFrame()		= 0;

    /*! \brief Position, including translation. */
    virtual void	transform(Coord3&) const		= 0;

    /*! \overload */
    virtual void	transform(const Coord3&,Coord3&) const	= 0;

    /*! \overload */
    static void		transform(const Transformation*,Coord3&);

    /*! \overload */
    static void		transform(const Transformation*,
				  const Coord3& from,Coord3& to);

    /*! \brief Inverse of transform(). */
    virtual void	transformBack(Coord3&) const		= 0;

    /*! \overload */
    virtual void	transformBack(const Coord3&,Coord3&) const = 0;

    /*! \overload */
    static void		transformBack(const Transformation*,Coord3&);

    /*! \overload */
    static void		transformBack(const Transformation*,
				      const Coord3& from,Coord3& to);

    /*! \brief Direction or offset. Rotation and scale apply. */
    virtual void	transformDir(Coord3&) const		= 0;

    /*! \overload */
    virtual void	transformDir(const Coord3&,Coord3&) const = 0;

    /*! \overload */
    static void		transformDir(const Transformation*,Coord3&);

    /*! \overload */
    static void		transformDir(const Transformation*,
				     const Coord3& from,Coord3& to);

    /*! \brief Inverse of transformDir(). */
    virtual void	transformBackDir(Coord3&) const		= 0;

    /*! \overload */
    virtual void	transformBackDir(const Coord3&,Coord3&) const = 0;

    /*! \overload */
    static void		transformBackDir(const Transformation*,Coord3&);

    /*! \overload */
    static void		transformBackDir(const Transformation*,
					 const Coord3& from,Coord3& to);

    /*! \brief Extent. Same as transformDir(), then each component is positive.
        Use this for a width, which has no direction. */
    virtual void	transformSize(Coord3&) const		= 0;

    /*! \overload */
    virtual void	transformSize(const Coord3&,Coord3&) const = 0;

    /*! \overload */
    static void		transformSize(const Transformation*,Coord3&);

    /*! \overload */
    static void		transformSize(const Transformation*,
				      const Coord3& from,Coord3& to);

    /*! \brief Inverse of transformSize(). Components are positive. */
    virtual void	transformBackSize(Coord3&) const	= 0;

    /*! \overload */
    virtual void	transformBackSize(const Coord3&,Coord3&) const = 0;

    /*! \overload */
    static void		transformBackSize(const Transformation*,Coord3&);

    /*! \overload */
    static void		transformBackSize(const Transformation*,
					  const Coord3& from,Coord3& to);

    /*! \brief Surface normal. Uses the inverse matrix, without translation,
        so the normal stays perpendicular to a transformed surface. */
    virtual void	transformNormal(Coord3&) const		= 0;

    /*! \overload */
    virtual void	transformNormal(const Coord3&,Coord3&) const = 0;

    /*! \overload */
    static void		transformNormal(const Transformation*,Coord3&);

    /*! \overload */
    static void		transformNormal(const Transformation*,
					const Coord3& from,Coord3& to);

    /*! \brief Inverse of transformNormal(). Uses the forward matrix,
        without translation. */
    virtual void	transformBackNormal(Coord3&) const	= 0;

    /*! \overload */
    virtual void	transformBackNormal(const Coord3&,Coord3&) const = 0;

    /*! \overload */
    static void		transformBackNormal(const Transformation*,Coord3&);

    /*! \overload */
    static void		transformBackNormal(const Transformation*,
					    const Coord3& from,Coord3& to);

    virtual Transformation& operator*=(const Transformation&)	= 0;

protected:
			~Transformation();
};

} // namespace visBase
