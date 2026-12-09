#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "refcount.h"
#include "visdata.h"

namespace visBase
{

mExpClass(visBase) DataObjectGroup : public DataObject
{
public:

    static RefMan<DataObjectGroup> create(const char* backendkey);
				//!< A plain group with a group node
				//!< of that backend
    static const char*		getStaticClassName();
    const char*			getClassName() const override;

    void			setPassSettingsDown( bool yn )
				{ passdown_ = yn; }
				/*!< Whether the right-hand system, pixel
				     density and display transformation are
				     passed to the children (default true) */
    bool			passesSettingsDown() const
				{ return passdown_; }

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
				DataObjectGroup(const char* backendkey);
				~DataObjectGroup();

    void			attachNode(DataObject*);
    void			insertNode(int idx,DataObject*);
    void			detachNode(DataObject*);
				//!< Through the group's node bundle

    bool			righthandsystem_ = true;
    float			pixeldensity_;

private:

				mOD_DisableCopy(DataObjectGroup);

    void			handleNewObj(DataObject*);

    RefObjectSet<DataObject>	objects_;
    bool			separate_ = true;
    bool			passdown_ = true;

};

} // namespace visBase
