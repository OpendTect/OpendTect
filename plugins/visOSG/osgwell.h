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
#include "viswell.h"

#include <osg/ref_ptr>


namespace osgGeo { class WellLog; }


namespace visBase
{

mExpClass(visOSG) OSGWell : public Well
{
public:
			mDefaultFactoryInstantiation( Well,
				OSGWell, sKeyOSGBackend(),
				::toUiString("OSG") )

protected:
			OSGWell();
			~OSGWell();

    void		createLogDisplays() override;
    void		replaceLogDisplay(Side,bool tube) override;
    void		attachLogs(bool) override;
    bool		logsAttached() const override;
    void		clearLogDisplay(Side) override;
    void		clearAllLogDisplays() override;
    bool		beginLogData(Side,bool rev,bool fillrev,
				     bool fullfilled) override;
    bool		addLogPoint(Side,const Coord3&,float) override;
    bool		addFillPoint(Side,float val,float depth) override;
    void		endLogData(Side,float minshape,float maxshape,
				   float minfill,float maxfill) override;
    void		setLogLineColor(Side,const OD::Color&) override;
    const OD::Color&	getLogLineColor(Side) const override;
    void		setLogFillColors(Side,
					 const TypeSet<OD::Color>&) override;
    void		setLogDisplaySide(Side) override;
    bool		getLogDisplayStatus(Side) const override;
    void		setRepeatNumber(Side,unsigned int) override;
    unsigned int	getRepeatNumber(Side) const override;
    float		getRepeatStepImpl(Side) const override;
    void		setRepeatGap(Side,float) override;
    void		setLogFillOn(Side,bool) override;
    void		setSeisStyle(Side,bool) override;
    bool		getSeisStyle(Side) const override;
    void		setLogDisplayWidth(Side,float) override;
    float		getLogDisplayWidth(Side) const override;
    void		setLogDisplayLineWidth(Side,int) override;
    int			getLogDisplayLineWidth() const override;
    void		showLogDisplay(Side,bool) override;
    bool		getLogGeometryData(LogStyle,Side,TypeSet<Coord3>&,
				TypeSet<OD::Color>&,TypeSet<TypeSet<int> >&,
				TypeSet<Coord3>&,bool path) const override;

private:

    osg::ref_ptr<osgGeo::WellLog>&	logDisplayHolder(Side);
    osgGeo::WellLog*	getLogDisplay(Side);
    const osgGeo::WellLog* getLogDisplay(Side) const;

    osg::ref_ptr<osgGeo::WellLog>	leftlogdisplay_;
    osg::ref_ptr<osgGeo::WellLog>	rightlogdisplay_;
    osg::ref_ptr<osgGeo::WellLog>	centerlogdisplay_;
};

} // namespace visBase
