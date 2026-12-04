/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visdatagroup.h"

#include "stringview.h"
#include "visdataman.h"


mImplFactory( visBase::DataObjectGroup, visBase::DataObjectGroup::factory )

RefMan<visBase::DataObjectGroup> visBase::DataObjectGroup::create(
						const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<DataObjectGroup>( dynamic_cast<DataObjectGroup*>(created) );
}


visBase::DataObject* visBase::DataObjectGroup::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<DataObjectGroup> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::DataObjectGroup::getStaticClassName()
{
    return "visBase::DataObjectGroup";
}


const char* visBase::DataObjectGroup::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::DataObjectGroup::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::DataObjectGroup::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


visBase::DataObjectGroup::DataObjectGroup( const char* backendkey )
    : DataObject( backendkey )
    , pixeldensity_(getDefaultPixelDensity())
    , change(this)
{
}


visBase::DataObjectGroup::~DataObjectGroup()
{
}


int visBase::DataObjectGroup::size() const
{
    return objects_.size();
}


void visBase::DataObjectGroup::handleNewObj( visBase::DataObject* no )
{
    no->setRightHandSystem( isRightHandSystem() );
    no->setPixelDensity( getPixelDensity() );
    change.trigger();
    requestSingleRedraw();
}


void visBase::DataObjectGroup::attachNode( visBase::DataObject* )
{
}


void visBase::DataObjectGroup::insertNode( int, visBase::DataObject* )
{
}


void visBase::DataObjectGroup::detachNode( visBase::DataObject* )
{
}


void visBase::DataObjectGroup::addObject( visBase::DataObject* no )
{
    if ( !no )
	return;

    objects_.add( no );
    attachNode( no );
    handleNewObj( no );
}


void visBase::DataObjectGroup::setDisplayTransformation( const mVisTrans* nt )
{
    for ( auto* obj : objects_ )
	obj->setDisplayTransformation( nt );
}


const mVisTrans* visBase::DataObjectGroup::getDisplayTransformation() const
{
    for ( const auto* obj : objects_ )
	if ( obj->getDisplayTransformation() )
	    return obj->getDisplayTransformation();

    return nullptr;
}


void visBase::DataObjectGroup::setRightHandSystem( bool yn )
{
    righthandsystem_ = yn;

    yn = isRightHandSystem();

    for ( auto* obj : objects_ )
	obj->setRightHandSystem( yn );
}


void visBase::DataObjectGroup::setPixelDensity( float dpi )
{
    DataObject::setPixelDensity( dpi );

    pixeldensity_ = dpi;
    for ( auto* obj : objects_ )
	obj->setPixelDensity( dpi );
}


bool visBase::DataObjectGroup::isRightHandSystem() const
{
    return righthandsystem_;
}


void visBase::DataObjectGroup::addObject( const VisID& nid )
{
    mDynamicCastGet(DataObject*,no,DM().getObject(nid));
    if ( !no )
	return;

    addObject( no );
}


void visBase::DataObjectGroup::insertObject( int insertpos,
					     visBase::DataObject* no )
{
    if ( !no )
	return;

    if ( insertpos>=size() )
	return addObject( no );

    objects_.insertAt( no, insertpos );
    insertNode( insertpos, no );
    handleNewObj( no );
}


int visBase::DataObjectGroup::getFirstIdx( const VisID& nid ) const
{
    const DataObject* sceneobj =
	(const DataObject*) DM().getObject(nid);

    if ( !sceneobj )
	return -1;

    return getFirstIdx( sceneobj );
}


int visBase::DataObjectGroup::getFirstIdx(
				const visBase::DataObject* sceneobj ) const
{
    return objects_.indexOf( sceneobj );
}


void visBase::DataObjectGroup::removeObject( int idx )
{
    if ( !objects_.validIdx(idx) )
	return;

    DataObject* sceneobject = objects_[idx];
    detachNode( sceneobject );
    objects_.removeSingle( idx );

    change.trigger();
    requestSingleRedraw();
}


void visBase::DataObjectGroup::removeAll()
{
    while ( size() )
	removeObject( 0 );
}


visBase::DataObject* visBase::DataObjectGroup::getObject( int idx )
{
    return objects_.validIdx( idx ) ? objects_.get( idx ) : nullptr;
}


const visBase::DataObject* visBase::DataObjectGroup::getObject( int idx ) const
{
    return getNonConst(*this).getObject( idx );
}
