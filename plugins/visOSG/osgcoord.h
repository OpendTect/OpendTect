#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"
#include "visbackend.h"
#include "viscoord.h"
#include "visosg.h"

#include <osg/Array>

namespace visBase
{

mExpClass(visOSG) OSGCoordinates : public Coordinates
{
public:
			mDefaultFactoryInstantiation( Coordinates,
				OSGCoordinates, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

    osg::Array*		osgArray();
    const osg::Array*	osgArray() const;

protected:
			OSGCoordinates();
			~OSGCoordinates();

    int			arraySize() const override;
    void		resizeArray(int) override;
    void		clearArray() override;
    void		pushArray(const Coord3&) override;
    void		insertArray(int,const Coord3&) override;
    void		setArrayPos(int,const Coord3&) override;
    Coord3		getArrayPos(int) const override;
    bool		isArrayPosDefined(int) const override;
    void		eraseArray(int) override;
    void		dirtyArray() const override;
    void		copyArrayFrom(const Coordinates&) override;
    void		setArrayAllZ(const float*,int,float,float,bool) override;

    osg::Vec3Array*	arr_;
};

} // namespace visBase
