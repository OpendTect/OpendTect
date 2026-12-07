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

namespace vsg { class Group; class Node; class Switch; class Viewer; }
namespace vsgGeo { class Updater; }


namespace visBase
{

class DataObject;

/*!\brief Implemented by a viewer that renders on request, so a data object
    can ask for a redraw without knowing about the window system. */

class RedrawRequester
{
public:
    virtual		~RedrawRequester()	{}
    virtual void	request()		= 0;
};

inline void refVsgPtr( const vsg::Object* ptr )
{
    if ( ptr )
	ptr->ref();
}

inline void unRefVsgPtr( const vsg::Object* ptr )
{
    if ( ptr )
	ptr->unref();
}

template <class T> inline
void unRefAndNullVsgPtr( T*& ptr )
{
    unRefVsgPtr( ptr );
    ptr = nullptr;
}


/*!\brief VSG node of a DataObject. The parented node is a vsg::Switch,
    because a vsg::Node does not know its parents. The content node is that
    switch's only child, so turnOn and the traversal mask only change the
    child mask. Made by the first setNode on the object. */

mExpClass(visVSG) VSGNodeBundle : public NodeBundle
{
public:

    static void		setNode(DataObject&,vsg::Node*);
			//!< Creates the bundle on the first call
    static vsg::Node*	node(const DataObject&,bool skipswitch=false);
			//!< The switch, unless skipswitch
    static VisID	getID(const vsg::Node*);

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

    void		addNodeState(NodeState*) override;
    void		removeNodeState(NodeState*) override;
    NodeState*		getNodeState(int idx) override;
			//!< Kept only; not applied to the VSG graph yet

    void		addChild(DataObject&) override;
    void		insertChild(int idx,DataObject&) override;
    void		removeChild(DataObject&) override;

private:
			VSGNodeBundle(DataObject&);
			~VSGNodeBundle();

    void		setBundleNode(vsg::Node*);
    vsg::Node*		getNode(bool skipswitch) const;
    vsg::Group*		getGroup();
    void		applyChildMask();

    RefObjectSet<VSGNodeState>	nodestates_;
    vsg::Node*		node_		= nullptr;
    vsg::Switch*	offswitch_	= nullptr;
};

} // namespace visBase
