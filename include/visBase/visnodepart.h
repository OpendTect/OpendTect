#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"


namespace visBase
{

class NodeState;

/*!rief Backend half of a DataObject: the scene-graph node, its off-switch
    and its node states. Owned by the DataObject (see DataObject::nodePart).
    A backend creates it the first time it gets a node for the object, so
    the DataObject itself never needs to know the backend.
*/

mExpClass(visBase) NodePart
{
public:
    virtual		~NodePart()				{}

    virtual void	addNodeState(NodeState*)		= 0;
    virtual void	removeNodeState(NodeState*)		= 0;

    virtual void	updateNodeData()			= 0;
			//!<Name, ID and traversal mask changed
    virtual void	updateOffSwitch()			= 0;
			//!<Turned on or off
};

} // namespace visBase
