/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visnormals.h"
#include "trigonometry.h"
#include "thread.h"
#include "paralleltask.h"

namespace visBase
{
int Normals::nextID( int previd ) const
{
    Threads::MutexLocker lock( mutex_ );

    const int sz = nrNormals();

    int res = previd+1;
    while ( res<sz )
    {
	if ( unusednormals_.indexOf(res)==-1 )
	    return res;
    }

    return -1;
}


NormalListAdapter::~NormalListAdapter()
{
}


} // namespace visBase
