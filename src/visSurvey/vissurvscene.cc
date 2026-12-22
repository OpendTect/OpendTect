/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "objectset.h"
#include "stringview.h"
#include "visdataman.h"
#include "vissurvscene.h"

#include "visbackend.h"

#include "color.h"
#include "fontdata.h"
#include "iopar.h"
#include "keystrs.h"
#include "mousecursor.h"
#include "separstr.h"
#include "settingsaccess.h"
#include "survinfo.h"
#include "trckeyvalue.h"
#include "trckeyzsampling.h"
#include "uistring.h"
#include "uistrings.h"
#include "zdomain.h"

#include "visevent.h"
#include "visfaultdisplay.h"
#include "vismaterial.h"
#include "visrandomtrackdisplay.h"
#include "visselman.h"
#include "vissurvobj.h"
#include "vistransmgr.h"
#include "visvolumedisplay.h"


namespace visSurvey {

const char* Scene::sKeyShowAnnot()	{ return "Show text"; }
const char* Scene::sKeyShowScale()	{ return "Show scale"; }
const char* Scene::sKeyShowGrid()	{ return "Show grid"; }
const char* Scene::sKeyAnnotFont()	{ return "Annotation font"; }
const char* Scene::sKeyAnnotColor()	{ return "Annotation color"; }
const char* Scene::sKeyMarkerColor()	{ return "Marker color"; }
const char* Scene::sKeyShowCube()	{ return "Show cube"; }
const char* Scene::sKeyZStretch()	{ return "Z Stretch"; }
const char* Scene::sKeyZAxisTransform()	{ return "ZTransform"; }
const char* Scene::sKeyTopImageID()	{ return "TopImage.ID"; }
const char* Scene::sKeyBotImageID()	{ return "BotImage.ID"; }

static const char* sKeydTectScene()	{ return "dTect.Scene"; }
static const char* sKeyShowColTab()	{ return "Show ColTab"; }

static const char* sKeyChildID()	{ return "ID"; }
static const char* sKeyNrChild()	{ return "Number of Child"; }
static const char* childfix()		{ return "Child"; }
static const char* sKeyTopImage()	{ return "TopImage"; }
static const char* sKeyBottomImage()	{ return "BottomImage"; }
static const char* sKeyZScale()		{ return "Z Scale"; }


static ObjectSet<Scene>& knownScenes()
{
    mDefineStaticLocalObject( ObjectSet<Scene>*, scenes,
			      = new ObjectSet<Scene> );
    return *scenes;
}


RefMan<Scene> Scene::create( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Scene> scene = new Scene( backendkey );
    if ( !scene->basescene_ )
	return nullptr;

    return scene;
}


Scene* Scene::find( const visBase::Scene& base )
{
    for ( auto* scene : knownScenes() )
    {
	if ( scene->basescene_.ptr() == &base )
	    return scene;
    }

    return nullptr;
}


visBase::Scene& Scene::baseScene()
{
    return *basescene_;
}


const visBase::Scene& Scene::baseScene() const
{
    return *basescene_;
}


VisID Scene::id() const
{
    return basescene_ ? basescene_->id() : VisID::udf();
}


void Scene::setID( const VisID& visid )
{
    if ( basescene_ )
	basescene_->setID( visid );
}


const StringBase& Scene::name() const
{
    return basescene_ ? basescene_->name() : NamedObject::name();
}


BufferString Scene::getName() const
{
    return basescene_ ? basescene_->getName() : BufferString();
}


void Scene::setName( const char* nm )
{
    if ( basescene_ )
	basescene_->setName( nm );

    nameChanged.trigger();
}


uiString Scene::uiName() const
{
    return basescene_ ? basescene_->uiName() : uiString::empty();
}


void Scene::setUiName( const uiString& nm )
{
    if ( basescene_ )
	basescene_->setUiName( nm );
}


const char* Scene::backendKey() const
{
    return basescene_ ? basescene_->backendKey() : nullptr;
}


bool Scene::serialize( const char* filename, bool binary )
{
    return basescene_ ? basescene_->serialize( filename, binary ) : false;
}


const char* Scene::serializeExtension() const
{
    return basescene_ ? basescene_->serializeExtension() : nullptr;
}


Scene::Scene( const char* backendkey )
    : basescene_( visBase::Scene::create(backendkey) )
    , mouseposchange(this)
    , mousecursorchange(this)
    , keypressed(this)
    , mouseclicked(this)
    , sceneboundingboxupdated(this)
    , workareachanged(this)
    , nameChanged(this)
    , infopar_(*new IOPar)
    , zdomaininfo_(&SI().zDomainInfo())
    , zscale_( SI().zScale(false) )
{
    ref();
    knownScenes() += this;
    if ( !basescene_ || visBase::isVSGBackend(backendkey) )
    {
	unRefNoDelete();
	return;
    }

    basescene_->setRightHandSystem( SI().isRightHandSystem() );

    visBase::EventCatcher& events = basescene_->eventCatcher();
    mAttachCB( events.eventhappened, Scene::mouseCB );
    mAttachCB( events.eventhappened, Scene::mouseCursorCB );
    mAttachCB( events.eventhappened, Scene::keyPressCB );
    mAttachCB( events.nothandled, Scene::mouseCursorCB );
    mAttachCB( visBase::DM().selMan().selnotifier, Scene::selChangeCB );

    basescene_->setCameraAmbientLight( 1 );
    setup();
    unRefNoDelete();
}


Scene::~Scene()
{
    knownScenes() -= this;
    detachAllNotifiers();
    datatransform_ = nullptr;
    if ( tempzstretchtrans_ )
    {
	for ( int idx=0; idx<size(); idx++ )
	{
	    mDynamicCastGet(visBase::VisualObject*,vo,getObject(idx));
	    mDynamicCastGet(SurveyObject*,so,getObject(idx));
	    if ( vo )
		vo->setSceneEventCatcher( nullptr );
	    if ( so )
		so->setScene( nullptr );
	}
    }

    delete coordselector_;
    delete &infopar_;
}


void Scene::setEventHandled()
{
    basescene_->eventCatcher().setHandled();
}


void Scene::updateAnnotationText()
{
    if ( !annot_ )
	return;

    setAnnotText( 0, uiStrings::sInline() );
    setAnnotText( 1, uiStrings::sCrossline() );
    setAnnotText( 2, zDomainUserName() );

    const ZDomain::Info& zdom = zDomainInfo();
    TrcKeyZSampling scalecs = annot_->getTrcKeyZSampling();
    TypeSet<double> scalefac( 3, 1. );
    if ( zdom.isDepth() &&
	 ((zdom.isDepthMeter() && SI().depthsInFeet()) ||
	  (zdom.isDepthFeet() && !SI().depthsInFeet())) )
    {
	BufferString unitstr;
	if ( zdom.isDepthMeter() )
	{
	    scalecs.zsamp_.scale( mToFeetFactorD );
	    scalefac[2] = mToFeetFactorD;
	    unitstr = getDistUnitString( true, false );
	}
	else if ( zdom.isDepthFeet() )
	{
	    scalecs.zsamp_.scale( mFromFeetFactorD );
	    scalefac[2] = mFromFeetFactorD;
	    unitstr = getDistUnitString( false, false );
	}

	setAnnotText( 2,
		toUiString("%1 (%2)").arg(zDomainUserName()).arg(unitstr) );
	annot_->setScale( scalecs, scalefac.arr(), scalefac.size(), true);
    }
    else
    {
	scalecs.zsamp_.scale( sCast(float,zdom.userFactor()) );
	scalefac[2] = zdom.userFactor();
	annot_->setScale( scalecs, scalefac.arr(), scalefac.size(), true );
    }
}


void Scene::setup()
{
    annot_ = visBase::Annotation::create( backendKey() );
    annot_->setScene( basescene_.ptr() );

    const Settings& setts = Settings::common();
    BufferString font;
    const char* key = FontData::key( FontData::Graphics3D );
    setts.get( IOPar::compKey("Font.def",key), font );
    if ( font.isEmpty() )
	setts.get( IOPar::compKey(sKeydTectScene(),sKeyAnnotFont()), font );

    FontData fd;
    if ( !font.isEmpty() )
	fd.getFrom( font.buf() );
    annot_->setFont( fd );
    annot_->allowShading( SettingsAccess().doesUserWantShading(false) );

    const auto& sipars = SI().pars();
    const BufferString zscalekey =
	IOPar::compKey( sKeyZScale(), zDomainInfo().key() );
    const bool res = sipars.get(zscalekey,curzstretch_) ||
		     sipars.get(sKeyZStretch(),curzstretch_) ||
		     sipars.get(sKeyZScale(),curzstretch_);
    if ( !res && SI().zIsTime() )
    {
	const float dist = Math::Sqrt( SI().getArea(false) );
	curzstretch_ = 2.f * dist / SI().zRange().width();
	curzstretch_ /= sCast(float,zDomainInfo().userFactor());
    }

    const TrcKeyZSampling& tkzs = SI().sampling(true);
    updateTransforms( tkzs );
    setTrcKeyZSampling( tkzs );

    addInlCrlZObject( annot_.ptr() );
    updateAnnotationText();

#define mGetProp(type,var,defval,get,str,func) \
    type var = defval; \
    setts.get( IOPar::compKey(sKeydTectScene(),str), var ); \
    func( var );

    mGetProp( bool, showan, true, getYN, sKeyShowAnnot(), showAnnotText );
    mGetProp( bool, showsc, true, getYN, sKeyShowScale(), showAnnotScale );
    mGetProp( bool, showgr, true, getYN, sKeyShowGrid(), showAnnotGrid );

    mGetProp( OD::Color, mcol, getMarkerColor(), get,
	      sKeyMarkerColor(), setMarkerColor );
    mGetProp( OD::Color, acol, getAnnotColor(), get,
	      sKeyAnnotColor(), setAnnotColor );
}


void Scene::updateTransforms( const TrcKeyZSampling& tkzs )
{
    if ( !tempzstretchtrans_ )
    {
	tempzstretchtrans_ = mVisTrans::create( backendKey() );
	basescene_->addObject( tempzstretchtrans_.ptr() );
    }

    RefMan<mVisTrans> newinlcrlrotation = mVisTrans::create( backendKey() );
    RefMan<mVisTrans> newinlcrlscale = mVisTrans::create( backendKey() );

    float zfactor = -1 * zscale_ * curzstretch_;
    if ( zDomainInfo().isTime() )
	zfactor /= 2;
    // -1 to compensate for that we want z to increase with depth

    ConstRefMan<Survey::Geometry3D> s3dgeom = SI().get3DGeometry( true );
    SceneTransformManager::computeICRotationTransform( *s3dgeom.ptr(),
	zfactor, tkzs.zsamp_.center(), newinlcrlrotation.ptr(),
			newinlcrlscale.ptr() );

    tempzstretchtrans_->addObject( newinlcrlrotation.ptr() );

    RefMan<mVisTrans> oldinlcrlrotation = inlcrlrotation_;
    inlcrlrotation_ = newinlcrlrotation.ptr();
    inlcrlscale_ = newinlcrlscale.ptr();

    if ( oldinlcrlrotation )
    {
	tempzstretchtrans_->removeObject(
		tempzstretchtrans_->getFirstIdx( oldinlcrlrotation.ptr() ));

	for ( int idx=0; idx<oldinlcrlrotation->size(); idx++ )
	{
	    RefMan<visBase::DataObject> dobj =
				oldinlcrlrotation->getObject( idx );
	    inlcrlrotation_->addObject( dobj.ptr() );
	    dobj->setDisplayTransformation( inlcrlscale_.ptr() );
	}

	oldinlcrlrotation->removeAll();
    }

    RefMan<mVisTrans> newutm2disptransform = mVisTrans::create( backendKey() );
    SceneTransformManager::computeUTM2DisplayTransform(
		    *s3dgeom.ptr(), zfactor, tkzs.zsamp_.center(),
                    newutm2disptransform.ptr() );

    if ( utm2disptransform_ )
    {
	for ( int idx=0; idx<tempzstretchtrans_->size(); idx++ )
	{
	    visBase::DataObject* dobj = tempzstretchtrans_->getObject( idx );
	    if ( dobj->getDisplayTransformation()==utm2disptransform_.ptr() )
	    {
		dobj->setDisplayTransformation( newutm2disptransform.ptr() );
	    }
	}
    }

    utm2disptransform_ = newutm2disptransform;

    ObjectSet<visBase::Transformation> utm2display;
    utm2display += utm2disptransform_.ptr();
    utm2display += tempzstretchtrans_.ptr();
    basescene_->eventCatcher().setUtm2Display( utm2display );
}


bool Scene::isRightHandSystem() const
{
    return SI().isRightHandSystem();
}


const ZDomain::Info& Scene::zDomainInfo() const
{
    return *zdomaininfo_;
}


void Scene::setZDomainInfo( const ZDomain::Info& zdinf )
{
    zdomaininfo_ = &zdinf;
    updateAnnotationText();
}


const char* Scene::zDomainKey() const
{
    return zDomainInfo().key();
}


uiString Scene::zDomainUserName() const
{
    return zDomainInfo().userName();
}


const char* Scene::zDomainUnitStr( bool withparens ) const
{
    return zDomainInfo().unitStr( withparens );
}


int Scene::zDomainUserFactor() const
{
    return zDomainInfo().userFactor();
}


const MultiID Scene::zDomainID() const
{
    return zDomainInfo().getID();
}


void Scene::getAllowedZDomains( BufferString& dms ) const
{
    FileMultiString fms( zDomainKey() );
    if ( datatransform_ )
	fms.add( datatransform_->toZDomainKey() );
    dms = fms.buf();
}


void Scene::setTrcKeyZSampling( const TrcKeyZSampling& tkzs )
{
    setTrcKeyZSampling( tkzs, false );
}


void Scene::setTrcKeyZSampling( const TrcKeyZSampling& tkzs, bool workarea )
{
    tkzs_ = tkzs;
    if ( !workarea )
	inittkzs_ = tkzs;
    else
        tkzs_.zsamp_.step_ = inittkzs_.zsamp_.step_;

    if ( annot_ )
	annot_->setTrcKeyZSampling( tkzs );

    if ( workarea )
    {
	updateWorkArea();
	workareachanged.trigger();
    }
}


const TrcKeyZSampling& Scene::getTrcKeyZSampling( bool workarea ) const
{
    if ( workarea )
	return tkzs_;

    return inittkzs_;
}


void Scene::setAnnotScale( const TrcKeyZSampling& tkzs,
			   const double* scalefacs, int nrvals )
{
    annotscale_ = tkzs;
    if ( !annot_ )
	return;

    annot_->setScale( tkzs, scalefacs, nrvals, false );
}


const TrcKeyZSampling& Scene::getAnnotScale( bool getdefault ) const
{
    return annot_ ? annot_->getScale( getdefault ) : annotscale_;
}


void Scene::updateWorkArea()
{
    for ( int idx=0; idx<size(); idx++ )
    {
	mDynamicCastGet(SurveyObject*,so,getObject(idx))
	if ( so )
	    so->updateWorkArea();
    }
}


SceneID Scene::getID() const
{
    const VisID visid = id();
    return SceneID( visid.asInt() );
}


int Scene::size() const
{
    return tempzstretchtrans_->size()+inlcrlrotation_->size();
}


int Scene::getFirstIdx( const visBase::DataObject* dobj ) const
{
    for ( int idx=0; idx<size(); idx++ )
    {
	if ( getObject( idx )==dobj )
	    return idx;
    }

    return -1;
}


int Scene::getFirstIdx( const VisID& did ) const
{
    for ( int idx=0; idx<size(); idx++ )
    {
	const visBase::DataObject* obj = getObject( idx );
	if ( obj && obj->id() == did )
	    return idx;
    }

    return -1;
}


visBase::DataObject* Scene::getObject( int idx )
{
    if ( idx<tempzstretchtrans_->size() )
	return tempzstretchtrans_->getObject( idx );

    return inlcrlrotation_->getObject( idx-tempzstretchtrans_->size() );
}


const visBase::DataObject* Scene::getObject( int idx ) const
{
    return const_cast<Scene*>( this )->getObject( idx );
}


void Scene::addUTMObject( visBase::VisualObject* obj )
{
    if ( !obj )
	return;

    obj->setDisplayTransformation( utm2disptransform_.ptr() );
    tempzstretchtrans_->addObject( obj );
}


void Scene::addInlCrlZObject( visBase::DataObject* obj )
{
    if ( !obj )
	return;

    mDynamicCastGet(SurveyObject*,so,obj);
    if ( so )
    {
	ConstRefMan<Survey::Geometry3D> s3dgeom = SI().get3DGeometry( true );
	so->set3DSurvGeom( s3dgeom.ptr() );
    }

    obj->setDisplayTransformation( inlcrlscale_.ptr() );
    inlcrlrotation_->addObject( obj );
}


void Scene::addObject( visBase::DataObject* obj )
{
    mDynamicCastGet(SurveyObject*,so,obj)
    mDynamicCastGet(visBase::VisualObject*,vo,obj)

    if ( so )
    {
	ConstRefMan<Survey::Geometry3D> s3dgeom = SI().get3DGeometry( true );
	so->set3DSurvGeom( s3dgeom.ptr() );
	mAttachCB( so->getMovementNotifier(), Scene::objectMoved );

	so->setScene( this );
	STM().setCurrentScene( this );
	mDynamicCastGet( const VolumeDisplay*, voldisplay, so );
	so->allowShading( SettingsAccess().doesUserWantShading(voldisplay) );
    }

    if ( vo )
	vo->setSceneEventCatcher( &basescene_->eventCatcher() );

    if ( so && so->isInlCrl() )
	addInlCrlZObject( obj );
    else if ( vo )
	addUTMObject( vo );

    if ( so && datatransform_ )
    {
	so->setZAxisTransform( datatransform_.ptr(), nullptr );
	if ( so->getTrcKeyZSampling() != tkzs_ )
	    so->setTrcKeyZSampling( tkzs_ );
    }

    if ( so && !getMoreObjectsToDoHint() )
	objectMoved( obj );

    sceneboundingboxupdated.trigger();
}


void Scene::removeObject( int idx )
{
    mousecursor_ = nullptr;
    visBase::DataObject* obj = getObject( idx );
    mDynamicCastGet(SurveyObject*,so,obj)
    if ( so )
    {
	mDetachCB( so->getMovementNotifier(), Scene::objectMoved );
	hoveredposmodemanipobjids_ -= obj->id();
    }

    if ( idx<tempzstretchtrans_->size() )
	tempzstretchtrans_->removeObject( idx );
    else
	inlcrlrotation_->removeObject( idx-tempzstretchtrans_->size() );

    if ( so && !getMoreObjectsToDoHint() )
	objectMoved( nullptr );

    visBase::DM().runCleanup();
}


void Scene::setFixedZStretch( float zstretch )
{
    if ( mIsEqual(zstretch,curzstretch_,mDefEps) ) return;

    curzstretch_ = zstretch;
    updateTransforms( tkzs_ );
}


float Scene::getFixedZStretch() const
{ return curzstretch_; }


float Scene::getTempZStretch() const
{
    return tempzstretchtrans_
            ? sCast(float,tempzstretchtrans_->getScale().z_)
	: 1.f;
}


void Scene::setTempZStretch( float zstretch )
{
    if ( !tempzstretchtrans_ )
    {
	pErrMsg("No z-transform");
	return;
    }

    tempzstretchtrans_->setScale( Coord3(1,1,zstretch) );
}


void Scene::setZScale( float zscale )
{
    zscale_ = zscale;
    updateTransforms( tkzs_ );
}


float Scene::getZScale() const
{ return zscale_; }


float Scene::getApparentVelocity( float zstretch ) const
{
    if ( !zDomainInfo().def_.isTime() )
        return zstretch;

    //The depth when t=1 s
    //in xy units
    float depthat1sec = zscale_ * zstretch / 2;

    //In meters
    if ( SI().xyInFeet() )
        depthat1sec *= mFromFeetFactorF;

    //in depth units
    if ( SI().zInFeet() && SI().depthsInFeet() )
        depthat1sec *= mToFeetFactorF;

    //compensate for twt
    const float travelleddistance = 2*depthat1sec;
    return travelleddistance; //distance travelled at 1 second
}


const mVisTrans* Scene::getTempZStretchTransform() const
{ return tempzstretchtrans_.ptr(); }


const mVisTrans* Scene::getInlCrl2DisplayTransform() const
{ return inlcrlrotation_.ptr(); }


const mVisTrans* Scene::getUTM2DisplayTransform() const
{ return utm2disptransform_.ptr(); }


void Scene::showAnnotText( bool yn )
{ annot_->showText( yn ); }


bool Scene::isAnnotTextShown() const
{ return annot_->isTextShown(); }


void Scene::showAnnotScale( bool yn )
{ annot_->showScale( yn ); }


bool Scene::isAnnotScaleShown() const
{ return annot_->isScaleShown(); }


void Scene::showAnnotGrid( bool yn )
{ annot_->showGridLines( yn ); }


bool Scene::isAnnotGridShown() const
{ return annot_->isGridLinesShown(); }


void Scene::showAnnot( bool yn )
{ annot_->turnOn( yn ); }


bool Scene::isAnnotShown() const
{ return annot_->isOn(); }


void Scene::setAnnotText( int dim, const uiString& txt )
{
    if ( (dim==0 && SI().inlRange(true).width()>0) ||
	 (dim==1 && SI().crlRange(true).width()>0) ||
	 (dim==2 && SI().zRange(true).width()>0) )
	annot_->setText( dim, txt );
}


const FontData& Scene::getAnnotFont() const
{
    return annot_->getFont();
}


void Scene::setAnnotFont( const FontData& nf )
{
    if ( scenecoltab_ ) scenecoltab_->setAnnotFont( nf );
    return annot_->setFont( nf );
}


void Scene::setAnnotColor( const OD::Color& col )
{
    annot_->getMaterial()->setColor( col );

    for ( int idx=0; idx<size(); idx++ )
    {
	mDynamicCastGet(SurveyObject*,so,getObject(idx));
	if ( so )
	    so->setAnnotColor( col );
    }

    if ( scenecoltab_ )
	scenecoltab_->setLegendColor( col );
}


const OD::Color Scene::getAnnotColor() const
{
    return annot_->getMaterial()->getColor();
}


const Selector<Coord3>* Scene::getSelector() const
{
    mDynamicCastGet(const visBase::PolygonCoord3Selector*,sel,coordselector_);
    return sel ? coordselector_ : nullptr;
}


Coord3 Scene::getMousePos( bool displayspace ) const
{
    if ( displayspace ) return xytmousepos_;

    Coord3 res = xytmousepos_;
    if ( datatransform_ && !mousetrckey_.isUdf() )
        res.z_ = datatransform_->transformTrcBack(
                     mousetrckey_, (float)xytmousepos_.z_ );
    return res;
}


TrcKeyValue Scene::getMousePos() const
{ return TrcKeyValue(mousetrckey_,(float)getMousePos(false).z_); }


BufferString Scene::getMousePosValue() const
{ return BufferString(mouseposval_); }


uiString Scene::getMousePosString() const
{ return mouseposstr_; }


void Scene::objectMoved( CallBacker* cb )
{
    Threads::Locker locker( updatelock_ );
    bool notifyselfonly = false;
    mDynamicCastGet(SurveyObject*,movedso,cb)
    if ( movedso && !movedso->getMovementNotifier() )
	notifyselfonly = true;	// Other objects do not care about this move

    ObjectSet<const SurveyObject> activeobjects;
    VisID movedid;
    mDynamicCastGet(visBase::VisualObject*,movedvo,cb)
    if ( movedvo )
	movedid = movedvo->id();

    for ( int idx=0; idx<size(); idx++ )
    {
	mDynamicCastGet(SurveyObject*,so,getObject(idx))

	// ABI preservation: fault got no getMovementNotifier() (virtual!)
	mDynamicCastGet(FaultDisplay*,fd,so);
	const bool shouldhavemovementnotifier = fd;

	if ( !so || (!so->getMovementNotifier() && !shouldhavemovementnotifier)
	       || (!so->isAnyAttribEnabled() && !so->hasSingleColorFallback()) )
	    continue;

	mDynamicCastGet(visBase::VisualObject*,vo,getObject(idx))
	if ( !vo || !vo->isOn() )
	    continue;

	activeobjects += so;
    }

    if ( notifyselfonly )
    {
	movedso->otherObjectsMoved( activeobjects, movedid );
	return;
    }

    for ( int idx=0; idx<size(); idx++ )
    {
	mDynamicCastGet(SurveyObject*,so,getObject(idx));
	if ( so )
	    so->otherObjectsMoved( activeobjects, movedid );
    }
}


void Scene::selChangeCB( CallBacker* cb )
{
    if ( !cb || !cb->isCapsule() )
	return;

    mCBCapsuleUnpack( VisID, selid, cb );
    for ( int idx=size()-1; idx>=0; idx-- )
    {
	const visBase::DataObject* dataobj = getObject( idx );
	mDynamicCastGet( const SurveyObject*, so, dataobj );
	const bool canmovemanip = so && so->hasPosModeManipulator()
				&& !so->isLocked() && dataobj->isOn();
	if ( canmovemanip && selid==dataobj->id() )
	    return;
    }

    // reset if new selection via tree/scene/spacebar is not a posmodemanipobj
    posmodemanipdeselobjid_.setUdf();
}


void Scene::togglePosModeManipObjSel()
{
    const TypeSet<VisID>& selectedids = visBase::DM().selMan().selected();

    TypeSet<VisID> movableposmodemanipobjids;
    for ( int idx=size()-1; idx>=0; idx-- )
    {
	const visBase::DataObject* dataobj = getObject( idx );
	mDynamicCastGet( const SurveyObject*, so, dataobj );
	const bool canmovemanip = so && so->hasPosModeManipulator()
				&& !so->isLocked() && dataobj->isOn();
	if ( !so )
	    continue;

	if ( canmovemanip )
	    movableposmodemanipobjids += dataobj->id();

	if ( !selectedids.isPresent(dataobj->id()) )
	    continue;

	if ( canmovemanip && so->isManipulatorShown() )
	{
	    visBase::DM().selMan().select( posmodemanipdeselobjid_ );
	    posmodemanipdeselobjid_.setUdf();
	    return;
	}

	if ( !so->hasPosModeManipulator() )
	    posmodemanipdeselobjid_ = dataobj->id();
    }

    if ( movableposmodemanipobjids.isEmpty() )
    {
	posmodemanipdeselobjid_.setUdf();
	return;
    }

    while ( movableposmodemanipobjids.size() > 1 )
    {
	const int idx0 = hoveredposmodemanipobjids_.indexOf(
					    movableposmodemanipobjids[0] );
	const int idx1 = hoveredposmodemanipobjids_.indexOf(
					    movableposmodemanipobjids[1] );
	movableposmodemanipobjids.removeSingle( idx0<idx1 ? 0 : 1 );
    }

    visBase::DM().selMan().select( movableposmodemanipobjids[0] );
}


void Scene::selectPosModeManipObj( const VisID& selid )
{
    const TypeSet<VisID>& selectedids = visBase::DM().selMan().selected();
    if ( selectedids.isPresent(selid) )
	return;

    for ( int idx=size()-1; idx>=0; idx-- )
    {
	const visBase::DataObject* dataobj = getObject( idx );
	mDynamicCastGet( const SurveyObject*, so, dataobj );
	const bool canmovemanip = so && so->hasPosModeManipulator()
				&& !so->isLocked() && dataobj->isOn();
	if ( selid == dataobj->id() )
	{
	    if ( canmovemanip )
	    {
		if ( !posmodemanipdeselobjid_.isValid() )
		{
		    hoveredposmodemanipobjids_ -= selid;
		    hoveredposmodemanipobjids_ += selid;
		    togglePosModeManipObjSel();
		}
		else
		    visBase::DM().selMan().select( selid );
	    }

	    return;
	}
    }
}


void Scene::keyPressCB( CallBacker* cb )
{
    STM().setCurrentScene( this );

    mCBCapsuleUnpack(const visBase::EventInfo&,eventinfo,cb);
    if ( eventinfo.type != visBase::Keyboard ) return;

    if ( eventinfo.key_ == OD::KB_Space )
    {
	if ( !spacebarwaspressed_ )
	    togglePosModeManipObjSel();

	spacebarwaspressed_ = eventinfo.pressed;
	basescene_->eventCatcher().setHandled();
	return;
    }

    if ( eventinfo.pressed ) return;

    kbevent_.key_ = eventinfo.key_;
    kbevent_.modifier_ = eventinfo.buttonstate_;
    kbevent_.isrepeat_ = false;
    keypressed.trigger();
}


void Scene::mouseCB( CallBacker* cb )
{
    STM().setCurrentScene( this );

    mCBCapsuleUnpack(const visBase::EventInfo&,eventinfo,cb);
    if ( eventinfo.type == visBase::MouseClick )
    {
	mouseevent_ = MouseEvent( eventinfo.buttonstate_ );
	mouseevent_.setPressed( eventinfo.pressed );
	xytmousepos_ = eventinfo.worldpickedpos;
	mouseclicked.trigger();
	return;
    }

    if ( eventinfo.type != visBase::MouseMovement ) return;

    mouseposval_.setEmpty();
    mouseposstr_.setEmpty();
    xytmousepos_ = Coord3::udf();
    mousetrckey_.setUdf();

    const TypeSet<VisID>& selectedids = visBase::DM().selMan().selected();
    for ( int idx=0; idx<selectedids.size(); idx++ )
    {
	const visBase::DataObject* dataobj =
				visBase::DM().getObject( selectedids[idx] );
	mDynamicCastGet( const SurveyObject*, so, dataobj );
	mDynamicCastGet( const RandomTrackDisplay*, rtd, so );

	if ( rtd && rtd->getSelMousePosInfo(eventinfo, xytmousepos_,
		    mouseposval_, mouseposstr_) )
	{
	    if ( !xytmousepos_.isUdf() )
		mousetrckey_ = TrcKey( SI().transform(
				   Coord(xytmousepos_.x_,xytmousepos_.y_) ) );

	    mouseposchange.trigger();
	    return;
	}
    }

    const int sz = eventinfo.pickedobjids.size();
    if ( sz )
    {
	xytmousepos_ = eventinfo.worldpickedpos;

	for ( int idx=0; idx<sz; idx++ )
	{
	    const visBase::DataObject* pickedobj =
			visBase::DM().getObject(eventinfo.pickedobjids[idx]);
	    mDynamicCastGet(const SurveyObject*,so,pickedobj);
	    if ( so )
	    {
		if ( so->hasPosModeManipulator() )
		{
		    hoveredposmodemanipobjids_ -= pickedobj->id();
		    hoveredposmodemanipobjids_ += pickedobj->id();
		}

		if ( !mouseposval_[0] )
		{
		    BufferString newmouseposval;
		    uiString newstr;
		    so->getMousePosInfo( eventinfo, xytmousepos_,
					 newmouseposval, newstr );
		    IOPar infopar;
		    so->getMousePosInfo( eventinfo, infopar );
		    if ( !infopar.get(sKey::TraceKey(),mousetrckey_) )
			mousetrckey_.setUdf();

		    if ( !newstr.isEmpty() )
			mouseposstr_ = newstr;

		    if ( newmouseposval[0] )
			mouseposval_ = newmouseposval;
		}

		break;
	    }
	    if ( mousetrckey_.isUdf() )
		mousetrckey_ = TrcKey( SI().transform(
				   Coord(xytmousepos_.x_,xytmousepos_.y_) ) );
	}
    }

    mouseposchange.trigger();
}


void Scene::mouseCursorCB( CallBacker* cb )
{
    mCBCapsuleUnpack( const visBase::EventInfo&, eventinfo, cb );
    mousecursor_ = 0;

    for ( int idx=0; idx<eventinfo.pickedobjids.size(); idx++ )
    {
	visBase::DataObject* pickedobj =
			visBase::DM().getObject(eventinfo.pickedobjids[idx]);
	mDynamicCastGet( SurveyObject*, so, pickedobj );
	if ( so )
	{
	    so->updateMouseCursorCB( cb );
	    mousecursor_ = so->getMouseCursor();
	    break;
	}
    }

    bool needmousecursorcall = false;
    mDefineStaticLocalObject( MouseCursor, polycursor, = MouseCursor::Bitmap );
    polycursor.filename_ = "cursor_polygonselect";
    mDefineStaticLocalObject( MouseCursor, rectcursor, = MouseCursor::Bitmap );
    rectcursor.filename_ = "cursor_rectangleselect";
    const visBase::PolygonSelection* sel = getPolySelection();
    if ( sel )
    {
	visBase::PolygonSelection::SelectionType type = sel->getSelectionType();
	if ( type==visBase::PolygonSelection::Polygon )
	    mousecursor_ = &polycursor;
	else if ( type==visBase::PolygonSelection::Rectangle )
	    mousecursor_ = &rectcursor;
    }

    mDefineStaticLocalObject( MouseCursor, pickcursor, = MouseCursor::Cross );
    mDefineStaticLocalObject( MouseCursor, paintcursor, ("spraycan") );

    if ( !mousecursor_ || mousecursor_->shape_==MouseCursor::NotSet )
    {
	const TypeSet<VisID>& selectedids = visBase::DM().selMan().selected();
	for ( int idx=size()-1; idx>=0; idx-- )
	{
	    const visBase::DataObject* dataobj = getObject( idx );
	    mDynamicCastGet( const SurveyObject*, so, dataobj );
	    if ( !so || !selectedids.isPresent(dataobj->id()) )
		continue;

	    needmousecursorcall = true;

	    if ( so->isPainting() )
	    {
		mousecursor_ = &paintcursor;
		needmousecursorcall = false;
		break;
	    }
	    else if ( so->isPicking() )
	    {
		mousecursor_ = &pickcursor;
		needmousecursorcall = false;
		break;
	    }
	}
    }

    if ( needmousecursorcall )
    {
	STM().setCurrentScene( this );
	STM().mouseCursorCall.trigger();
    }

    mousecursorchange.trigger();
}


void Scene::passMouseCursor( const MouseCursor& mc )
{ mousecursor_ = &mc; }


const MouseCursor* Scene::getMouseCursor() const
{ return mousecursor_; }


void Scene::setZAxisTransform( ZAxisTransform* zat, TaskRunner* )
{
    if ( datatransform_.ptr()==zat ) return;

    datatransform_ = zat;

    bool usedefaultzstretch = false;
    TrcKeyZSampling tkzs = SI().sampling( true );
    if ( !zat )
    {
	setZDomainInfo( ZDomain::Info(ZDomain::SI()) );
	setZScale( SI().zScale() );
    }
    else
    {
	const ZSampling zrg = zat->getZInterval( false );
	if ( !zrg.isUdf() )
	    tkzs.zsamp_ = zrg;

	setZDomainInfo( zat->zDomain(false) );
	setZScale( zat->toZScale() );

	usedefaultzstretch = SI().getPars().get(
	    IOPar::compKey(sKeyZScale(), zDomainInfo().key()), curzstretch_ );
    }

    setAnnotScale( TrcKeyZSampling(false) );
    setTrcKeyZSampling( tkzs );

    for ( int idx=0; idx<size(); idx++ )
    {
	mDynamicCastGet(SurveyObject*,so,getObject(idx))
	if ( !so ) continue;

	so->setZAxisTransform( zat,0 );
    }

    updateAnnotationText();
    if ( usedefaultzstretch )
	updateTransforms( tkzs_ );
}


ZAxisTransform* Scene::getZAxisTransform()
{
    return datatransform_.ptr();
}


const ZAxisTransform* Scene::getZAxisTransform() const
{
    return datatransform_.ptr();
}


void Scene::setMarkerPos( const TrcKeyValue& trkv, const SceneID& sceneid )
{
    Coord3 displaypos( Survey::GM().toCoord( trkv.tk_ ), trkv.val_ );
    if ( sceneid == getID() )
	displaypos = Coord3::udf();

    if ( datatransform_ && !trkv.tk_.isUdf() && !mIsUdf(trkv.val_) )
        displaypos.z_ = datatransform_->transformTrc( trkv.tk_, trkv.val_ );

    const bool defined = displaypos.isDefined();
    if ( !defined )
    {
	if ( markerset_ )
	    markerset_->turnOn( false );
	return;
    }

    if ( !markerset_ )
    {
	markerset_ = createMarkerSet();
	addUTMObject( markerset_.ptr() );
    }

    markerset_->clearMarkers();
    markerset_->addPos( displaypos );
    markerset_->turnOn( true );
}


RefMan<visBase::MarkerSet> Scene::createMarkerSet() const
{
    RefMan<visBase::MarkerSet> markerset =
				visBase::MarkerSet::create( backendKey() );
    markerset->setType( MarkerStyle3D::Cross );
    markerset->setMarkersSingleColor( cDefaultMarkerColor() );
    markerset->setScreenSize( 6 );
    return markerset;
}


void Scene::setMarkerSize( float nv )
{
    if ( !markerset_ )
    {
	markerset_ = createMarkerSet();
	addUTMObject( markerset_.ptr() );
	markerset_->turnOn( false );
    }

    markerset_->setScreenSize( nv );
}


float Scene::getMarkerSize() const
{
    if ( !markerset_ )
	return visBase::MarkerSet::cDefaultScreenSize();

    return markerset_->getScreenSize();
}


void Scene::setMarkerColor( const OD::Color& nc )
{
    if ( !markerset_ )
    {
	markerset_ = createMarkerSet();
	addUTMObject( markerset_.ptr() );
	markerset_->turnOn( false );
    }

    markerset_->setMarkersSingleColor( nc );
}


const OD::Color& Scene::getMarkerColor() const
{
    if ( !markerset_ )
	return cDefaultMarkerColor();

    mDefineStaticLocalObject( OD::Color, singlecolor, );
    singlecolor = markerset_->getMarkersSingleColor();
    return singlecolor;
}


const OD::Color& Scene::cDefaultMarkerColor()
{
    mDefineStaticLocalObject( OD::Color, res, (255,255,255) );
    return res;
}


void Scene::fillPar( IOPar& par ) const
{
    par.set( "Backend", backendKey() );
    par.setYN( sKeyShowAnnot(), isAnnotTextShown() );
    par.setYN( sKeyShowScale(), isAnnotScaleShown() );
    par.setYN( sKeyShowGrid(), isAnnotGridShown() );
    par.setYN( sKeyShowCube(), isAnnotShown() );
    par.set( sKeyZStretch(), curzstretch_ );
    par.setYN( sKeyShowColTab(), scenecoltab_ && scenecoltab_->isOn() );
    par.set( sKeyMarkerColor(), getMarkerColor() );

    par.set( sKeyAnnotColor(), getAnnotColor() );

    if ( datatransform_ )
    {
	IOPar transpar;
	transpar.set( sKey::Name(), datatransform_->factoryKeyword() );
	datatransform_->fillPar( transpar );
	par.mergeComp( transpar, sKeyZAxisTransform() );
    }
    else
    {
	zDomainInfo().def_.set( zDomainInfo().pars_ );
	par.merge( zDomainInfo().pars_ );
    }

    tkzs_.fillPar( par );
    par.set( sKey::Scale(), zscale_ );

    if ( topimg_ )
    {
	IOPar topimgpar;
	topimgpar.set( sKeyTopImageID(), topimg_->id() );
	topimg_->fillPar( topimgpar );
	par.mergeComp( topimgpar, sKeyTopImage() );
    }

    if ( botimg_ )
    {
	IOPar botimgpar;
	botimgpar.set( sKeyBotImageID(), botimg_->id() );
	botimg_->fillPar( botimgpar );
	par.mergeComp( botimgpar, sKeyBottomImage() );
    }

    int nrchildren = 0;
    for ( int idx=0;  idx<size(); idx++ )
    {
	const BufferString childkey( childfix(), nrchildren );
	mDynamicCastGet(const SurveyObject*,survobj,getObject(idx))
	if ( !survobj || survobj->getSaveInSessionsFlag() == false )
	    continue;

	IOPar childpar;
	nrchildren++;

	mDynamicCastGet(const visBase::DataObject*,dobj,survobj)
	const VisID objid = dobj ? dobj->id() : VisID::udf();
	childpar.set( sKeyChildID(), objid );
	survobj->fillPar( childpar );
	par.mergeComp(childpar, childkey.buf() );
    }

    par.set( sKeyNrChild(), nrchildren );
}


void Scene::removeAll()
{
    basescene_->removeAll();
    const int idx = basescene_->getFirstIdx( tempzstretchtrans_.ptr() );
    if ( idx!=-1 )
	basescene_->removeObject( idx );

    tempzstretchtrans_ = nullptr;
    inlcrlrotation_ = nullptr;
    annot_ = nullptr;
    markerset_ = nullptr;

    deleteAndNullPtr( coordselector_ );
    polyselector_ = nullptr;
    curzstretch_ = -1;

    hoveredposmodemanipobjids_.erase();
    visBase::DM().runCleanup();
}


bool Scene::usePar( const IOPar& par )
{
    removeAll();
    setup();

    PtrMan<IOPar> transpar = par.subselect( sKeyZAxisTransform() );
    if ( transpar )
    {
	const BufferString nm = transpar->find( sKey::Name() );
	RefMan<ZAxisTransform> transform =
	    ZAxisTransform::factory().create( nm );
	if ( transform && transform->usePar(*transpar) )
	{
	    float zscale;
	    setZAxisTransform( transform.ptr(), nullptr );
	    if ( !par.get(sKey::Scale(),zscale) )
		zscale = transform->zScale();

	    setZScale( zscale );
	}
    }
    else
    {
	float zscale = 0.0f;
	if ( par.get(sKey::Scale(),zscale) )
	{
	    setZScale( zscale );
	    const ZDomain::Info* newzinfo = ZDomain::Info::getFrom( par );
	    if ( newzinfo )
		zdomaininfo_ = newzinfo;
	}
    }

    TrcKeyZSampling tkzs;
    if ( tkzs.usePar(par) )
	setTrcKeyZSampling( tkzs );

    int nrchildren = 0;
    par.get( sKeyNrChild(), nrchildren );

    TypeSet<int> childids;
    TypeSet<int> indexes;
    for ( int idx=0; idx<nrchildren; idx++ )
    {
	BufferString key( childfix(), idx );
	PtrMan<IOPar> childpar = par.subselect( key.buf() );

	int sessionobjid;
	if ( childpar && childpar->get(sKeyChildID(),sessionobjid) )
	{
	    childids += sessionobjid;
	    indexes += idx;
	}
    }

    ConstArrPtrMan<int> sortindexes = getSortIndexes( childids );
    if ( !sortindexes )
	return true;

    for ( int idx=0; idx<childids.size(); idx++ )
    {
	const int sortindex = sortindexes[idx];
	const int childidx = indexes[sortindex];
	BufferString key( childfix(), childidx );
	PtrMan<IOPar> chldpar = par.subselect( key.buf() );

	BufferString surobjtype;
	if ( !chldpar->get( sKey::Type(), surobjtype ) )
	    continue;

	const VisID visid( childids[sortindex] );
	if ( visBase::DM().getObject(visid) )
	{
	    pErrMsg("Hmmm");
		continue;
	}

	SurveyObject* survobj = SurveyObject::factory().create(
						surobjtype, backendKey() );
	if ( !survobj )
	    continue;

	RefMan<visBase::VisualObject> dobj =
				      dCast( visBase::VisualObject*, survobj );
	if ( !dobj )
	{
	    delete survobj;
	    continue;
	}

	dobj->setID( visid );
	if ( !survobj->usePar(*chldpar) )
	    continue;

	addObject( dobj.ptr() );
    }

    PtrMan<IOPar> topimgpar = par.subselect( sKeyTopImage() );
    if ( topimgpar )
    {
	createTopBotImage( true );
	if ( topimg_ )
	    topimg_->usePar( *topimgpar );
    }

    PtrMan<IOPar> botimgpar = par.subselect( sKeyBottomImage() );
    if ( botimgpar )
    {
	createTopBotImage( false );
	if ( botimg_ )
	    botimg_->usePar( *botimgpar );
    }

    par.getYN( sKeyShowColTab(), ctshownusepar_ );

    OD::Color markercol = getMarkerColor();
    par.get( sKeyMarkerColor(), markercol );
    setMarkerColor( markercol );

    bool txtshown = true;
    par.getYN( sKeyShowAnnot(), txtshown );
    showAnnotText( txtshown );

    OD::Color annotcolor;
    if ( par.get(sKeyAnnotColor(),annotcolor) )
	setAnnotColor( annotcolor );

    bool scaleshown = true;
    par.getYN( sKeyShowScale(), scaleshown );
    showAnnotScale( scaleshown );

    bool gridshown = true;
    par.getYN( sKeyShowGrid(), gridshown );
    showAnnotGrid( gridshown );

    bool cubeshown = true;
    par.getYN( sKeyShowCube(), cubeshown );
    showAnnot( cubeshown );

    float zstretch = curzstretch_;
    par.get( sKeyZStretch(), zstretch );

    if ( zstretch != curzstretch_ )
    {
	setTempZStretch( 1.0f );
	setFixedZStretch( zstretch );
    }

    usepar_ = true;
    return true;
}


int Scene::getImageFromPar( const IOPar& par, const char* key,
			    visBase::TopBotImage*& image )
{
    VisID imgid;
    if ( par.get(key,imgid) )
    {
	RefMan<visBase::DataObject> dataobj = visBase::DM().getObject( imgid );
	if ( !dataobj )
	    return 0;

	mDynamicCastGet(visBase::TopBotImage*,im,dataobj.ptr())
	if ( !im )
	    return -1;

	const int objidx = getFirstIdx( image );
	if ( objidx>=0 )
	    removeObject( objidx );

	image = im;
    }

    return 1;
}


void Scene::createTopBotImage( bool istop )
{
    if ( getTopBotImage(istop) )
	return;

    RefMan<visBase::TopBotImage> img =
			visBase::TopBotImage::create( backendKey() );
    // VSG returns before setup(), so there is no Z-stretch to hang this on.
    if ( !img || !tempzstretchtrans_ )
	return;

    img->setUiName( toUiString(istop ? "TopImage" : "BottomImage") );
    addUTMObject( img.ptr() );
    img->turnOn( false );
    ( istop ? topimg_ : botimg_ ) = img;
}


visBase::TopBotImage* Scene::getTopBotImage( bool istop )
{
    return istop ? topimg_.ptr() : botimg_.ptr();
}


bool Scene::getWorkAreaDisplayBox( Coord3& minpos, Coord3& maxpos ) const
{
    if ( !inlcrlscale_ || !inlcrlrotation_ || !tempzstretchtrans_ )
	return false;

    const TrcKeyZSampling& tkzs = getTrcKeyZSampling( true );
    if ( !tkzs.isDefined() )
	return false;

    const int inl[2] = { tkzs.hsamp_.start_.inl(), tkzs.hsamp_.stop_.inl() };
    const int crl[2] = { tkzs.hsamp_.start_.crl(), tkzs.hsamp_.stop_.crl() };
    const float z[2] = { tkzs.zsamp_.start_, tkzs.zsamp_.stop_ };

    bool any = false;
    for ( int iidx=0; iidx<2; iidx++ )
    {
	for ( int cidx=0; cidx<2; cidx++ )
	{
	    for ( int zidx=0; zidx<2; zidx++ )
	    {
		Coord3 pos( inl[iidx], crl[cidx], z[zidx] );
		tempzstretchtrans_->transform( pos );
		inlcrlrotation_->transform( pos );
		inlcrlscale_->transform( pos );
		if ( !any )
		{
		    minpos = maxpos = pos;
		    any = true;
		    continue;
		}

		minpos.x_ = mMIN( minpos.x_, pos.x_ );
		minpos.y_ = mMIN( minpos.y_, pos.y_ );
		minpos.z_ = mMIN( minpos.z_, pos.z_ );
		maxpos.x_ = mMAX( maxpos.x_, pos.x_ );
		maxpos.y_ = mMAX( maxpos.y_, pos.y_ );
		maxpos.z_ = mMAX( maxpos.z_, pos.z_ );
	    }
	}
    }

    return any;
}


visBase::PolygonSelection* Scene::getPolySelection()
{
    return polyselector_.ptr();
}


void Scene::setPolygonSelector( visBase::PolygonSelection* ps )
{
    deleteAndNullPtr( coordselector_ );
    polyselector_ = nullptr;
    if ( ps )
    {
	polyselector_ = ps;
	polyselector_->setUTMCoordinateTransform( utm2disptransform_.ptr() );
	coordselector_ = new visBase::PolygonCoord3Selector( *polyselector_ );
    }
}


void Scene::setSceneColTab( visBase::SceneColTab* sct )
{
    scenecoltab_ = sct;
    if ( usepar_ && scenecoltab_ )
    {
	scenecoltab_->turnOn( ctshownusepar_ );
	usepar_ = false;
    }

}


void Scene::savePropertySettings()
{
    Settings& setts = Settings::common();

#define mSaveProp(set,str,val) \
    setts.set( IOPar::compKey(sKeydTectScene(),str), val );

    mSaveProp( setYN, sKeyShowAnnot(), isAnnotTextShown() );
    mSaveProp( setYN, sKeyShowScale(), isAnnotScaleShown() );
    mSaveProp( setYN, sKeyShowGrid(), isAnnotGridShown() );
    mSaveProp( set, sKeyMarkerColor(), getMarkerColor() );

    setts.removeWithKey( sKeyAnnotFont() );
    setts.removeWithKey( sKeyAnnotColor() );

    mSaveProp( set, sKeyAnnotColor(), getAnnotColor() );
    setts.write( false );
}


Coord3 Scene::getTopBottomIntersection( const visBase::EventInfo& eventinfo,
				bool outerside, bool ignoreocclusion ) const
{
    ConstRefMan<Survey::Geometry3D> s3dgeom = SI().get3DGeometry( true );
    if ( !s3dgeom || !utm2disptransform_ || !tempzstretchtrans_ )
	return Coord3::udf();

    const StepInterval<int> inlrg = s3dgeom->inlRange();
    const StepInterval<int> crlrg = s3dgeom->crlRange();

    for ( int top=0; top<=1; top++ )
    {
	const double z = top ? s3dgeom->zRange().start_
			     : s3dgeom->zRange().stop_;

        Coord3 p0( s3dgeom->toCoord(inlrg.start_,crlrg.start_), z );
	utm2disptransform_->transform( p0 );
	tempzstretchtrans_->transform( p0 );

        Coord3 p1( s3dgeom->toCoord(inlrg.start_,crlrg.stop_), z );
	utm2disptransform_->transform( p1 );
	tempzstretchtrans_->transform( p1 );

        Coord3 p2( s3dgeom->toCoord(inlrg.stop_,crlrg.start_), z );
	utm2disptransform_->transform( p2 );
	tempzstretchtrans_->transform( p2 );

	if ( sCast(bool,top) == (outerside == s3dgeom->isRightHandSystem()) )
	    std::swap( p1, p2 );

	const Plane3 plane( p0, p1, p2 );
	double t;

	if ( !eventinfo.mouseline.intersectWith(plane,t) )
	    continue;

	if ( !ignoreocclusion && !mIsUdf(eventinfo.pickdepth) &&
	     t>eventinfo.pickdepth )
	    continue;

	const Coord3 viewpoint = eventinfo.mouseline.getPoint( t-0.001 );

	if ( plane.distanceToPoint(viewpoint,true) < 0.0 )
	{
	    Coord3 pos = eventinfo.mouseline.getPoint( t );
	    tempzstretchtrans_->transformBack( pos );
	    utm2disptransform_->transformBack( pos );
	    return pos;
	}
    }

    return Coord3::udf();
}


#define mMapMarginToSurvey( bid, ic, relativesurveymargin ) \
{ \
    const StepInterval<int> rg = s3dgeom->ic##Range(); \
    const float margin = fabs( (relativesurveymargin) * rg.width() ); \
    if ( bid.ic()>=rg.start_-margin && bid.ic()<rg.start_ ) \
	bid.ic() = rg.start_; \
    if ( bid.ic()>rg.stop_ && bid.ic()<=rg.stop_+margin ) \
	bid.ic() = rg.stop_; \
}

Coord3 Scene::getTopBottomSurveyPos( const visBase::EventInfo& eventinfo,
			    bool outerside, bool ignoreocclusion,
			    bool inlcrlspace ) const
{
    ConstRefMan<Survey::Geometry3D> s3dgeom = SI().get3DGeometry( true );
    const Coord3 pos =
	    getTopBottomIntersection( eventinfo, outerside, ignoreocclusion );

    if ( mIsUdf(pos) )
	return pos;

    BinID bid = s3dgeom->transform( pos );

    const float relativesurveymargin = 0.05;
    mMapMarginToSurvey( bid, inl, relativesurveymargin );
    mMapMarginToSurvey( bid, crl, relativesurveymargin );

    if ( !s3dgeom->includes(bid.inl(),bid.crl()) )
	return Coord3::udf();

    if ( inlcrlspace )
        return Coord3( bid.inl(), bid.crl(), pos.z_);

    return Coord3( s3dgeom->transform(bid), pos.z_ );
}

void Scene::setMoreObjectsToDoHint( bool yn )
{ moreobjectstodo_ = yn; }


bool Scene::getMoreObjectsToDoHint() const
{ return moreobjectstodo_; }


} // namespace visSurvey
