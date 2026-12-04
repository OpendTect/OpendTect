#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visvsgmod.h"

#include "notify.h"
#include "visdata.h"

#include <vsg/core/Object.h>

namespace vsg { class Node; class Switch; class Viewer; }
namespace vsgGeo { class Updater; }


namespace visBase
{

class VSGNodeState;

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


/*!\brief VSG half of a visual. The parented node is a vsg::Switch, because a
    vsg::Node does not know its parents. The content node is that switch's
    only child, so turnOn and the traversal mask only change the child mask.
*/

mExpClass(visVSG) VSGDataObject : public virtual DataObject
{
public:
    const char*			backendKey() const override;

    static VisID		getID(const vsg::Node*);

    void			setPixelDensity(float) override;

    vsg::Node*			node(bool skipswitch=false);
    const vsg::Node*		node(bool skipswitch=false) const;

    template <class T> T*	addNodeState( T* ns )
				{ doAddNodeState((VSGNodeState*)ns); return ns; }
    VSGNodeState*		removeNodeState(VSGNodeState*);
    VSGNodeState*		getNodeState(int);

    void			requestSingleRedraw() override;
    void			setNode(vsg::Node*);

    static void			setCommonViewer(vsg::Viewer*);
    static Notifier<VSGDataObject>& commonViewerChanged();
    static vsg::Viewer*		getCommonViewer();
    static vsgGeo::Updater*	getUpdater();

protected:
				VSGDataObject();
				~VSGDataObject();

    void			setID(const VisID&) override;
    void			setName(const char*) override;

    static void			compileNode(vsg::Object*);
    static void			releaseNode(vsg::Object*);

    bool			serialize(const char* filename,
					  bool binary=false) override;

private:

    void			setUiName(const uiString&) override;
    void			enableTraversal(unsigned int mask,
						bool yn=true) override;
    void			updateOffSwitch() override;
    void			updateNodeData();
    void			applyChildMask();
    void			doAddNodeState(VSGNodeState*);

    RefObjectSet<VSGNodeState>	nodestates_;
    vsg::Node*			node_		= nullptr;
    vsg::Switch*		offswitch_	= nullptr;
};

} // namespace visBase
