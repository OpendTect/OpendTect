/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visnodebundle.h"

#include "visdata.h"


mImplFactory1Param( visBase::NodeBundle, visBase::DataObject&,
		    visBase::NodeBundle::groupFactory )


visBase::NodeBundle::NodeBundle( DataObject& owner )
    : owner_(owner)
{
}


visBase::NodeBundle::~NodeBundle()
{
}


void visBase::NodeBundle::install( DataObject& obj, NodeBundle* nb )
{
    obj.setNodeBundle( nb );
}


visBase::NodeBundle* visBase::NodeBundle::createGroup( DataObject& obj,
							const char* backendkey )
{
    return groupFactory().create( backendkey, obj );
}
