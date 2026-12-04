#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "sharedobject.h"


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
