#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "factory.h"
#include "sharedobject.h"
#include "stringview.h"


namespace visBase
{

/*!\brief Shared base for rendering state. Backend classes supply the
    scene-graph attributes.
*/

mExpClass(visBase) NodeState : public SharedObject
{
public:

    virtual void	setPixelDensity(float)			{}

protected:
			NodeState();
			~NodeState();

    template <class T>
    T*			addAttribute( T* attr )
			{
			    doAdd( attr );
			    return attr;
			}

    template <class T>
    void		removeAttribute( T* attr )
			{
			    doRemove( attr );
			}

    virtual void	doAdd(void*)				{}
    virtual void	doRemove(void*)				{}
};

} // namespace visBase


/* mCreateNodeState in the class declaration, mCreateNodeStateEntry in the .cc.
   For a NodeState made per backend: create() returns the subclass registered
   for the backend key (mDefaultFactoryInstantiation), or null for an empty
   key. Same role as mCreateDataObj / mCreateFactoryEntry for DataObjects. */
#define mCreateNodeState(clss)					\
public:								\
    static RefMan<clss>		create(const char* backendkey);	\
				mDefineFactoryInClass(clss,factory)

#define mCreateNodeStateEntry(clss)				\
mImplFactory( clss, clss::factory )				\
RefMan<clss> clss::create( const char* backendkey )		\
{								\
    if ( StringView(backendkey).isEmpty() )			\
	return nullptr;						\
								\
    return clss::factory().create( backendkey );		\
}
