#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "thread.h"
#include "visbackend.h"
#include "visdatagroup.h"
#include "vismaterial.h"


namespace visBase
{

class EventCatcher;
class Transformation;

/*!
\brief Base class for all objects that are visual on the scene.
*/

enum RenderMode { RenderBackSide=-1, RenderBothSides, RenderFrontSide };


mExpClass(visBase) VisualObject : public DataObject
{
public:
    virtual void		setMaterial(Material*)			= 0;
    virtual Material*		getMaterial()				= 0;

    virtual bool		getBoundingBox(Coord3& min,Coord3& max) const;
    virtual void		setSceneEventCatcher(EventCatcher*)	{}

    void			setSelectable(bool yn)	{ isselectable=yn; }
    bool			selectable() const override
				{ return isselectable; }
    NotifierAccess*		selection() override	{ return &selnotifier; }
    NotifierAccess*		deSelection() override	{return &deselnotifier;}
    NotifierAccess*		rightClicked() override { return &rightClick; }
    const TypeSet<VisID>*	rightClickedPath() const override;
    const EventInfo*		rightClickedEventInfo() const{return rcevinfo;}

protected:
				VisualObject(const char* backendkey,
					     bool selectable=false);
				~VisualObject();

    void			triggerSel() override
				{ if (isselectable) selnotifier.trigger(); }
    void			triggerDeSel() override
				{ if (isselectable) deselnotifier.trigger(); }
    void			triggerRightClick(const EventInfo*) override;

private:
    bool			isselectable;
    Notifier<VisualObject>	selnotifier;
    Notifier<VisualObject>	deselnotifier;
    Notifier<VisualObject>	rightClick;
    const EventInfo*		rcevinfo = nullptr;
};


mExpClass(visBase) VisualObjectImpl : public VisualObject
{
public:

    void		setRightHandSystem( bool yn ) override
			{ righthandsystem_=yn; }
    bool		isRightHandSystem() const override
			{ return righthandsystem_; }

    void		setLockable();
			/*!<Will enable lock functionality.
			   \note Must be done before giving away the SoNode with
			   getInventorNode() to take effect */
    void		readLock();
    void		readUnLock();
    bool		tryReadLock();
    void		writeLock();
    void		writeUnLock();
    bool		tryWriteLock();

    void		setMaterial(Material*) override;
    const Material*	getMaterial() const { return material_.ptr(); }
    Material*		getMaterial() override;

    static const char*	sKeyMaterialID(); //Remove
    static const char*	sKeyMaterial();
    static const char*	sKeyIsOn();

    NotifierAccess*	materialChange();

    virtual bool	usePar(const IOPar&);
    virtual void	fillPar(IOPar&) const;

protected:

    int			addChild(DataObject*);
			//!<\returns new child index
    template <class T>
    int			addChild( RefMan<T>& obj )
			{ return addChild( static_cast<DataObject*>(obj.ptr()) ); }
    void		removeChild(DataObject*);
    template <class T>
    void		removeChild( RefMan<T>& obj )
			{ removeChild( static_cast<DataObject*>(obj.ptr()) ); }
    int			childIndex(const DataObject*) const;
    template <class T>
    int			childIndex( const RefMan<T>& obj ) const
			{ return childIndex(
				static_cast<const DataObject*>(obj.ptr()) ); }


			VisualObjectImpl(const char* backendkey,
					 bool selectable);
    virtual		~VisualObjectImpl();

    virtual void	materialChangeCB(CallBacker*);
			/*!< Called when the material changes. Empty here:
			     the backend's material applies the change itself.
			     Subclasses override it to react to the change. */

    void		setGroupNode(DataObjectGroup*);
			/*!< The other object's group becomes this object's
			     node; children and state move into it. Must be
			     called during construction. */
    void		setChildGroup(DataObjectGroup&);
			/*!< The group that holds this object's children,
			     instead of the current one. Existing children
			     move into it, in order. The group does not pass
			     settings down to the children. */

    RefMan<Material>	material_;
    bool		righthandsystem_ = true;

private:

    RefMan<DataObjectGroup>	children_;
};

mLockerClassImpl( visBase, VisualReadLockLocker, VisualObjectImpl,
		  readLock(), readUnLock(), tryReadLock() )
mLockerClassImpl( visBase, VisualWriteLockLocker, VisualObjectImpl,
		  writeLock(), writeUnLock(), tryWriteLock() )

} // namespace visBase
