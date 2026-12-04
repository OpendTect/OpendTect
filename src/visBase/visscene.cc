/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visscene.h"

#include "iopar.h"
#include "mouseevent.h"
#include "settings.h"
#include "stringview.h"
#include "threadwork.h"
#include "visbackend.h"
#include "viscamera.h"
#include "visdataman.h"
#include "visevent.h"
#include "vislight.h"
//#include "vismarkerset.h"	// SimpleNodes
//#include "visobject.h"	// Visuals
#include "vispolygonoffset.h"
#include "visselman.h"

#define mDefaultFactor	1
#define mDefaultUnits	200


mImplFactory( visBase::Scene, visBase::Scene::factory )

RefMan<visBase::Scene> visBase::Scene::create( const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<Scene>( dynamic_cast<Scene*>(created) );
}


visBase::DataObject* visBase::Scene::createInternal( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Scene> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Scene::getStaticClassName()
{
    return "visBase::Scene";
}


const char* visBase::Scene::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Scene::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Scene::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


namespace visBase
{

static TypeSet<int> sortedfixedidxs_;

Scene::Scene( const char* backendkey )
    : DataObject(backendkey)
    , DataObjectGroup(backendkey)
    , nameChanged(this)
    , contextIsUp(this)
{
    ref();
    if ( isVSGBackend(backendkey) )
    {
	updatequeueid_ = Threads::WorkManager::twm().addQueue(
				Threads::WorkManager::Manual, "Scene update" );
	for ( fixedidx_=0; fixedidx_<sortedfixedidxs_.size(); fixedidx_++ )
	{
	    if ( fixedidx_ != sortedfixedidxs_[fixedidx_] )
		break;
	}

	sortedfixedidxs_.insert( fixedidx_, fixedidx_ );
	unRefNoDelete();
	return;
    }

    events_ = EventCatcher::create( backendkey );
    light_ = Light::create( backendkey );
    light_->turnOn( false );
    light_->setAmbient( 0 );
    light_->setLightNum( 1 );
    polygonoffset_ = PolygonOffset::create( backendkey );

    float units = mDefaultUnits;
    float factor = mDefaultFactor;

    PtrMan<IOPar> settings = Settings::common().subselect( sKeyOffset() );
    if ( settings )
    {
	settings->get( sKeyFactor(), factor );
	settings->get( sKeyUnits(), units );
    }

    polygonoffset_->setFactor( factor );
    polygonoffset_->setUnits( units );

    events_->nothandled.notify( mVisCB(Scene::mousePickCB) );

    updatequeueid_ = Threads::WorkManager::twm().addQueue(
                                Threads::WorkManager::Manual, "Scene update" );

    for ( fixedidx_=0; fixedidx_<sortedfixedidxs_.size(); fixedidx_++ )
    {
	if ( fixedidx_ != sortedfixedidxs_[fixedidx_] )
	    break;
    }

    sortedfixedidxs_.insert( fixedidx_, fixedidx_ );
    unRefNoDelete();
}


bool Scene::saveCurrentOffsetAsDefault() const
{
    fillOffsetPar( Settings::common() );
    return Settings::common().write( true );
}


float Scene::getPolygonOffsetFactor() const
{ return polygonoffset_ ? polygonoffset_->getFactor() : 1.f; }


float Scene::getPolygonOffsetUnits() const
{ return polygonoffset_ ? polygonoffset_->getUnits() : 200.f; }


void Scene::setCamera( Camera* cam )
{
    if ( camera_ )
    {
        pErrMsg( "Should not be set");
        return;
    }

    camera_ = cam;
    mAttachVisCB( camera_->postDraw, Scene::runUpdateQueueCB );
}


Scene::~Scene()
{
    detachAllNotifiers();

    Threads::WorkManager::twm().removeQueue( updatequeueid_, false );
    removeAll();
    if ( events_ )
	events_->nothandled.remove( mVisCB(Scene::mousePickCB) );
    sortedfixedidxs_.removeSingle( sortedfixedidxs_.indexOf(fixedidx_) );
}


void Scene::runUpdateQueueCB(CallBacker *)
{
    if ( !visualizationthread_ )
        setVisualizationThread( Threads::currentThread() );

    Threads::WorkManager::twm().executeQueue( updatequeueid_ );
}


void Scene::addObject( DataObject* dataobj )
{
//    mDynamicCastGet( VisualObject*, vo, dataobj );	// Visuals
//    if ( vo ) vo->setSceneEventCatcher( events_.ptr() );
    DataObjectGroup::addObject( dataobj );
}


void Scene::setBackgroundColor( const OD::Color& col )
{
    if ( camera_ )
	camera_->setBackgroundColor( col );
}


OD::Color Scene::getBackgroundColor() const
{
    return camera_ ? camera_->getBackgroundColor()
		   :  OD::Color::NoColor();
}


void Scene::setCameraLightIntensity( float )
{
}


float Scene::getCameraLightIntensity() const
{
    return 1.0f;
}


void Scene::setCameraAmbientLight( float )
{
}


float Scene::getCameraAmbientLight() const
{
    return 1.0f;
}


Light* Scene::getDirectionalLight()
{
    return light_.ptr();
}


const Light* Scene::getDirectionalLight() const
{
    return light_.ptr();
}


Camera* Scene::getCamera()
{
    return camera_.ptr();
}


const Camera* Scene::getCamera() const
{
    return camera_.ptr();
}


void Scene::setName( const char* newname )
{
    DataObjectGroup::setName( newname );
    nameChanged.trigger();
}


bool Scene::blockMouseSelection( bool yn )
{
    const bool res = blockmousesel_;
    blockmousesel_ = yn;
    return res;
}


EventCatcher& Scene::eventCatcher() { return *events_.ptr(); }


void Scene::mousePickCB( CallBacker* cb )
{
    if ( blockmousesel_ )
	return;

    mCBCapsuleUnpack(const EventInfo&,eventinfo,cb);
    if ( !isPickable() && eventinfo.pickedobjids.isEmpty() )
	return;

    if ( events_->isHandled() )
    {
	if ( eventinfo.type==MouseClick )
	    mousedownid_.setUdf();
	return;
    }

    if ( eventinfo.dragging )
    {
	const TabletInfo* ti = TabletInfo::currentState();
	if ( ti && ti->maxPostPressDist()<5 )
	    events_->setHandled();
	else
	    mousedownid_.setUdf();

	return;
    }

    if ( eventinfo.type!=MouseClick ) return;
    if ( OD::middleMouseButton(eventinfo.buttonstate_) ) return;

    if ( eventinfo.pressed )
    {
	mousedownid_.setUdf();

	const int sz = eventinfo.pickedobjids.size();
	for ( int idx=0; idx<sz; idx++ )
	{
	    const DataObject* dataobj =
			    DM().getObject(eventinfo.pickedobjids[idx]);
	    if ( !dataobj )
		continue;

	    if ( dataobj->selectable() || dataobj->rightClickable() )
	    {
		mousedownid_ = eventinfo.pickedobjids[idx];
		break;
	    }
	}
    }
    else
    {
	const int sz = eventinfo.pickedobjids.size();
	if ( !sz && !mousedownid_.isValid() )
	{
	    if ( !OD::shiftKeyboardButton(eventinfo.buttonstate_) &&
		 !OD::ctrlKeyboardButton(eventinfo.buttonstate_) &&
		 !OD::altKeyboardButton(eventinfo.buttonstate_) )
	    {
		DM().selMan().deSelectAll();
		events_->setHandled();
	    }
	}

	bool markerclicked = false;

	for ( int idx=0; idx<sz; idx++ )
	{
	    DataObject* dataobj = DM().getObject(eventinfo.pickedobjids[idx]);
	    if ( !dataobj ) continue;

	    const bool idisok = markerclicked || mousedownid_==dataobj->id();
	    if ( !idisok ) continue;

	    if ( dataobj->rightClickable() &&
		 OD::rightMouseButton(eventinfo.buttonstate_) &&
		 dataobj->rightClicked() )
	    {
//		mDynamicCastGet( MarkerSet*, emod, dataobj );	// SimpleNodes
//		if ( emod )
//		{
//		    markerclicked = true;
//		    continue;
//		}
		dataobj->triggerRightClick(&eventinfo);
		events_->setHandled();
	    }
	    else if ( dataobj->selectable() )
	    {
		if ( OD::shiftKeyboardButton(eventinfo.buttonstate_) &&
		      !OD::ctrlKeyboardButton(eventinfo.buttonstate_) &&
		      !OD::altKeyboardButton(eventinfo.buttonstate_) )
		{
		    DM().selMan().select( mousedownid_, true );
		    events_->setHandled();
		}
		else if ( !OD::shiftKeyboardButton(eventinfo.buttonstate_)&&
		      !OD::ctrlKeyboardButton(eventinfo.buttonstate_) &&
		      !OD::altKeyboardButton(eventinfo.buttonstate_) )
		{
		    DM().selMan().select( mousedownid_, false );
		    events_->setHandled();
		}
	    }

	    break;
	}
    }

    //Note:
    //Don't call setHandled, since that will block all other event-catchers
    //(Does not apply for OSG. Every scene has only one EventCatcher. JCG)
}


void Scene::fillOffsetPar( IOPar& par ) const
{
    IOPar offsetpar;
    offsetpar.set( sKeyFactor(), polygonoffset_->getFactor() );
    offsetpar.set( sKeyUnits(), polygonoffset_->getUnits() );
    par.mergeComp( offsetpar, sKeyOffset() );
}

} // namespace visBase
