#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "visshapepart.h"

#include <osg/ref_ptr>

namespace osgGeo { class PolyLineNode; }


namespace visBase
{

/*!\brief OSG side of a PolyLine3D: the shape's node is an
  osgGeo::PolyLineNode, which gets the vertex array and the primitive sets.
  There is no geometry for normals, colours or line styles. */

mExpClass(visOSG) OSGPolyLine3DPart : public PolyLine3DPart
{
public:

    static void		initClass();
			//!< Registers the OSG polyline part creator

    void		setRenderMode(RenderMode) override;
    void		enableRenderLighting(bool) override;
    void		setPrimitiveType(
			    Geometry::PrimitiveSet::PrimitiveType) override
			{}

    void		setCoordinates(Coordinates*) override;
    void		setNormals(Normals*,VertexShape::BindType) override
			{}
    void		setNormalBinding(VertexShape::BindType) override
			{}
    void		dirtyCoordinates(bool,VertexShape::BindType) override
			{}
    void		dirtyGeometry() override		{}
    Coord3		getComputedNormal(int) const override
			{ return Coord3( 0., 0., 0. ); }

    void		addPrimitiveSet(Geometry::PrimitiveSet&) override;
    void		removePrimitiveSet(
				const Geometry::PrimitiveSet&) override;
    void		removeAllPrimitiveSets() override;
    void		touchPrimitiveSet(int) override;

    void		attachMaterial(Material&) override	{}
    void		detachMaterial(Material&) override	{}
    void		setLineStyleOverride(DrawStyle*) override {}

    void		setRadius(float) override;
    void		setResolution(int) override;
    int			getResolution() const override;

protected:
			OSGPolyLine3DPart(VertexShape&);
			~OSGPolyLine3DPart();

private:

    static PolyLine3DPart* createPart(VertexShape&);

    osg::ref_ptr<osgGeo::PolyLineNode>	polyline_;
};

} // namespace visBase
