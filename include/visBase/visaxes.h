#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "color.h"
#include "ptrman.h"
#include "visaxespart.h"
#include "viscamera.h"
#include "visdata.h"

class FontData;

namespace visBase
{

mExpClass(visBase) Axes : public DataObject
{
public:
				mCreateDataObj(Axes);

    void			setRadius(float);
    float			getRadius() const;
    void			setLength(float);
    float			getLength() const;
    void			setPosition(float,float);
    void			setSize(float rad,float len);
    void			setAnnotationColor(const OD::Color&);
    void			setAnnotationTextSize(int);
    void			setAnnotationFont(const FontData&);
    void			setPrimaryCamera(visBase::Camera*);

    void			setPixelDensity(float dpi) override;

protected:
				~Axes();

    PtrMan<AxesPart>		part_;
    RefMan<Camera>		primarycamera_;
    float			pixeldensity_;
    int				annottextsize_	= 18;

public:
    mDeprecated("Use setPrimaryCamera")
    void			setMasterCamera(visBase::Camera*);
};

} // namespace visBase
