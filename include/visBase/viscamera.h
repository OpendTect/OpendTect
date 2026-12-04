#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "color.h"
#include "factory.h"
#include "position.h"
#include "visdata.h"

namespace osg { class Camera; class RenderInfo; }

namespace visBase
{

/*!\brief Camera. Create with the backend key. OSGCamera and VSGCamera are the
    implementations.
*/

mExpClass(visBase) Camera : public virtual DataObject
{
public:

    static RefMan<Camera>	create(const char* backendkey);
    static void			initClass();
    static const char*		getStaticClassName();
    static const char*		sFactoryKeyword();
				mDefineFactory1ParamInClass(Camera,const char*,
							    factory)

    const char*			getClassName() const override;

    virtual osg::Camera*	osgCamera() const	{ return nullptr; }
    virtual OD::Color		getBackgroundColor() const;
    virtual Coord3		getTranslation() const;
    virtual Coord3		getScale() const;
    virtual void		getRotation(Coord3& vec,double& angle) const;
    virtual void		getLookAtMatrix(Coord3&,Coord3&,Coord3&) const;
    virtual void		setBackgroundColor(const OD::Color&);

    Notifier<Camera>		preDraw;
    Notifier<Camera>		postDraw;

    const osg::RenderInfo*	getRenderInfo() const { return renderinfo_; }
				//!<Only available during pre/post draw cb

protected:
				explicit Camera(const char* backendkey);
				~Camera();

    void			notifyDraw(bool pre,const osg::RenderInfo&);

private:
				mOD_DisableCopy(Camera)
    static DataObject*		createInternal(const char*);

    const osg::RenderInfo*	renderinfo_ = nullptr;

};

} // namespace visBase
