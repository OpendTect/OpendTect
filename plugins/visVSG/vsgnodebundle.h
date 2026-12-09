#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "integerid.h"
#include "visnodebundle.h"
#include "vsgnodestate.h"

#include <vsg/core/Object.h>
#include <vsg/core/ref_ptr.h>

namespace vsg { class Group; class Node; class Switch; class Viewer; }
namespace vsgGeo { class Updater; }


namespace visBase
{

class DataObject;
class DataObjectGroup;
class VisualObjectImpl;

/*!\brief Implemented by a viewer that renders on request, so a data object
    can ask for a redraw without knowing about the window system. */

class RedrawRequester
{
public:
    virtual		~RedrawRequester()	{}
    virtual void	request()		= 0;
};


/*!\brief VSG node of a DataObject. The parented node is a vsg::Switch,
    because a vsg::Node does not know its parents. The content node is that
    switch's only child, so turnOn and the traversal mask only change the
    child mask. Made by the first setNode on the object. */

mExpClass(visVSG) VSGNodeBundle : public NodeBundle
{
public:

    static void		setNode(DataObject&,const vsg::ref_ptr<vsg::Node>&);
			//!< Creates the bundle on the first call
    static vsg::Node*	node(DataObject&,bool skipswitch=false);
    static const vsg::Node* node(const DataObject&,bool skipswitch=false);
			//!< The switch, unless skipswitch
    static VisID	getID(const vsg::Node*);

    static void		initClass();
			//!< Registers the VSG group creator

    static void		setCommonViewer(vsg::Viewer*);
    static vsg::Viewer*	getCommonViewer();
    static vsgGeo::Updater* getUpdater();
    static void		compileNode(vsg::Object*);
    static void		releaseNode(vsg::Object*);

    void		updateNodeData() override;
    void		updateOffSwitch() override;
    void		setPixelDensity(float) override;
    void		requestSingleRedraw() override;
    bool		serialize(const char* filename,bool binary) override;
    const char*	serializeExtension() const override;

    void		addNodeState(NodeState*) override;
    void		removeNodeState(NodeState*) override;
    NodeState*		getNodeState(int idx) override;
			//!< Kept only; not applied to the VSG graph yet

protected:
			VSGNodeBundle(DataObject&);
			~VSGNodeBundle();

    void		setBundleNode(const vsg::ref_ptr<vsg::Node>&);
    vsg::Node*		getNode(bool skipswitch);
    const vsg::Node*	getNode(bool skipswitch) const;

private:

    void		applyChildMask();

    RefObjectSet<VSGNodeState>	nodestates_;
    vsg::ref_ptr<vsg::Node>	node_;
    vsg::ref_ptr<vsg::Switch>	offswitch_;
};


/*!\brief VSGNodeBundle of an object that has children. There are two kinds,
    one constructor each: a DataObjectGroup (Scene, Transformation, plain
    groups), whose node holds its children, and a VisualObjectImpl, whose node
    holds its children group. */

mExpClass(visVSG) VSGNodeBundleGroup : public VSGNodeBundle
				     , public NodeBundleGroup
{
public:
    void		addChild(DataObject&) override;
    void		insertChild(int idx,DataObject&) override;
    void		removeChild(DataObject&) override;
    int			childIndex(const DataObject&) const override;
    void		takeOverGroup(DataObjectGroup& other) override;

private:
			VSGNodeBundleGroup(DataObjectGroup&);
			VSGNodeBundleGroup(VisualObjectImpl&);

    vsg::Group*		getGroup();
    const vsg::Group*	getGroup() const;

    static NodeBundleGroup* createGroupBundle(DataObject&);

    friend class	VSGNodeBundle;
};

} // namespace visBase
