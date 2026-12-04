#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "visdata.h"
#include "visnodepart.h"

namespace osg { class Node; class StateSet; class Switch; }
namespace osgViewer { class CompositeViewer; }


namespace visBase
{

class OSGNodeState;

/*!\brief OSG node of any DataObject: the node, its off-switch and its node
    states. Created by OSGDataObject::setNode(obj,node) the first time an
    object gets a node, and owned by that object.
*/

mExpClass(visOSG) OSGNodePart : public NodePart
{
public:
			OSGNodePart(DataObject&);
			~OSGNodePart();

    void		setNode(osg::Node*);
    osg::Node*		node(bool skipswitch=false);
    osg::StateSet*	stateSet();

    void		addNodeState(NodeState*) override;
    void		removeNodeState(NodeState*) override;
    OSGNodeState*	getNodeState(int idx);
    void		setPixelDensity(float dpi);

    void		updateNodeData() override;
    void		updateOffSwitch() override;

private:
    DataObject&		obj_;
    RefObjectSet<OSGNodeState>	nodestates_;
    osg::Node*		node_		= nullptr;
    osg::Switch*	offswitch_	= nullptr;
};


/*!\brief OSG half of a visual. Its node lives in the OSGNodePart of the
    object. The static functions give the node of any DataObject, also of
    those that are not an OSGDataObject (like the visual objects).
*/

mExpClass(visOSG) OSGDataObject : public virtual DataObject
{
public:

    static VisID	getID(const osg::Node*);

    static osg::Node*	node(DataObject&,bool skipswitch=false);
    static const osg::Node* node(const DataObject&,bool skipswitch=false);
    static osg::StateSet* stateSet(DataObject&);
    template <class T>
    static T*		setNode( DataObject& obj, T* nd )
			{
			    setNodeOf( obj, (osg::Node*)nd );
			    return nd;
			}
			//!<Must be called during construction.

    void		setPixelDensity(float dpi) override;

    osg::Node*		node(bool skipswitch=false);
    const osg::Node*	node(bool skipswitch=false) const;

    OSGNodeState*	getNodeState(int idx);

    void		requestSingleRedraw() override;

    static void		setCommonViewer(osgViewer::CompositeViewer*);
    static osgViewer::CompositeViewer* getCommonViewer();

protected:
			OSGDataObject();
			~OSGDataObject();

    const char*		backendKey() const override;

    osg::StateSet*	getStateSet();

    template <class T>
    T*			setNode( T* nd )
			{
			    setNodeOf( *this, (osg::Node*)nd );
			    return nd;
			}
			//!<Must be called during construction.

    bool		serialize(const char* filename,
				  bool binary=false ) override;

private:

    static OSGNodePart* nodePartOf(DataObject&,bool create);
    static void		setNodeOf(DataObject&,osg::Node*);

    static osgViewer::CompositeViewer* commonviewer_;
};

} // namespace visBase
