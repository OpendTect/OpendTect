/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdataobject.h"
#include "visdataman.h"
#include "iopar.h"
#include "ptrman.h"
#include "visdata.h"
#include "visselman.h"
#include <iostream>
#include <typeinfo>

namespace visBase
{
VisID DataManager::getID( const osg::Node* node ) const
{
    if ( !node )
	return VisID::udf();

    Threads::Locker locker( lock_ );
    const int sz = nrObjects();
    for ( int idx=0; idx<sz; idx++ )
    {
	ConstRefMan<DataObject> dataobj = objects_[idx];
	mDynamicCastGet(const OSGDataObject*,osgobj,dataobj.ptr())
	if ( osgobj && osgobj->node(true) == node )
	    return dataobj->id();
    }

    return VisID::udf();
}


} // namespace visBase
