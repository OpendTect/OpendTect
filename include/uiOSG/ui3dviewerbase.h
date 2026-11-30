#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiosgmod.h"

#include "color.h"
#include "uiobj.h"
#include "uiosgutil.h"

class FontData;
class IOPar;
namespace visBase
{ class PolygonSelection; class Scene; class SceneColTab; }

mExpClass(uiOSG) ui3DViewerBase : public uiObject
{
public:
			~ui3DViewerBase();

    virtual SceneID	sceneID() const					= 0;
    virtual void	setScene(visBase::Scene*)			= 0;
    virtual visBase::Scene*	  getScene()				= 0;
    virtual const visBase::Scene* getScene() const			= 0;

    virtual void	setViewMode(bool)				= 0;
    virtual bool	isViewMode() const				= 0;

    virtual void	showRotAxis(bool)				= 0;
    virtual bool	rotAxisShown() const				= 0;

    virtual void	setAnnotationColor(const OD::Color&)		= 0;
    virtual OD::Color	getAnnotationColor() const			= 0;
    virtual void	setAnnotationFont(const FontData&)		= 0;

    enum PlaneType	{ X, Y, Z, Inl, Crl, YZ };
    virtual void	viewPlane(PlaneType)				= 0;
    virtual void	align()						= 0;
    virtual void	viewAll(bool animate=true)			= 0;
    virtual void	setStartupView()				= 0;
    virtual void	toHomePos()					= 0;
    virtual void	saveHomePos()					= 0;
    virtual void	resetHomePos()					= 0;

    virtual void	toggleCameraType()				= 0;
    virtual bool	isCameraPerspective() const			= 0;

    virtual OD::Color	getBackgroundColor() const			= 0;
			//!<setBackgroundColor() is virtual in uiObject

    virtual visBase::PolygonSelection* getPolygonSelector()		= 0;
    virtual visBase::SceneColTab* getSceneColTab()			= 0;

    virtual bool	setStereoType(OD::StereoType)			= 0;
    virtual OD::StereoType getStereoType() const			= 0;
    virtual void	setStereoOffset(float)				= 0;
    virtual float	getStereoOffset() const				= 0;

    virtual void	setWheelDisplayMode(OD::WheelMode)		= 0;
    virtual OD::WheelMode getWheelDisplayMode() const			= 0;
    virtual void	enableAnimation(bool)				= 0;
    virtual bool	isAnimationEnabled() const			= 0;

    virtual void	showColorBar(bool)				= 0;
    virtual bool	isColorBarShown() const				= 0;
    virtual void	setColorBarPos(OD::ColorBarPos)			= 0;
    virtual OD::ColorBarPos getColorBarPos() const			= 0;
    virtual void	setColorBarSize(int width,int height)		= 0;
    virtual Geom::Size2D<int> getColorBarSize() const			= 0;
    virtual void	getColorBarSizeLimits(bool horizontal,
				Interval<int>& width,
				Interval<int>& height) const		= 0;

    virtual void	fillPar(IOPar&) const				= 0;
    virtual bool	usePar(const IOPar&)				= 0;
    virtual void	savePropertySettings() const			= 0;

    enum class Feature	{ Animation, BackgroundGradient, AxesStyle,
			  WheelLook };
    virtual bool	supports(Feature) const		{ return false; }
			/*!<Whether the functions below do something. */

    virtual void	setBackgroundGradient(bool)	{}
    virtual bool	isBackgroundGradient() const	{ return false; }
    virtual void	setAxesStyle(OD::AxesStyle)	{}
    virtual OD::AxesStyle getAxesStyle() const
			{ return OD::AxesStyle::Classic; }
    virtual void	setWheelsGrowOnHover(bool)	{}
    virtual bool	isWheelsGrowOnHover() const	{ return false; }
    virtual void	setWheelStyle(OD::WheelStyle)	{}
    virtual OD::WheelStyle getWheelStyle() const
			{ return OD::WheelStyle::Classic; }

    Notifier<ui3DViewerBase>		viewmodechanged;
    CNotifier<ui3DViewerBase,bool>	pageupdown;

protected:
			ui3DViewerBase(uiParent*,const char* nm,
				       uiObjectBody&);

    static const char*	sKeydTectScene()	{ return "dTect.Scene."; }
    static const char*	sKeyAnimate()		{ return "Animate"; }
    static const char*	sKeyBGColor()		{ return "Background color"; }
    static const char*	sKeyWheelDisplayMode()	{ return "Wheel Display Mode"; }
};
