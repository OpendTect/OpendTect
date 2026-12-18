#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vissurveymod.h"

#include "bufstring.h"
#include "keyboardevent.h"
#include "mouseevent.h"
#include "position.h"
#include "trckeyvalue.h"
#include "trckeyzsampling.h"
#include "visannot.h"
#include "visbackend.h"
#include "vismarkerset.h"
#include "vispolygonselection.h"
#include "visscene.h"
#include "visscenecoltab.h"
#include "vistopbotimage.h"
#include "vistransform.h"
#include "zaxistransform.h"

class FontData;
class MouseCursor;
class TaskRunner;
template <class T> class Selector;

namespace ZDomain { class Info; }

namespace visBase
{
    class MarkerSet;
    class TopBotImage;
    class VisualObject;
}

namespace visSurvey
{

/*!\brief Database for 3D objects

<code>VisSurvey::Scene</code> is the database for all 'xxxxDisplay' objects.
Use <code>addObject(visBase::SceneObject*)</code> to add an object to the Scene.

It also manages the size of the survey cube. The ranges in each direction are
obtained from <code>SurveyInfo</code> class.<br>
The display coordinate system is given in [m/m/ms] if the survey's depth is
given in time. If the survey's depth is given in meters, the display coordinate
system is given as [m/m/m]. The display coordinate system is _righthand_
oriented!<br>

OpenInventor(OI) has difficulties handling real-world coordinates (like xy UTM).
Therefore the coordinates given to OI must be transformed from the UTM system
to the display coordinate system. This is done by the display transform, which
is given to all objects in the UTM system. These object are responsible to
transform their coords themselves before giving them to OI.<br>

The visSurvey::Scene has two domains:<br>
1) the UTM coordinate system. It is advised that most objects are here.
The objects added to this domain will have their transforms set to the
displaytransform which transforms their coords from UTM lefthand
(x, y, time[s] or depth[m] ) to display coords (righthand).<br>

2) the InlCrl domain. Here, OI takes care of the transformation between
inl/crl/t to display coords, so the objects does not need any own transform.

*/

mExpClass(visSurvey) Scene : public SharedObject
{
public:
    static RefMan<Scene>	create(const char* backendkey);
    static Scene*		find(const visBase::Scene&);

    visBase::Scene&		baseScene();
    const visBase::Scene&	baseScene() const;
    /* Render root: camera, lights, polygon offset, events, and what the
       viewer draws. Displays are added with visSurvey::Scene::addObject,
       never on the base scene. */

    VisID			id() const;
    void			setID(const VisID&);
    const StringBase&		name() const override;
    BufferString		getName() const override;
    void			setName(const char*) override;
    uiString			uiName() const;
    void			setUiName(const uiString&);
    const char*			backendKey() const;
    bool			serialize(const char* filename,
					  bool binary=false);
    const char*			serializeExtension() const;

    Notifier<Scene>		nameChanged;

    void			removeAll();
    void			addObject(visBase::DataObject*);
				/*!< If the object is a visSurvey::SurveyObject
				     it will ask if it's an inlcrl-object or
				     not. If it's not an
				     visSurvey::SurveyObject, it will be put in
				     displaydomain
				*/

    SceneID			getID() const;
    int				size() const;
    int				getFirstIdx(const visBase::DataObject*) const;
    int				getFirstIdx(const VisID&) const;
    visBase::DataObject*	getObject(int);
    const visBase::DataObject*	getObject(int) const;

    void			addUTMObject(visBase::VisualObject*);
    void			addInlCrlZObject(visBase::DataObject*);
    void			removeObject(int idx);
    virtual  bool		isVSGScene() const
				{ return visBase::isVSGBackend(backendKey()); }
    virtual void		setTrcKeyZSampling(const TrcKeyZSampling&);
    const TrcKeyZSampling&	getTrcKeyZSampling() const { return tkzs_; }
    virtual void		setTrcKeyZSampling(const TrcKeyZSampling&,
						   bool workarea);
    virtual const TrcKeyZSampling& getTrcKeyZSampling(bool workarea) const;

    virtual void		showAnnotText(bool);
    virtual bool		isAnnotTextShown() const;
    virtual void		showAnnotScale(bool);
    virtual bool		isAnnotScaleShown() const;
    virtual void		showAnnotGrid(bool);
    virtual bool		isAnnotGridShown() const;
    virtual void		showAnnot(bool);
    virtual bool		isAnnotShown() const;
    virtual void		setAnnotText(int dim,const uiString&);
    virtual void		setAnnotFont(const FontData&);
    virtual const FontData&	getAnnotFont() const;
    virtual void		setAnnotScale(const TrcKeyZSampling&,
					      const double* scalefacs=nullptr,
					      int nrvals=0);
    virtual const TrcKeyZSampling& getAnnotScale(bool getdefault=true) const;
    void			savePropertySettings();

    visBase::PolygonSelection*	getPolySelection();
    void			setPolygonSelector(visBase::PolygonSelection*);
    const Selector<Coord3>*	getSelector() const;	/*! May be NULL */
    visBase::SceneColTab*	getSceneColTab()
				{ return scenecoltab_.ptr(); }
    void			setSceneColTab(visBase::SceneColTab*);

    Notifier<Scene>		mouseposchange;
    Notifier<Scene>		mousecursorchange;
    Notifier<Scene>		keypressed;
    Notifier<Scene>		mouseclicked;
    Notifier<Scene>		sceneboundingboxupdated;
    Notifier<Scene>		workareachanged;
    Coord3			getMousePos(bool displayspace) const;
    virtual TrcKeyValue		getMousePos() const;
    BufferString		getMousePosValue() const;
    virtual uiString		getMousePosString() const;
    const MouseCursor*		getMouseCursor() const;
    void			passMouseCursor(const MouseCursor&);
    const KeyboardEvent&	getKeyboardEvent() const { return kbevent_; }
    const MouseEvent&		getMouseEvent() const	 { return mouseevent_; }
    void			setEventHandled();

    void			objectMoved(CallBacker*);

    virtual void		setFixedZStretch(float);
				/*!<Used to set the z-strecthing according
				    to the user's preference. Is unitless -
				    all entities (i.e. distance vs time)
				    should be handled by zscale.
				*/
    virtual float		getFixedZStretch() const;

    virtual void		setTempZStretch(float);
    virtual float		getTempZStretch() const;

    virtual void		setZScale(float);
				/*!<The zscale should compensate for different
				   entities in xy and z respectively and
				   remain constant through the life of the
				   scene.  */
    virtual float		getZScale() const;
				/*!<Returns an anproximate figure how to scale Z
				    relates to XY coordinates in this scene. */

    virtual float		getApparentVelocity(float zstretch) const;
				/*<!Velocity Unit depends on display depth in
				    feet setting. */

    const mVisTrans*		getTempZStretchTransform() const;
    const mVisTrans*		getInlCrl2DisplayTransform() const;
    const mVisTrans*		getUTM2DisplayTransform() const;
    void			setZAxisTransform(ZAxisTransform*,TaskRunner*);
    ZAxisTransform*		getZAxisTransform();
    const ZAxisTransform*	getZAxisTransform() const;

    bool			isRightHandSystem() const;

    virtual void		setZDomainInfo(const ZDomain::Info&);
    virtual const ZDomain::Info& zDomainInfo() const;
    void			getAllowedZDomains(BufferString&) const;

    // Convenience
    const char*			zDomainKey() const;
    virtual uiString		zDomainUserName() const;
    const char*			zDomainUnitStr(bool withparens=false) const;
    int				zDomainUserFactor() const;
    const MultiID		zDomainID() const;

    virtual void		setAnnotColor(const OD::Color&);
    virtual const OD::Color	getAnnotColor() const;
    void			setMarkerPos(const TrcKeyValue&,const SceneID&);
    void			setMarkerSize(float );
    float			getMarkerSize() const;
    const OD::Color&		getMarkerColor() const;
    void			setMarkerColor(const OD::Color&);

    virtual void		createTopBotImage(bool istop);
    visBase::TopBotImage*	getTopBotImage(bool istop);
    bool			getWorkAreaDisplayBox(Coord3& minpos,
						      Coord3& maxpos) const;

    void			fillPar(IOPar&) const;
    virtual bool		usePar(const IOPar&);

    static const char*		sKeyZStretch();

protected:
				explicit Scene(const char* backendkey);
				~Scene();

    void			setup();
    void			updateAnnotationText();
    void			updateTransforms(const TrcKeyZSampling&);
    void			updateWorkArea();

    void			mouseCB(CallBacker*);
    void			keyPressCB(CallBacker*);
    RefMan<visBase::MarkerSet>	createMarkerSet() const;
    void			mouseCursorCB(CallBacker*);
    static const OD::Color&	cDefaultMarkerColor();

    void			togglePosModeManipObjSel();
    void			selChangeCB(CallBacker*);

    RefMan<visBase::Scene>	basescene_;

    TypeSet<VisID>		hoveredposmodemanipobjids_;
    VisID			posmodemanipdeselobjid_;
    bool			spacebarwaspressed_ = false;

    RefMan<visBase::Transformation>	tempzstretchtrans_;

    RefMan<visBase::Transformation>	inlcrlrotation_;
    RefMan<visBase::Transformation>	inlcrlscale_;
    RefMan<visBase::Transformation>	utm2disptransform_;

    RefMan<ZAxisTransform>	datatransform_;

    RefMan<visBase::Annotation> annot_;
    RefMan<visBase::MarkerSet>	markerset_;
    RefMan<visBase::PolygonSelection> polyselector_;
    Selector<Coord3>*		coordselector_ = nullptr;
    RefMan<visBase::SceneColTab> scenecoltab_;

    RefMan<visBase::TopBotImage> topimg_;
    RefMan<visBase::TopBotImage> botimg_;
    int				getImageFromPar(const IOPar&,const char*,
						visBase::TopBotImage*&);

    Coord3			xytmousepos_;
    TrcKey			mousetrckey_;
    BufferString		mouseposval_;
    uiString			mouseposstr_;
    const MouseCursor*		mousecursor_ = nullptr;
    IOPar&			infopar_;

    float			curzstretch_ = 2.f;

    const ZDomain::Info*	zdomaininfo_;
    float			zscale_;
    KeyboardEvent		kbevent_;
    MouseEvent			mouseevent_;
    TrcKeyZSampling		inittkzs_;
    TrcKeyZSampling		tkzs_;
    TrcKeyZSampling		annotscale_;

    bool			ctshownusepar_ = false;
    bool			usepar_ = false;
    bool			moreobjectstodo_ = false;
    Threads::Lock		updatelock_;

    static const char*		sKeyShowAnnot();
    static const char*		sKeyShowScale();
    static const char*		sKeyShowGrid();
    static const char*		sKeyAnnotFont();
    static const char*		sKeyAnnotColor();
    static const char*		sKeyMarkerColor();
    static const char*		sKeyShowCube();
    static const char*		sKeyZAxisTransform();
    static const char*		sKeyAppAllowShading();
    static const char*		sKeyTopImageID();
    static const char*		sKeyBotImageID();

public:
    Coord3			getTopBottomIntersection(
				    const visBase::EventInfo&,
				    bool outerface,bool ignoreocclusion) const;
    Coord3			getTopBottomSurveyPos(
				    const visBase::EventInfo&, bool outerface,
				    bool ignoreocclusion,
				    bool inlcrlspace=true ) const;

    void			setMoreObjectsToDoHint(bool yn);
    bool			getMoreObjectsToDoHint() const;
    void			selectPosModeManipObj(const VisID& selid);
};

} // namespace visSurvey
