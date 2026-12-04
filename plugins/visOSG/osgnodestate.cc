/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgnodestate.h"

#include "visosg.h"

#include <osg/StateAttribute>
#include <osg/StateSet>


visBase::OSGNodeState::OSGNodeState()
{}


visBase::OSGNodeState::~OSGNodeState()
{
    while ( !statesets_.isEmpty() )
	detachStateSet( statesets_[0] );
}


void visBase::OSGNodeState::doAdd( void* attr )
{
    doAdd( static_cast<osg::StateAttribute*>(attr) );
}


void visBase::OSGNodeState::doRemove( void* attr )
{
    doRemove( static_cast<osg::StateAttribute*>(attr) );
}


void visBase::OSGNodeState::attachStateSet( osg::StateSet* ns )
{
    if ( !ns )
	return;

    if ( statesets_.isPresent(ns) )
    {
	pErrMsg("Stateset is already attached");
	return;
    }

    statesets_ += ns;
    refOsgPtr( ns );

    for ( int idx=0; idx<attributes_.size(); idx++ )
	applyAttribute( ns, attributes_[idx] );
}


void visBase::OSGNodeState::detachStateSet( osg::StateSet* ns )
{
    if ( !ns || !statesets_.isPresent(ns) )
	return;

    statesets_ -= ns;

    for ( int idx=0; idx<attributes_.size(); idx++ )
	ns->removeAttribute( attributes_[idx] );

    unRefOsgPtr( ns );
}


void visBase::OSGNodeState::doAdd( osg::StateAttribute* attr )
{
    if ( !attr || attributes_.isPresent(attr) )
    {
	if ( attr )
	    pErrMsg("Attribute is present");
	return;
    }

    for ( int idx=0; idx<statesets_.size(); idx++ )
	statesets_[idx]->setAttribute( attr );

    attributes_ += attr;
    refOsgPtr( attr );
}


void visBase::OSGNodeState::doRemove( osg::StateAttribute* attr )
{
    if ( !attr || !attributes_.isPresent(attr) )
	return;

    for ( int idx=0; idx<statesets_.size(); idx++ )
	statesets_[idx]->removeAttribute( attr );

    attributes_ -= attr;
    unRefOsgPtr( attr );
}


void visBase::OSGNodeState::applyAttribute( osg::StateSet* ns,
					    osg::StateAttribute* attr )
{
    if ( ns )
	ns->setAttribute( attr );
}
