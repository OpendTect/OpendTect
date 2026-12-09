#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "objectset.h"
#include "osgnodestate.h"
#include "vismaterial.h"
#include "visbackend.h"

#include <osg/Material>

namespace osg { class Array; class Geometry; }


namespace visBase
{

mExpClass(visOSG) OSGMaterial : public Material, public OSGNodeState
{
public:
			mDefaultFactoryInstantiation( Material, OSGMaterial,
				sKeyOSGBackend(), ::toUiString("OSG") )

    void		setFrom(const Material&,bool trigger=false) override;
    void		setColor(const OD::Color&,int idx=-1,
				 bool trigger=true) override;
    OD::Color		getColor(int matnr=0) const override;
    void		removeColor(int idx) override;
    void		setTransparency(float,int idx=0,
					bool updt=false) override;
    void		setAllTransparencies(float) override;
    float		getTransparency(int idx=0) const override;
    const TypeSet<OD::Color> getColors() override;
    int			nrOfMaterial() const override;
    void		clear() override;

    void		attachGeometry(osg::Geometry*);
    void		detachGeometry(osg::Geometry*);

    static osg::Material::ColorMode getOsgColorMode(ColorMode);

protected:
			OSGMaterial();
			~OSGMaterial();

    void		updateMaterial() override;
    void		applyAttribute(osg::StateSet*,
				       osg::StateAttribute*) override;

private:

    void		setColorArray(osg::Array*);
    void		updateTransparencies();
    void		updateTransparency(osg::StateSet*) const;
			/*!< Blending and the transparent render bin on the
			     state sets this material is attached to */

    osg::Material*			material_;
    osg::Array*				osgcolorarray_	= nullptr;
    ObjectSet<osg::Geometry>		attachedgeoms_;
};

} // namespace visBase
