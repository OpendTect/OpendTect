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

class DataObject;
class NodeState;

/*!\brief The backend side of a DataObject's node: the node, its off-switch,
  its node states and its children. Made by the backend on the object's
  first setNode; the DataObject owns it. */

mExpClass(visBase) NodeBundle
{
public:
    virtual		~NodeBundle();

    virtual void	updateNodeData()				= 0;
			//!< ID, name and traversal mask onto the node
    virtual void	updateOffSwitch()				= 0;
    virtual void	setPixelDensity(float)				= 0;
    virtual void	requestSingleRedraw()				= 0;
    virtual bool	serialize(const char* filename,bool binary)	= 0;
    virtual const char* serializeExtension() const			= 0;

    virtual void	addNodeState(NodeState*)			= 0;
    virtual void	removeNodeState(NodeState*)			= 0;
    virtual NodeState*	getNodeState(int idx)				= 0;

    virtual void	addChild(DataObject&)				= 0;
    virtual void	insertChild(int idx,DataObject&)		= 0;
    virtual void	removeChild(DataObject&)			= 0;

protected:
			NodeBundle(DataObject& owner);

    static void		install(DataObject&,NodeBundle*);
			//!< The DataObject takes ownership

    DataObject&		owner_;

private:
			mOD_DisableCopy(NodeBundle);
};

} // namespace visBase
