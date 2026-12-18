#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "thread.h"
#include "visshapepart.h"

#include "indexedshape.h"

#include <osg/PrimitiveSet>
#include <osg/ref_ptr>

namespace osg { class Geode; class Geometry; class Group; class StateSet; }


namespace visBase
{

/*!\brief OSG side of a VertexShape: a group holding a geode with one
  geometry, which gets the vertex, normal and colour arrays and the
  primitive sets. The group is the shape's node. */

mExpClass(visOSG) OSGShapePart : public ShapePart
{
public:

    static void		initClass();
			//!< Registers the OSG shape part creator

    void		setRenderMode(RenderMode) override;
    void		enableRenderLighting(bool) override;
    void		setPrimitiveType(
			    Geometry::PrimitiveSet::PrimitiveType) override;

    void		setCoordinates(Coordinates*) override;
    void		setNormals(Normals*,VertexShape::BindType) override;
    void		setNormalBinding(VertexShape::BindType) override;
    void		dirtyCoordinates(bool autonormals,
					 VertexShape::BindType) override;
    void		dirtyGeometry() override;
    Coord3		getComputedNormal(int) const override;

    void		addPrimitiveSet(Geometry::PrimitiveSet&) override;
    void		removePrimitiveSet(
				const Geometry::PrimitiveSet&) override;
    void		removeAllPrimitiveSets() override;

    void		attachMaterial(Material&) override;
    void		detachMaterial(Material&) override;
    void		setLineStyleOverride(DrawStyle*) override;

    void		setTextureChannels(TextureChannels* prev,
					   TextureChannels* next) override;
    const unsigned char* getTextureData(int&,int&,int&) const override;
    void		forceRedraw(bool yn) override;

    static void		applyRenderMode(osg::StateSet&,RenderMode);
    static void		applyRenderLighting(osg::StateSet&,bool);
			//!< Shared with the other OSG shape parts

protected:
			OSGShapePart(VertexShape&);
			~OSGShapePart();

private:

    void		useVertexBufferRender(bool);
			/*!< If true, OSG renders with vertex buffers and no
			     display list, otherwise with a display list */

    static ShapePart*	createPart(VertexShape&);

    class		TextureCallbackHandler;
    class		NodeCallbackHandler;

    osg::ref_ptr<osg::Group>	root_;
			//!< Needed because pushStateSet() in the texture
			//!< cull callback has no effect on geodes
    osg::ref_ptr<osg::Geode>	geode_;
    osg::ref_ptr<osg::Geometry> geom_;

    osg::ref_ptr<TextureCallbackHandler>	texturecallbackhandler_;
    osg::ref_ptr<NodeCallbackHandler>		nodecallbackhandler_;
    Threads::Lock		redrawlock_;
    bool			isredrawing_		= false;
};

/*!\brief The OSG primitive set behind a Geometry::PrimitiveSet that the
  OSGPrimitiveSetCreator made. */

mExpClass(visOSG) OSGPrimitiveSet
{
public:
    virtual osg::PrimitiveSet*		getPrimitiveSet()	= 0;
    virtual const osg::PrimitiveSet*	getPrimitiveSet() const = 0;

    static GLenum getGLEnum(Geometry::PrimitiveSet::PrimitiveType tp)
    {
	switch ( tp )
	{
	    case Geometry::PrimitiveSet::Triangles:
		return GL_TRIANGLES;
	    case Geometry::PrimitiveSet::TriangleFan:
		return GL_TRIANGLE_FAN;
	    case Geometry::PrimitiveSet::TriangleStrip:
		return GL_TRIANGLE_STRIP;
	    case Geometry::PrimitiveSet::Lines:
		return GL_LINES;
	    case Geometry::PrimitiveSet::Points:
		return GL_POINTS;
	    case Geometry::PrimitiveSet::LineStrips:
		return GL_LINE_STRIP;
	    default:
		break;
	}

	return GL_POINTS;
    }
};


/*!\brief Makes the primitive sets as OSG primitive sets. Set as the
  Geometry module's creator when visOSG loads. */

mExpClass(visOSG) OSGPrimitiveSetCreator : public Geometry::PrimitiveSetCreator
{
    Geometry::PrimitiveSet* doCreate(bool,bool) override;
};

} // namespace visBase
