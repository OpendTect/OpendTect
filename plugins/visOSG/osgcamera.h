#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "osgnodebundle.h"
#include "visbackend.h"
#include "viscamera.h"

#include <osg/Camera>

namespace osg { class Light; }


namespace visBase
{

mExpClass(visOSG) OSGCamera : public Camera
{
public:
			mDefaultFactoryInstantiation( Camera,
				OSGCamera, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

    osg::Camera*	osgCamera() const;
    static osg::Camera* osgCamera(const Camera*);
			//!<Null when not an OSGCamera
    static osg::Light*	headlight(const Camera*);
			//!<Null until the camera sits in a view

    const osg::RenderInfo* getRenderInfo() const { return renderinfo_; }
			//!<Only available during pre/post draw cb

protected:
			OSGCamera();
			~OSGCamera();

    OD::Color		getBackgroundColor() const override;
    Coord3		getTranslation() const override;
    Coord3		getScale() const override;
    void		getRotation(Coord3&,double&) const override;
    void		getLookAtMatrix(Coord3&,Coord3&,Coord3&) const override;
    void		setBackgroundColor(const OD::Color&) override;

private:

    class DrawCB : public osg::Camera::DrawCallback
    {
    public:
			DrawCB( OSGCamera& cam, bool pre )
			    : camera_(cam), pre_(pre)	{}
	void		operator()(osg::RenderInfo& ri) const override
			{ camera_.onDraw( pre_, ri ); }
	void		operator()(const osg::Camera&) const override	{}
	OSGCamera&	camera_;
	bool		pre_;
    };

    void		onDraw(bool pre,const osg::RenderInfo&) const;
    void		notifyDraw(bool pre,const osg::RenderInfo&);
    void		decompose(osg::Vec3d& trans,osg::Quat& rot,
				  osg::Vec3d& scale) const;

    osg::ref_ptr<osg::Camera>	oscam_;
    osg::ref_ptr<DrawCB>	predraw_;
    osg::ref_ptr<DrawCB>	postdraw_;
    const osg::RenderInfo* renderinfo_ = nullptr;
};

} // namespace visBase
