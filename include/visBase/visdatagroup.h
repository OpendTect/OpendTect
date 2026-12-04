#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "factory.h"
#include "refcount.h"
#include "visdata.h"

namespace visBase
{

mExpClass(visBase) DataObjectGroup : public virtual DataObject
{
public:
				mCreateDataObj(DataObjectGroup);
				mDefineFactoryInClass(DataObjectGroup,factory);

    void			setSeparate( bool yn=true ) { separate_=yn; }
				/*! Set directly after creation, othersize
				    it won't have effect */

    virtual int			size() const;
    virtual void		addObject(DataObject*);
    void			addObject(const VisID&);
				/*!< Calls addObject( DataObject* ) */

    virtual void		insertObject(int idx,DataObject*);

    virtual int			getFirstIdx(const VisID&) const;
				/*!<\returns	the first index (there might be
						many instances) of the id in
						the group, or -1 if not found
				*/
    virtual int			getFirstIdx(const DataObject*) const;
				/*!<\returns	the first index (there might be
						many instances) of the object in
						the group, or -1 if not found
				*/

    virtual void		removeObject(int idx);
    virtual void		removeAll();
    virtual DataObject*		getObject(int idx);
    const DataObject*		getObject(int idx) const;

    void			setDisplayTransformation(const mVisTrans*)
								 override;
    const mVisTrans*		getDisplayTransformation() const override;
				/*!\returns the trans of the first child
					    with a trans, or null if none of
					    the childrens has a trans */
    void			setRightHandSystem(bool) override;
    bool			isRightHandSystem() const override;

    void			setPixelDensity(float dpi) override;
    float			getPixelDensity() const override
				{ return pixeldensity_; }

    Notifier<DataObjectGroup>	change; //triggers on add/insert/remove

protected:
				~DataObjectGroup();

    virtual void		attachNode(DataObject*);
    virtual void		insertNode(int idx,DataObject*);
    virtual void		detachNode(DataObject*);

    bool			righthandsystem_ = true;
    float			pixeldensity_;

private:

    void			handleNewObj(DataObject*);

    RefObjectSet<DataObject>	objects_;
    bool			separate_ = true;

};

} // namespace visBase
