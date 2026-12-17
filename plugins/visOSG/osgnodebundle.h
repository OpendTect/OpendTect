#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "integerid.h"
#include "osgnodestate.h"
#include "visnodebundle.h"

#include <osg/ref_ptr>

namespace osg { class Group; class Node; class StateSet; class Switch; }
namespace osgViewer { class CompositeViewer; }


namespace visBase
{

class DataObject;
class DataObjectGroup;
class VisualObjectImpl;

/*!\brief OSG node of a DataObject: the node, the off-switch that replaces
    it in its parents while the object is off, and the node states. Made by
    the first setNode on the object. */

mExpClass(visOSG) OSGNodeBundle : public NodeBundle
{
public:

    static void		setNode(DataObject&,const osg::ref_ptr<osg::Node>&);
			//!< Creates the bundle on the first call. The bundle
			//!< keeps a reference to the node
    static osg::Node*	node(DataObject&,bool skipswitch=false);
    static const osg::Node* node(const DataObject&,bool skipswitch=false);
			//!< The off-switch while the object is off
    static osg::StateSet* stateSet(DataObject&);
			/*!< Of the child group when there is one, so that
			     node states act on the children (as on main) */
    static VisID	getID(const osg::Node*);

    static void		initClass();
			//!< Registers the OSG group creator

    static void		setCommonViewer(osgViewer::CompositeViewer*);
    static osgViewer::CompositeViewer* getCommonViewer();

    void		updateNodeData() override;
    void		updateOffSwitch() override;
    void		setPixelDensity(float) override;
    void		requestSingleRedraw() override;
    bool		serialize(const char* filename,bool binary) override;
    const char*	serializeExtension() const override;

    void		addNodeState(NodeState*) override;
    void		removeNodeState(NodeState*) override;
    NodeState*		getNodeState(int idx) override;

protected:
			OSGNodeBundle(DataObject&);
			~OSGNodeBundle();

    void		setBundleNode(const osg::ref_ptr<osg::Node>&);
    osg::Node*		getNode(bool skipswitch);
    const osg::Node*	getNode(bool skipswitch) const;
    virtual osg::Node*	stateSetNode();
			//!< The node whose state set gets the node states
    void		detachNodeStates();

private:

    bool		ownerIsOn() const;
			//!< The DataObject::turnOn state, not owner's isOn()

    osg::StateSet*	getStateSet();

    RefObjectSet<OSGNodeState>	nodestates_;
    osg::ref_ptr<osg::Node>	node_;
    osg::ref_ptr<osg::Switch>	offswitch_;

    static osgViewer::CompositeViewer* commonviewer_;
};


/*!\brief OSGNodeBundle of an object that has children. There are two kinds,
    one constructor each: a DataObjectGroup (Scene, Transformation, plain
    groups), whose node holds its children, and a VisualObjectImpl, whose node
    holds its children group. */

mExpClass(visOSG) OSGNodeBundleGroup : public OSGNodeBundle
				     , public NodeBundleGroup
{
public:
    static void		setChildGroup(DataObject&,osg::Group*);
			/*!< The group that receives the children, when it
			     differs from the node the parents see (as main's
			     DataObjectGroup::osggroup_ next to osgnode_) */

    static bool		addChildNode(DataObject&,osg::Node*);
    static bool		removeChildNode(DataObject&,osg::Node*);
    static int		childNodeIndex(const DataObject&,const osg::Node*);
			//!< -1 if not a child

    void		addChild(DataObject&) override;
    void		insertChild(int idx,DataObject&) override;
    void		removeChild(DataObject&) override;
    int			childIndex(const DataObject&) const override;
    void		takeOverGroup(DataObjectGroup& other) override;

private:
			OSGNodeBundleGroup(DataObjectGroup&);
			OSGNodeBundleGroup(VisualObjectImpl&);
			~OSGNodeBundleGroup();

    osg::Group*		getGroup();
    const osg::Group*	getGroup() const;
    osg::Node*		stateSetNode() override;
			//!< The child group when there is one, so that
			//!< node states act on the children (as on main)

    static NodeBundleGroup* createGroupBundle(DataObject&);

    osg::ref_ptr<osg::Group>	childgroup_;

    friend class	OSGNodeBundle;
};

} // namespace visBase
