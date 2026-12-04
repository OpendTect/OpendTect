#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "osgnodestate.h"
#include "visdata.h"

namespace osg { class Node; class StateSet; class Switch; }
namespace osgViewer { class CompositeViewer; }


namespace visBase
{

/*!\brief OSG half of a visual. Owns the scene-graph node. The destructor
    detaches every node state and empties the set, because ~DataObject runs
    after this object is gone and cannot reach the OSG node.
*/

mExpClass(visOSG) OSGDataObject : public virtual DataObject
{
public:

    static VisID	getID(const osg::Node*);

    void		setPixelDensity(float dpi) override;

    osg::Node*		node(bool skipswitch=false);
    const osg::Node*	node(bool skipswitch=false) const;

    // For any DataObject. Null or nothing when it is not an OSGDataObject.
    static osg::Node*	node(DataObject&,bool skipswitch=false);
    static const osg::Node* node(const DataObject&,bool skipswitch=false);
    static osg::StateSet* stateSet(DataObject&);
    template <class T>
    static T*		setNode( DataObject& obj, T* nd )
			{ setNodeOf( obj, (osg::Node*)nd ); return nd; }

    template <class T> T* addNodeState( T* ns )
			{
			    doAddNodeState( dynamic_cast<OSGNodeState*>(ns) );
			    return ns;
			}
    OSGNodeState*	removeNodeState(OSGNodeState*);
    OSGNodeState*	getNodeState(int idx);

    void		requestSingleRedraw() override;

    static void		setCommonViewer(osgViewer::CompositeViewer*);
    static osgViewer::CompositeViewer* getCommonViewer();

protected:
			OSGDataObject();
			~OSGDataObject();

    const char*		backendKey() const override;
    void		setID(const VisID&) override;
    void		setName(const char*) override;

    osg::StateSet*	getStateSet();
    void		doAddNodeState(OSGNodeState*);

    template <class T>
    T*			setNode( T* node )
			{
			    setNodeInternal( (osg::Node*)node );
			    return node;
			}
			//!<Must be called during construction.

    void		updateNodemask();

    bool		serialize(const char* filename,
				  bool binary=false ) override;

private:
    void		setUiName(const uiString&) override;

    void		enableTraversal(unsigned int mask,
					bool yn=true) override;
    void		setNodeInternal(osg::Node*);
    static void		setNodeOf(DataObject&,osg::Node*);
    void		updateNodeData();
    void		updateOffSwitch() override;

    RefObjectSet<OSGNodeState>	nodestates_;
    osg::Node*		node_		= nullptr;
    osg::Switch*	offswitch_	= nullptr;

    static osgViewer::CompositeViewer* commonviewer_;
};

} // namespace visBase
