#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "factory.h"
#include "visdata.h"
#include "visnodestate.h"


namespace visBase
{

/*!\brief
Class for all lights. Create with the backend key.
*/

mExpClass(visBase) Light : public virtual NodeState
{
public:

    static RefMan<Light> create(const char* backendkey);
			mDefineFactory1ParamInClass(Light,const char*,factory)

    const char*		backendKey() const;
    virtual void	attach(DataObject*)			= 0;
    virtual void	detach(DataObject*)			= 0;

    virtual void	setLightNum(int)			= 0;
    virtual int		getLightNum() const			= 0;

    void		turnOn(bool n)	{ ison_ = n; updateLights(); }
    bool		isOn() const	{ return ison_; }

    void		setAmbient(float);
			/*!< 0 = nada, 1 = full light */
    float		getAmbient() const;

    void		setDiffuse(float);
			/*!< 0 = nada, 1 = full light */
    float		getDiffuse() const;

    virtual void	setDirection(float x,float y,float z)	= 0;
			/*!< the direction is specified towards light source*/
    virtual float	direction(int dim) const		= 0;
			/*!< the direction is specified towards light source*/

    void		fillPar( IOPar& ) const;
    bool		usePar( const IOPar& );

protected:
			explicit Light(const char* backendkey);
			~Light();

    virtual void	updateLights()				= 0;
    bool		ison_		= true;
    float		ambient_	= 0.2f;
    float		diffuse_	= 0.8f;

    static const char*	sKeyIsOn();
    static const char*	sKeyAmbient();
    static const char*	sKeyDiffuse();
    static const char*	sKeyLightNum();
    static const char*	sKeyDirection();

private:
    BufferString	backendkey_;
};

} // namespace visBase
