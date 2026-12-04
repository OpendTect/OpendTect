#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "visnodestate.h"

#include <vsg/core/Object.h>

#include <vector>


namespace visBase
{

/*!\brief VSG rendering state. Attributes are kept on this object and applied
    where a VSG state group is available.
*/

mExpClass(visVSG) VSGNodeState : public virtual NodeState
{
protected:
			VSGNodeState();
			~VSGNodeState();

    void		doAdd(void*) override;
    void		doRemove(void*) override;

    std::vector<vsg::ref_ptr<vsg::Object>>	attributes_;
};

} // namespace visBase
