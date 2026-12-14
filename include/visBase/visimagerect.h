#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "visobject.h"
#include "vispolygonoffset.h"
#include "vistransform.h"

namespace OD { class RGBImage; }
namespace Pick { class Location; }

namespace visBase
{

/*!Displays an image that either is read from disk or in memory. */

mExpClass(visBase) ImageRect : public VisualObjectImpl
{
public:
			mCreateBackendDataObj( ImageRect );

    void		setPick(const Pick::Location&);

    void		setCenterPos(const Coord3&);
    void		setCornerPos(const Coord3& tl,const Coord3& br);

    void		setRGBImage(const OD::RGBImage&);
    void		setDisplayTransformation(const mVisTrans*) override;

protected:
			    ~ImageRect();

    // Hooks: implemented by the backend class
    virtual void	setPlaneCenter(const Coord3&)		= 0;
    virtual void	setPlaneRotation(float phi)		= 0;
			//!<Rotation around the Z axis
    virtual void	setPlaneWidth(const Coord3&)		= 0;
    virtual void	setImage(const OD::RGBImage&)		= 0;
			//!<The image has data

    ConstRefMan<mVisTrans>	trans_;
    RefMan<PolygonOffset>	polyoffset_;
};


} // namespace visBase
