#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "color.h"
#include "factory.h"


class FontData;

namespace visBase
{

class Axes;
class Camera;

/*!\brief Backend side of Axes: the axes node. Made by the backend; Axes
    owns it. Not part of the NodeBundle. */

mExpClass(visBase) AxesPart
{
public:
    virtual			~AxesPart();
    static AxesPart*		create(Axes&,const char* backendkey);
    static ::Factory1Param<AxesPart,Axes&>& factory();

    virtual void		setRadius(float)			= 0;
    virtual float		getRadius() const			= 0;
    virtual void		setLength(float)			= 0;
    virtual float		getLength() const			= 0;
    virtual void		setPosition(float x,float y)		= 0;
    virtual void		setSize(float rad,float len)		= 0;
    virtual void		setAnnotationColor(const OD::Color&)	= 0;
    virtual void		setAnnotationTextSize(float scaled)	= 0;
    virtual void		setAnnotationFont(const FontData&)	= 0;
    virtual void		setPrimaryCamera(Camera*)		= 0;
				//!< Null detaches
protected:
				AxesPart(Axes&);
    Axes&			owner_;

private:
				mOD_DisableCopy(AxesPart)
};

} // namespace visBase
