#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"
#include "visnodestate.h"

namespace osg { class PolygonOffset; class StateSet; }

namespace visBase
{

class DataObject;

/*!Class that manipulates the zbuffer. See coin for details. */

mExpClass(visBase) PolygonOffset : public virtual NodeState
{
public:

    static RefMan<PolygonOffset> create(const char* backendkey);

    const char*			backendKey() const;
    void			attach(DataObject*);
    void			detach(DataObject*);
    void			attachStateSet(osg::StateSet*);
    void			detachStateSet(osg::StateSet*);

    void			setFactor(float);
    float			getFactor() const;

    void			setUnits(float);
    float			getUnits() const;
    enum			Mode
				{ Off=0,On=1,Override=2,Protected=4,Inherit=8 };
    void			setMode(unsigned int);
				//!<coresponding to  osg::StateAttributesvalue
				//!<:GLMODE<OFF,ON,OVERRIDE,PROTECTED and
				//!<INHERIT or their combination.
    osg::PolygonOffset*		osgPolygonOffset() { return offset_; }
    unsigned int		getMode() {return mode_; }

protected:
				PolygonOffset();
				~PolygonOffset();

    osg::PolygonOffset*		offset_		= nullptr;
    unsigned int		mode_		= 0;
};

} // namespace visBase
