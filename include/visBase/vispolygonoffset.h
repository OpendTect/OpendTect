#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "factory.h"
#include "visnodestate.h"

namespace visBase
{

class DataObject;

/*!Class that manipulates the zbuffer. Create with the backend key. */

mExpClass(visBase) PolygonOffset : public virtual NodeState
{
public:

    static RefMan<PolygonOffset> create(const char* backendkey);
				mDefineFactory1ParamInClass(PolygonOffset,
							    const char*,factory)

    const char*			backendKey() const;
    virtual void		attach(DataObject*)		= 0;
    virtual void		detach(DataObject*)		= 0;

    virtual void		setFactor(float)		= 0;
    virtual float		getFactor() const		= 0;

    virtual void		setUnits(float)			= 0;
    virtual float		getUnits() const		= 0;
    enum			Mode
				{ Off=0,On=1,Override=2,Protected=4,Inherit=8 };
    void			setMode(unsigned int);
				//!<A combination of the Mode values
    unsigned int		getMode() {return mode_; }

protected:
				explicit PolygonOffset(const char* backendkey);
				~PolygonOffset();

    unsigned int		mode_		= 0;

private:
    BufferString		backendkey_;
};

} // namespace visBase
