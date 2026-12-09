#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"
#include "visbackend.h"
#include "visosg.h"
#include "vistexturecoords.h"

#include <osg/Array>
#include <osg/ref_ptr>

namespace visBase
{

mExpClass(visOSG) OSGTextureCoords : public TextureCoords
{
public:
			mDefaultFactoryInstantiation( TextureCoords,
				OSGTextureCoords, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

    osg::Vec2Array*	osgArray();
    const osg::Vec2Array* osgArray() const;

protected:
			OSGTextureCoords();
			~OSGTextureCoords();

    int			arraySize() const override;
    void		resizeArray(int) override;
    void		clearArray() override;
    void		pushArray(const Coord&) override;
    void		setArrayCoord(int,const Coord&) override;
    Coord		getArrayCoord(int) const override;
    void		popArray() override;
    void		copyArrayFrom(const TextureCoords&) override;

    osg::ref_ptr<osg::Vec2Array> arr_;
};

} // namespace visBase
