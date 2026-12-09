#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "factory.h"


namespace visBase
{

class DataObject;
class DataObjectGroup;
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

protected:
			NodeBundle(DataObject& owner);

    static void		install(DataObject&,NodeBundle*);
			//!< The DataObject takes ownership

    DataObject&		owner_;

private:
			mOD_DisableCopy(NodeBundle);
};


/*!\brief The group operations of a bundle whose node is a group: attaching
  the children's nodes to it, in the order of the DataObjectGroup that owns
  the children, and taking over another object's group. Only the bundles of
  objects with children have it; the backend's group bundle derives from
  both its NodeBundle and this interface. */

mExpClass(visBase) NodeBundleGroup
{
public:
    virtual		~NodeBundleGroup();

    virtual void	addChild(DataObject&)				= 0;
    virtual void	insertChild(int idx,DataObject&)		= 0;
    virtual void	removeChild(DataObject&)			= 0;
    virtual int		childIndex(const DataObject&) const		= 0;
			//!< -1 if it is not a child

    virtual void	takeOverGroup(DataObjectGroup& other)		= 0;
			/*!< Uses the other object's group as this object's
			     node, and moves this object's children and state
			     into it */

    static NodeBundleGroup* get(DataObject&);
    static const NodeBundleGroup* get(const DataObject&);
			//!< Null if the object's bundle is not a group bundle

    static NodeBundleGroup* create(DataObject&,const char* backendkey);
			/*!< Gives the object a group bundle with a group node
			     of that backend. Each backend registers its
			     creator in factory(). */
    static ::Factory1Param<NodeBundleGroup,DataObject&>& factory();

protected:
			NodeBundleGroup()				{}

private:
			mOD_DisableCopy(NodeBundleGroup);
};

} // namespace visBase
