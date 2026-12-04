#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivisbasemod.h"

#include "color.h"
#include "position.h"
#include "uiobj.h"
#include "uivisbaseutil.h"

class BufferStringSet;
class FontData;
class IOPar;
namespace visBase
{ class PolygonSelection; class Scene; class SceneColTabBase; }

mExpClass(uiVisBase) ui3DViewerBase : public uiObject
{
public:
			~ui3DViewerBase();

    virtual SceneID	sceneID() const					= 0;
    virtual void	setScene(visBase::Scene*)			= 0;
    virtual visBase::Scene* getScene();
    virtual const visBase::Scene* getScene() const;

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
    virtual void	setMapView(bool)				{}
    virtual bool	isMapView() const			{ return false; }
    virtual void	toHomePos()					= 0;
    virtual void	saveHomePos()					= 0;
    virtual void	resetHomePos()					= 0;

    virtual void	toggleCameraType()				= 0;
    virtual bool	isCameraPerspective() const			= 0;
    virtual Coord3	getCameraPosition() const;

    virtual OD::Color	getBackgroundColor() const			= 0;
			//!<setBackgroundColor() is virtual in uiObject

    virtual visBase::PolygonSelection* getPolygonSelector()		= 0;
    virtual visBase::SceneColTabBase* getSceneColTab()		= 0;

    virtual bool	setStereoType(OD::StereoType)			= 0;
    virtual OD::StereoType getStereoType() const			= 0;
    virtual void	setStereoOffset(float)				= 0;
    virtual float	getStereoOffset() const				= 0;

    virtual void	enableAnimation(bool);
    virtual bool	isAnimationEnabled() const;
    virtual void	setMouseWheelZoomFactor(float);
    virtual float	getMouseWheelZoomFactor() const;
    virtual void	setReversedMouseWheelDirection(bool);
    virtual bool	getReversedMouseWheelDirection() const;
    virtual void	setWheelDisplayMode(OD::WheelMode);
    virtual OD::WheelMode getWheelDisplayMode() const;
    virtual void	setKeyBindings(const char*);
    virtual void	getAllKeyBindings(BufferStringSet&) const;
    virtual const char*	getCurrentKeyBindings() const;
    virtual void	savePropertySettings() const;

    static StringView	sKeyBindingSettingsKey();

    virtual void	fillPar(IOPar&) const				= 0;
    virtual bool	usePar(const IOPar&)				= 0;

    Notifier<ui3DViewerBase>		viewmodechanged;
    CNotifier<ui3DViewerBase,bool>	pageupdown;

protected:
			ui3DViewerBase(uiParent*,const char* nm,
				       uiObjectBody&);
};
