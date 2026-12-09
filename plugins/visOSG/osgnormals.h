#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"
#include "visbackend.h"
#include "visnormals.h"
#include "visosg.h"

#include <osg/Array>
#include <osg/ref_ptr>

namespace visBase
{

mExpClass(visOSG) OSGNormals : public Normals
{
public:
			mDefaultFactoryInstantiation( Normals,
				OSGNormals, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

    osg::Vec3Array*	osgArray();
    const osg::Vec3Array* osgArray() const;

protected:
			OSGNormals();
			~OSGNormals();

    int			arraySize() const override;
    void		resizeArray(int) override;
    void		clearArray() override;
    void		pushArray(const Coord3&) override;
    void		setArrayNormal(int,const Coord3&) override;
    Coord3		getArrayNormal(int) const override;
    void		popArray() override;

    osg::ref_ptr<osg::Vec3Array> arr_;
};

} // namespace visBase
