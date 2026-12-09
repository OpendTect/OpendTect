/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visnodebundle.h"

#include "visdata.h"


mImplFactory1Param( visBase::NodeBundleGroup, visBase::DataObject&,
		    visBase::NodeBundleGroup::factory )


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


visBase::NodeBundleGroup::~NodeBundleGroup()
{
}


visBase::NodeBundleGroup* visBase::NodeBundleGroup::get( DataObject& obj )
{
    return dCast(NodeBundleGroup*,obj.nodeBundle());
}


const visBase::NodeBundleGroup* visBase::NodeBundleGroup::get(
						const DataObject& obj )
{
    return dCast(const NodeBundleGroup*,obj.nodeBundle());
}


visBase::NodeBundleGroup* visBase::NodeBundleGroup::create( DataObject& obj,
							const char* backendkey )
{
    return factory().create( backendkey, obj );
}
