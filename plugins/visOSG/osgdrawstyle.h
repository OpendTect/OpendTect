#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "osgnodestate.h"
#include "visbackend.h"
#include "visdrawstyle.h"

namespace osg { class LineStipple; class LineWidth; class Point; }


namespace visBase
{

mExpClass(visOSG) OSGDrawStyle : public DrawStyle, public OSGNodeState
{
public:
			mDefaultFactoryInstantiation1Param( DrawStyle,
				OSGDrawStyle, const char*,
				sKeyOSGBackend(), ::toUiString("OSG") )

    void		attach(DataObject*) override;
    void		detach(DataObject*) override;
    void		setPixelDensity(float) override;

    osg::LineStipple*	getLineStipple()	{ return linestippleattrib_; }

protected:
			explicit OSGDrawStyle(const char* backendkey);
			~OSGDrawStyle();

    void		updatePointSize() override;
    void		updateLineStyle() override;

private:
    float		pixeldensity_;
    osg::Point*		pointsizeattrib_	= nullptr;
    osg::LineStipple*	linestippleattrib_	= nullptr;
    osg::LineWidth*	linewidthattrib_	= nullptr;
};

} // namespace visBase
