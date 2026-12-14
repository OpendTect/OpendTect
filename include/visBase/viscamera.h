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
#include "position.h"
#include "visdata.h"

namespace visBase
{

/*!\brief Camera. Create with the backend key. */

mExpClass(visBase) Camera : public DataObject
{
public:

				mCreateDataObj(Camera);
				mDefineFactoryInClass(Camera,factory);

    virtual OD::Color		getBackgroundColor() const;
    virtual Coord3		getTranslation() const;
    virtual Coord3		getScale() const;
    virtual void		getRotation(Coord3& vec,double& angle) const;
    virtual void		getLookAtMatrix(Coord3&,Coord3&,Coord3&) const;
    virtual void		setBackgroundColor(const OD::Color&);

    Notifier<Camera>		preDraw;
    Notifier<Camera>		postDraw;

protected:
				~Camera();
};

} // namespace visBase
