#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 uiObject showing a VSG-rendered Vulkan surface. Give it a
 uiMdiAreaWindow as parent to put it in the MDI workspace.

-*/

#include "uivsgmod.h"
#include "ui3dviewerbase.h"
#include "visvsgscenecoltab.h"
#include "visvsgsurvscene.h"
#include "ptrman.h"
#include "uistringset.h"

#include <vsg/all.h>

class dGBVSGViewer;
class dGBVSGWindow;
class uiVSGWindowHandler;
struct VSGMouseStatus;

namespace ODVsg
{
    class Axes;
    class Camera;
    class DataObjectGroup;
    class TextureChannels;
    class ThumbWheel;
}

namespace vsgGeo
{
    class AxesHandler;
    class GradientBackground;
    class NearFar;
    class ThumbWheelHandler;
    class Trackball;
}

mExpClass(uiVSG) uiVSGViewer : public ui3DViewerBase
{
public:
			uiVSGViewer(uiParent*,const char* nm="VSG Viewer");
			~uiVSGViewer();

    void		setAnnotationFont(const FontData&) override;
    FontData		annotationFont() const;

    void		showRotAxis(bool) override;
    bool		rotAxisShown() const override;
    void		setAxesStyle(OD::AxesStyle) override;
    OD::AxesStyle	getAxesStyle() const override;

    void		showColorBar(bool);
    bool		isColorBarShown() const;
    void		setColorBarPos(ODVsg::SceneColTab::Pos);
    ODVsg::SceneColTab::Pos getColorBarPos() const;
    void		setColorBarSize(int width,int height);
    Geom::Size2D<int>	getColorBarSize() const;

    void		setBackgroundColor(const OD::Color&) override;
    void		setBackgroundGradient(bool) override;
    bool		isBackgroundGradient() const override;
    OD::Color		getBackgroundColor() const override;
    void		setAnnotationColor(const OD::Color&) override;
    OD::Color		getAnnotationColor() const override;

    void		setWheelDisplayMode(OD::WheelMode) override;
    OD::WheelMode	getWheelDisplayMode() const override;
    static OD::WheelMode startWheelMode();
    void		setWheelsGrowOnHover(bool) override;
    bool		isWheelsGrowOnHover() const override;
    void		setWheelStyle(OD::WheelStyle) override;
    OD::WheelStyle	getWheelStyle() const override;

    bool		supports( Feature ) const override
			{ return true; }

    uiRetVal		takeScreenshot(int width,int height,
				       const char* destpath,float dpi=0.f);
			/*!<The labels keep their shape in a picture that is
			    squeezed or stretched. They are sized while a frame
			    is drawn and used from the next one, so the picture
			    is drawn twice. The window shares the labels, so
			    it is frozen for those frames: its view is left
			    out and the last picture stays. */
    bool		maxCaptureSize(uint32_t& maxwidth,
				       uint32_t& maxheight) const;

    ODVsg::Scene*	getScene() override;
    const ODVsg::Scene*	getScene() const override;
    SceneID		sceneID() const override;
    void		setScene(visBase::Scene*) override;
			//!<Needs an ODVsg::Scene. Only before the viewer is
			//!<first shown; without it the viewer makes its own
    ODVsg::TextureChannels* textureChannels();
			/*!<The data of the test plane, null without it. */

    void		setViewMode(bool yn) override;
			/*!<True: left button orbits. False: left button
			    picks and drags. */
    bool		isViewMode() const override;
    void		syncCursor()		{ updateCursor(); }

			// Not available in VSG yet: these do nothing
    void		viewPlane(PlaneType) override;
    visBase::PolygonSelection* getPolygonSelector() override;
    visBase::SceneColTabBase* getSceneColTab() override;
    bool		setStereoType(OD::StereoType) override;
    OD::StereoType	getStereoType() const override;
    void		setStereoOffset(float) override;
    float		getStereoOffset() const override;
    void		fillPar(IOPar&) const override;
    bool		usePar(const IOPar&) override;
    void		align() override;
    void		viewAll(bool animate=true) override;
    void		setStartupView() override;
    void		toHomePos() override;
    void		saveHomePos() override;
    void		resetHomePos() override;
    void		toggleCameraType() override;
    bool		isCameraPerspective() const override;
			//!<Always true: the VSG camera is perspective
    void		enableAnimation(bool) override;
			/*!<True: the scene keeps turning when the mouse
			    is released during a rotation. */
    bool		isAnimationEnabled() const override;
    void		savePropertySettings() const override;

private:

    class		SceneBoundsWatch;
    class		WheelLink;
    class		ColTabLink;

    uiObjectBody&	mkBody(uiParent*,const char* nm);

    void		showWheels(bool);
    void		applyAnnotationColor();
    void		setWheelColor(const OD::Color&);
    void		applyBackground();
    void		thumbWheelRotated(CallBacker*,float delta);
    void		cameraMoved(float hor,float vert,float dist,bool step);
    void		initializeVSG();
    void		setupVSG();
    void		setupHUD();
    void		setupOffscreenCapture();
    void		syncCameraViewport();
    void		windowShownCB(CallBacker*);
    void		windowResizedCB(CallBacker*);
    void		workAreaChangedCB(CallBacker*);
    void		viewModeToggledCB(CallBacker*);
    void		pageUpDownCB(CallBacker*);
    void		fitToBox(const vsg::dbox&,bool animate);
			/*!<Same viewing direction and up, new center and
			    distance so the box fits. */
    void		updateCursor();
			/*!<Forwards to uiVSGWindowHandler. */

    dGBVSGWindow*			window_;
    VSGMouseStatus*			statuscb_ = nullptr;
    vsg::ref_ptr<uiVSGWindowHandler>	windowhandler_;
    vsg::ref_ptr<dGBVSGViewer>		viewer_;
    vsg::ref_ptr<vsg::Window>		vsgwindow_;
    vsg::observer_ptr<vsg::RenderGraph>	windowgraph_;
    vsg::ref_ptr<vsg::Camera>		camera_;
    vsg::ref_ptr<vsgGeo::NearFar>	nearfar_;
    PtrMan<SceneBoundsWatch>		boundswatch_;
    vsg::ref_ptr<vsg::Group>		root_;
    RefMan<ODVsg::Scene>		scene_;
    RefMan<ODVsg::Camera>		viscamera_;
    RefMan<ODVsg::Camera>		vishudcamera_;
    RefMan<ODVsg::DataObjectGroup>	hudscene_;
    RefMan<ODVsg::Axes>		axes_;
    RefMan<ODVsg::SceneColTab>		scenecoltab_;
    RefMan<ODVsg::ThumbWheel>		horthumbwheel_;
    RefMan<ODVsg::ThumbWheel>		verthumbwheel_;
    RefMan<ODVsg::ThumbWheel>		distancethumbwheel_;
    vsg::ref_ptr<vsgGeo::ThumbWheelHandler> wheelhandler_;
    vsg::ref_ptr<vsgGeo::GradientBackground> background_;
    vsg::ref_ptr<vsg::ClearAttachments>	bgclear_;
    vsg::ref_ptr<vsg::View>		bgview_;
    vsg::ref_ptr<vsgGeo::AxesHandler>	axeshandler_;
    vsg::ref_ptr<vsgGeo::Trackball>	trackball_;
    PtrMan<WheelLink>			wheellink_;
    PtrMan<ColTabLink>			coltablink_;
    OD::WheelMode			wheelmode_ = OD::WheelMode::OnHover;
    bool				wheelsgrow_ = true;
    bool				allowthrow_ = true;
    OD::WheelStyle			wheelstyle_ = OD::WheelStyle::Glass;
    vsg::ref_ptr<vsg::Orthographic>	hudprojection_;
    vsg::ref_ptr<vsg::View>		hudview_;
    vsg::ref_ptr<vsg::ClearAttachments>	hudclear_;
    vsg::ref_ptr<vsg::Camera>		offscreenhudcamera_;
    vsg::ref_ptr<vsg::View>		offscreenhudview_;
    vsg::ref_ptr<vsg::ClearAttachments>	offscreenbgclear_;
    vsg::ref_ptr<vsg::View>		offscreenbgview_;
    vsg::ref_ptr<vsg::ClearAttachments>	offscreenhudclear_;
    FontData				annotfont_;
    bool				hasannotfont_ = false;
    bool				initfailed_ = false;

    vsg::ref_ptr<vsg::Camera>		offscreencamera_;
    vsg::ref_ptr<vsg::View>		offscreenview_;
    vsg::ref_ptr<vsg::Perspective>	offscreenperspective_;
    vsg::ref_ptr<vsg::Switch>		offscreenswitch_;
    vsg::ref_ptr<vsg::Switch>		windowswitch_;
    vsg::ref_ptr<vsg::RenderGraph>	offscreenrendergraph_;
    vsg::ref_ptr<vsg::ImageView>	transferimageview_;
    vsg::ref_ptr<vsg::Image>		captureImage_;
    vsg::ref_ptr<vsg::Node>		capturecommands_;
    VkExtent2D				bufferextent_{ 0, 0 };
    VkExtent2D				captureextent_{ 0, 0 };
};
