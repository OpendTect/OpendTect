#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "uistring.h"
#include "visannot.h"
#include "visbackend.h"

#include <osg/Geode>
#include <osg/Geometry>
#include <osg/ref_ptr>
#include <osgGeo/OneSideRender>


namespace visBase
{

mExpClass(visOSG) OSGAnnotation : public Annotation
{
public:
			mDefaultFactoryInstantiation( Annotation,
				OSGAnnotation, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

protected:
			OSGAnnotation();
			~OSGAnnotation();

    void		applyBox(const Coord3* corners) override;
    void		applyGridLines(const TypeSet<Coord3>& coords,
				       const TypeSet<int>* faceidxs) override;
    void		applyGridLinePlane(int idx,const Coord3& origin,
					   const Coord3& dir) override;
    void		showGridLinesImpl(bool) override;
    bool		gridLinesShown() const override;
    void		enableShading() override;

    osg::ref_ptr<osg::Geode>			geode_;
    osg::ref_ptr<osg::Geometry>			box_;
    osg::ref_ptr<osgGeo::OneSideRender>		gridlines_;
    osg::ref_ptr<osg::Vec3Array>		gridlinecoords_;
};

} // namespace visBase
