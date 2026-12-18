#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "factory.h"
#include "visshape.h"


namespace visBase
{

class Coordinates;
class DrawStyle;
class Material;
class Normals;
class TextureChannels;

/*!\brief Backend side of a VertexShape: its geometry node, arrays,
  primitive sets and per-vertex colours. Made by the backend; the shape
  owns it. Not part of the NodeBundle: nothing here is a generic graph
  operation. */

mExpClass(visBase) ShapePart
{
public:
    virtual		~ShapePart();

    static ShapePart*	create(VertexShape&,const char* backendkey);
			/*!< Null when the backend has no shape part. Each
			     backend registers its creator in factory(). */
    static ::Factory1Param<ShapePart,VertexShape&>& factory();

			// Shape state, on the bundle's state set
    virtual void	setRenderMode(RenderMode)			= 0;
    virtual void	enableRenderLighting(bool)			= 0;
    virtual void	setPrimitiveType(
			    Geometry::PrimitiveSet::PrimitiveType)	= 0;

			// Arrays
    virtual void	setCoordinates(Coordinates*)			= 0;
    virtual void	setNormals(Normals*,VertexShape::BindType)	= 0;
    virtual void	setNormalBinding(VertexShape::BindType)		= 0;
    virtual void	dirtyCoordinates(bool autonormals,
					 VertexShape::BindType)		= 0;
    virtual void	dirtyGeometry()					= 0;
    virtual Coord3	getComputedNormal(int) const			= 0;

			// Primitive sets
    virtual void	addPrimitiveSet(Geometry::PrimitiveSet&)	= 0;
    virtual void	removePrimitiveSet(const Geometry::PrimitiveSet&) = 0;
    virtual void	removeAllPrimitiveSets()			= 0;
    virtual void	touchPrimitiveSet(int)				{}

			// Material and draw style
    virtual void	attachMaterial(Material&)			= 0;
    virtual void	detachMaterial(Material&)			= 0;
    virtual void	setLineStyleOverride(DrawStyle*)		= 0;
			/*!< The draw style's line stipple on the geometry
			     itself, switched on and overriding the parents
			     (PolyLine) */

    virtual void	setTextureChannels(TextureChannels* prev,
					   TextureChannels* next)	{}
    virtual const unsigned char* getTextureData(int&,int&,int&) const
			{ return nullptr; }
    virtual void	forceRedraw(bool)				{}

protected:

    TextureChannels*	textureChannels();
    const TextureChannels* textureChannels() const;
    bool		needsTextureUpdate() const;
    void		setTextureUpdate(bool yn);
    Coordinates*	coordinates();
    TextureCoords*	textureCoords();

			ShapePart(VertexShape&);

    VertexShape&	owner_;

private:
			mOD_DisableCopy(ShapePart);
};


/*!\brief Backend side of a PolyLine3D: a polyline rendered as a tube.
  The shape's node is the backend's polyline node, so there is no
  geometry node for normals, colours or line styles. */

mExpClass(visBase) PolyLine3DPart : public ShapePart
{
public:
    static PolyLine3DPart* create(VertexShape&,const char* backendkey);
			/*!< Null when the backend has no polyline part. */
    static ::Factory1Param<PolyLine3DPart,VertexShape&>& factory();

    virtual void	setRadius(float)				= 0;
    virtual void	setResolution(int)				= 0;
    virtual int		getResolution() const				= 0;

protected:
			PolyLine3DPart(VertexShape&);
};

} // namespace visBase
