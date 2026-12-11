#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "refcount.h"
#include "uistring.h"
#include "visbackend.h"
#include "vispolygonselection.h"

#include <osg/NodeCallback>
#include <osg/ref_ptr>
#include <osgGeo/PolygonSelection>


namespace visBase
{

mExpClass(visOSG) SelectionCallBack : public osg::NodeCallback
{
public:
				SelectionCallBack(PolygonSelection*);
    void			operator()(osg::Node*,
					   osg::NodeVisitor*) override;

protected:
				~SelectionCallBack()			{}

    WeakPtr<PolygonSelection>	polysel_;
};


mExpClass(visOSG) OSGPolygonSelection : public PolygonSelection
{
public:
			mDefaultFactoryInstantiation( PolygonSelection,
				OSGPolygonSelection, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

protected:
			OSGPolygonSelection();
			~OSGPolygonSelection();

    void		applySelectionType(SelectionType) override;
    void		clearShape() override;
    int			nrShapePoints() const override;
    void		getShapePoints(TypeSet<Coord>&) const override;
    Coord		projectToScreen(const Coord3&) const override;
    bool		applyPrimaryCamera(Camera*) override;
    void		applyHUDCamera(Camera*) override;
    void		copyShapeFrom(const PolygonSelection&) override;

    osg::ref_ptr<osgGeo::PolygonSelection>	selector_;
    osg::ref_ptr<SelectionCallBack>		selectorcb_;
};

} // namespace visBase
