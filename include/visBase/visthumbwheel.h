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
#include "notify.h"
#include "position.h"
#include "visdata.h"


namespace visBase
{

/*!\brief HUD thumb wheel. Create with the backend key. */

mExpClass(visBase) ThumbWheel : public DataObject
{
public:

    static RefMan<ThumbWheel>	create(const char* backendkey);
    static void			initClass();
    static const char*		getStaticClassName();
    static const char*		sFactoryKeyword();
				mDefineFactoryInClass(ThumbWheel,factory)

    const char*			getClassName() const override;

    void			setPosition(bool horizontal,
					    float center_x,float center_y,
					    float len,float width,
					    float zval=0.f);

    virtual void		setAnnotationColor(const OD::Color&)	= 0;

    virtual void		enableFadeInOut(bool)			= 0;
    virtual bool		isFadeInOutEnabled() const		= 0;

    virtual float		getAngle() const			= 0;
    virtual void		setAngle(float angle,
					 float rotationtime=0.f)	= 0;
				//!<angle in rad, rotation time in seconds
    CNotifier<ThumbWheel,float>	rotation;
				//!<passes rotation since last notification

protected:
				explicit ThumbWheel(const char* backendkey);
				~ThumbWheel();

    virtual void		applyShape(int dim,const Coord& min,
					   const Coord& max,float z)	= 0;

private:
				mOD_DisableCopy(ThumbWheel)
    static DataObject*		createInternal(const char*);
};

} // namespace visBase
