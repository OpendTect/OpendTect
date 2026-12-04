/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgnodestate.h"

#include <algorithm>


visBase::VSGNodeState::VSGNodeState()
{}


visBase::VSGNodeState::~VSGNodeState()
{}


void visBase::VSGNodeState::doAdd( void* attr )
{
    vsg::Object* obj = static_cast<vsg::Object*>( attr );
    if ( !obj )
	return;

    for ( const auto& existing : attributes_ )
    {
	if ( existing.get()==obj )
	{
	    pErrMsg("Attribute is present");
	    return;
	}
    }

    attributes_.push_back( vsg::ref_ptr<vsg::Object>(obj) );
}


void visBase::VSGNodeState::doRemove( void* attr )
{
    vsg::Object* obj = static_cast<vsg::Object*>( attr );
    if ( !obj )
	return;

    const vsg::ref_ptr<vsg::Object> objref( obj );
    attributes_.erase( std::remove(attributes_.begin(), attributes_.end(),
				   objref),
		       attributes_.end() );
}
