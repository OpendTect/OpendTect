#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "uistring.h"
#include "visbackend.h"
#include "visdragger.h"

namespace osg { class Group; class MatrixTransform; }
namespace osgManipulator { class Dragger; }

namespace visBase
{

class DraggerCallbackHandler;

mExpClass(visOSG) OSGDragger : public Dragger
{
public:
			mDefaultFactoryInstantiation( Dragger,
				OSGDragger, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGDragger();
			~OSGDragger();

    void		createDragger(Type) override;
    bool		hasDragger() const override;
    Coord3		getPosImpl() const override;
    void		rebuildDragger() override;
    void		setScaleAndTranslation(bool move=false) override;
    void		handleEvents(bool yn) override;
    bool		isHandlingEvents() const override;

private:

    friend class	DraggerCallbackHandler;

    void		initDragger(osgManipulator::Dragger*);
    osg::MatrixTransform* createDefaultDraggerGeometry();
    osg::MatrixTransform* createTranslateDefaultGeometry();

    osgManipulator::Dragger*	osgdragger_	= nullptr;
    osg::Group*			osgroot_	= nullptr;
    DraggerCallbackHandler*	cbhandler_	= nullptr;
    bool			is2dtranslate_	= false;
};

} // namespace visBase
