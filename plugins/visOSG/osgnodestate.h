#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "objectset.h"
#include "visnodestate.h"

namespace osg { class StateAttribute; class StateSet; }


namespace visBase
{

/*!\brief OSG rendering state. Attributes are applied to every attached
    osg::StateSet.
*/

mExpClass(visOSG) OSGNodeState : public virtual NodeState
{
public:

    void		attachStateSet(osg::StateSet*);
    void		detachStateSet(osg::StateSet*);

protected:
			OSGNodeState();
			~OSGNodeState();

    void		doAdd(void*) override;
    void		doRemove(void*) override;

    void		doAdd(osg::StateAttribute*);
    void		doRemove(osg::StateAttribute*);

    virtual void	applyAttribute(osg::StateSet*,osg::StateAttribute*);

    ObjectSet<osg::StateAttribute>	attributes_;
    ObjectSet<osg::StateSet>		statesets_;
};

} // namespace visBase
