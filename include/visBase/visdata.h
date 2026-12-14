#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "sharedobject.h"
#include "uistring.h"
#include "visdataman.h"

class SoNode;


#define mVisTrans visBase::Transformation

namespace visBase
{

class DataManager;
class EventInfo;
class NodeBundle;
class NodeState;
class Scene;
class SelectionManager;
class Transformation;


// Visualization traversal bitmasks defined by OpendTect
inline unsigned int cNoTraversalMask()			{ return 0; }
inline unsigned int cAllTraversalMask()			{ return 0xFFFFFFFF; }
inline unsigned int cEventTraversalMask()		{ return 0x00000001; }
inline unsigned int cBBoxTraversalMask()		{ return 0x00000002; }

inline unsigned int cActiveIntersecTraversalMask()	{ return 0x00000004; }
inline unsigned int cPassiveIntersecTraversalMask()	{ return 0x00000008; }
inline unsigned int cIntersectionTraversalMask()
{ return cActiveIntersecTraversalMask() | cPassiveIntersecTraversalMask(); }
inline unsigned int cDraggerIntersecTraversalMask()	{ return 0x00000010; }


/*!\brief
DataObject is the base class off all objects that are used in Visualization and
ought to be shared in visBase::DataManager. The DataManager owns all the
objects and is thus the only one that is allowed to delete it. The destructors
on the inherited classes should thus be protected.
*/

mExpClass(visBase) DataObject : public SharedObject
{
public:

    virtual const char*		getClassName() const	{ return "Not impl"; }

    virtual bool		isOK() const		{ return true; }

    VisID			id() const		{ return id_; }
    virtual const char*		backendKey() const
				{ return backendkey_.buf(); }
				//!< The key the object was made with

    void			setID(const VisID&);

    BufferString		getName() const override;
    const StringBase&		name() const override;
    virtual void		setName(const char*) override;
    uiString			uiName() const;
    void			setUiName(const uiString&);
    mDeprecated("Use setUiName") void setName( const uiString& uistr )
				{ setUiName(uistr); }

    void			enableTraversal(unsigned int mask,bool yn=true);
    bool			isTraversalEnabled(unsigned int mask) const;
    unsigned int		traversalMask() const	{ return enabledmask_; }

    NodeBundle*			nodeBundle()		{ return nodebundle_; }
    const NodeBundle*		nodeBundle() const	{ return nodebundle_; }
				/*!< Null for objects without a node */

    template <class T> T*	addNodeState( T* ns )
				{ doAddNodeState( ns ); return ns; }
    NodeState*			removeNodeState(NodeState*);
    NodeState*			getNodeState(int idx);

    inline SoNode*		getInventorNode()	{ return nullptr; }
    inline const SoNode*	getInventorNode() const	{ return nullptr; }

    virtual bool		turnOn(bool yn);
    virtual bool		isOn() const		{ return ison_; }
    void			requestSingleRedraw();

    bool			isPickable(bool actively=true) const;
    void			setPickable(bool actively,bool passively=true);
				/*!<actively: mouse click/drag, key press, etc.
				    passively: hovering (e.g. status info) */

    virtual bool		rightClickable() const	{ return selectable(); }
    virtual bool		selectable() const	{ return false; }
    void			select() const;
				/*<! Is here for convenience. Will rewire to
				     SelectionManager.	*/
    void			deSelect() const;
				/*<! Is here for convenience. Will rewire to
				     SelectionManager.	*/
    void			updateSel() const;
				/*<! Is here for convenience. Will rewire to
				     SelectionManager.	*/

    virtual bool		isSelected() const;
    virtual NotifierAccess*	selection()		{ return nullptr; }
    virtual NotifierAccess*	deSelection()		{ return nullptr; }
    virtual NotifierAccess*	rightClicked()		{ return nullptr; }
    virtual const TypeSet<VisID>* rightClickedPath() const{ return nullptr; }

    virtual void		setDisplayTransformation(const mVisTrans*);
				/*!< All positions going from the outside
				     world to the vis should be transformed
				     with this transform. This enables us
				     to have different coord-systems outside
				     OI, e.g. we can use UTM coords
				     outside the vis without loosing precision
				     in the vis.
				 */
    virtual const mVisTrans*	getDisplayTransformation() const
				{ return nullptr; }
				/*!< All positions going from the outside
				     world to the vis should be transformed
				     with this transform. This enables us
				     to have different coord-systems outside
				     OI, e.g. we can use UTM coords
				     outside the vis without loosing precision
				     in the vis.
				 */
    virtual void		setRightHandSystem(bool yn)	{}
				/*!<Sets whether the coordinate system is
				    right or left handed. */
    virtual bool		isRightHandSystem() const	{ return true; }

    static float		getDefaultPixelDensity();
    static void			setDefaultPixelDensity(float);
				/* Will only affect objects to be created */

    virtual void		setPixelDensity(float dpi);
    virtual float		getPixelDensity() const;

    virtual const char*		errMsg() const	{ return nullptr; }

    virtual bool		serialize(const char* filename,
					  bool binary=false);
    const char*			serializeExtension() const;
				//!< From the backend; null without a node

    static void			setVisualizationThread(const void*);
				//!<Call only once from initialization
    static bool			isVisualizationThread();

    /* A DataObjectGroup method cannot be cast to CallBacker::* because
       DataObject is a virtual base. This one can: CallBacker is a
       non-virtual base of DataObject, and the relay recovers the real
       object. Each method gets its own function, so detach still matches. */
    template <class T, void (T::*M)(CallBacker*)>
    static CallBackFunction	visCBFn()
				{
				    return static_cast<CallBackFunction>(
					&DataObject::template dispatchVisCB<T,M> );
				}

protected:
				explicit DataObject(const char* backendkey=nullptr);
				~DataObject();

    friend class		SelectionManager;
    friend class		Scene;

    unsigned int		enabledmask_;
    virtual void		triggerSel()				{}
				/*!<Is called everytime object is selected.*/
    virtual void		triggerDeSel()				{}
				/*!<Is called everytime object is deselected.*/
    virtual void		triggerRightClick(const EventInfo* =nullptr)
				{}

private:

    template <class T, void (T::*M)(CallBacker*)>
    void			dispatchVisCB( CallBacker* sender )
				{
				    if ( T* self = dCast(T*,this) )
					(self->*M)( sender );
				}

    friend class		NodeBundle;
    void			setNodeBundle(NodeBundle*);
    void			doAddNodeState(NodeState*);

    VisID			id_;
    const BufferString		backendkey_;
    bool			ison_			= true;
    uiString			uiname_;
    NodeBundle*			nodebundle_		= nullptr;
    static const void*		visualizationthread_;
};

template <class T> struct VisCBClass		{ using Type = T; };
template <class T> struct VisCBClass<T&>	{ using Type = T; };

} // namespace visBase

/* Same arguments as mAttachCB / mDetachCB / mCB. Use these when the method
   belongs to a class that reaches DataObject through a virtual base, such as
   visSurvey::Scene (virtual visBase::Scene). Elsewhere use the normal macros. */
#define mVisCB( method ) \
    CallBack( static_cast<CallBacker*>(this), \
	::visBase::DataObject::visCBFn< \
	    ::visBase::VisCBClass<decltype(*this)>::Type,&method>() )

#define mAttachVisCB( notifier, method ) \
    attachCB( (notifier), mVisCB(method), false )

#define mDetachVisCB( notifier, method ) \
    detachCB( (notifier), mVisCB(method) )

/* Concrete DataObject: mCreateDataObj(clss) in the class declaration,
   mCreateFactoryEntry(clss) in the .cc; create() makes it with new.
   DataObject made per backend (abstract, one subclass per backend):
   mCreateBackendDataObj(clss) and mCreateBackendFactoryEntry(clss);
   create() returns the subclass registered for the backend key in the
   class's own factory. The backend subclasses register there with
   mDefaultFactoryInstantiation. */

#define mCreateDataObjImpl(clss)				\
RefMan<clss> clss::create( const char* backendkey )		\
{								\
    return RefMan<clss>( dCast(clss*,				\
			    clss::createInternal(backendkey)) ); \
}								\
visBase::DataObject* clss::createInternal( const char* backendkey ) \
{								\
    if ( StringView(backendkey).isEmpty() )			\
	return nullptr;						\
								\
    RefMan<clss> ret = new clss( backendkey );			\
    if ( !ret )							\
	return nullptr;						\
								\
    ret.setNoDelete( true );					\
    return ret.ptr();						\
}

#define mCreateBackendDataObjImpl(clss)				\
mImplFactory( clss, clss::factory )				\
RefMan<clss> clss::create( const char* backendkey )		\
{								\
    return RefMan<clss>( dCast(clss*,				\
			    clss::createInternal(backendkey)) ); \
}								\
visBase::DataObject* clss::createInternal( const char* backendkey ) \
{								\
    if ( StringView(backendkey).isEmpty() )			\
	return nullptr;						\
								\
    RefMan<clss> ret = clss::factory().create( backendkey );	\
    if ( !ret )							\
	return nullptr;						\
								\
    ret.setNoDelete( true );					\
    return ret.ptr();						\
}

#define mCreateDataObjNamesImpl(clss)				\
const char* clss::getStaticClassName() { return #clss; }	\
const char* clss::getClassName() const				\
{ return clss::getStaticClassName(); }				\
const char* clss::sFactoryKeyword() { return #clss; }		\
void clss::initClass()						\
{ visBase::DataManager::factory().addCreator(			\
		    createInternal, getStaticClassName() ); }

#define mCreateDataObj(clss)					\
private:							\
				mOD_DisableCopy(clss);		\
    static visBase::DataObject* createInternal(const char*);	\
protected:							\
				explicit clss(const char*);	\
public:								\
    static RefMan<clss>		create(const char* backendkey);	\
    static void			initClass();			\
    static const char*		getStaticClassName();		\
    static const char*		sFactoryKeyword();		\
    const char*			getClassName() const override

#define mCreateBackendDataObj(clss)				\
    mCreateDataObj(clss);					\
    mDefineFactoryInClass(clss,factory)

#define mCreateFactoryEntry( clss )				\
mCreateDataObjImpl( clss )					\
mCreateDataObjNamesImpl( clss )

#define mCreateBackendFactoryEntry( clss )			\
mCreateBackendDataObjImpl( clss )				\
mCreateDataObjNamesImpl( clss )
