#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "visdata.h"
#include "visnodestate.h"
#include "visosg.h"


namespace osg { class Light; }

namespace visBase
{

/*!\brief
Class for all lights. More options are available in osg, but only what we
 currently need is implemented.

*/
mExpClass(visBase) Light : public virtual NodeState
{
public:

    static RefMan<Light> create(const char* backendkey);

    const char*		backendKey() const;
    void		attach(DataObject*);
    void		detach(DataObject*);

    void		setLightNum(int);
    int			getLightNum() const;

    void		turnOn(bool n)	{ ison_ = n; updateLights(); }
    bool		isOn() const	{ return ison_; }

    void		setAmbient(float);
			/*!< 0 = nada, 1 = full light */
    float		getAmbient() const;

    void		setDiffuse(float);
			/*!< 0 = nada, 1 = full light */
    float		getDiffuse() const;

    void		setDirection(float x,float y,float z);
			/*!< the direction is specified towards light source*/
    float		direction(int dim) const;
			/*!< the direction is specified towards light source*/

    void		fillPar( IOPar& ) const;
    bool		usePar( const IOPar& );

protected:
			Light();
			~Light();

    void		updateLights();
    void		initLight();
    bool		ison_		= true;
    float		ambient_	= 0.2f;
    float		diffuse_	= 0.8f;
    osg::Light*		light_		= nullptr;

    static const char*	sKeyIsOn();
    static const char*	sKeyAmbient();
    static const char*	sKeyDiffuse();
    static const char*	sKeyLightNum();
    static const char*	sKeyDirection();
};

} // namespace visBase
