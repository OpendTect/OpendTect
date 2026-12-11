#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "draw.h"
#include "indexedshape.h"
#include "visobject.h"

namespace visBase
{

class NodeState;
class ForegroundLifter;
class VisColorTab;
class Material;
class Coordinates;
class Normals;
class ShapePart;
class TextureChannels;
class TextureCoords;


mExpClass(visBase) Shape : public VisualObject
{
public:

    inline const Material*	getMaterial() const
				{ return material_.ptr(); }
    inline Material*		getMaterial() override
				{ return material_.ptr(); }
    void			setMaterial(Material*) override;

    void			setMaterialBinding(int);
    static int			cOverallMaterialBinding()	{ return 0; }
    static int			cPerVertexMaterialBinding()	{ return 2; }

    int				getMaterialBinding() const;

    void			setRenderMode(RenderMode);
    void			enableRenderLighting(bool);
    //! osg default render lighting is on

    int				usePar(const IOPar&);
    void			fillPar(IOPar&) const;

protected:
				explicit Shape(const char* backendkey);
				~Shape();

    virtual ShapePart*		shapePart()		{ return nullptr; }
				//!< The backend part that renders the shape

    RefMan<Material>		material_;

    Material*			gtMaterial();
    const Material*		gtMaterial() const;

    static const char*		sKeyOnOff();
    static const char*		sKeyTexture();
    static const char*		sKeyMaterial();
};


mExpClass(visBase) VertexShape : public Shape
{
// Textures: back when the Textures group is converted
#if 0
    class TextureCallbackHandler;
    class NodeCallbackHandler;
#endif // Textures

public:

			mCreateDataObj(VertexShape);

    void		setPrimitiveType(Geometry::PrimitiveSet::PrimitiveType);
			//!<Should be called before adding statesets
    void		setNormals(Normals*);
    void		setTextureCoords(TextureCoords*);

    Normals*		getNormals()		{ return gtNormals(); }
    const Normals*	getNormals() const	{ return gtNormals(); }
    TextureCoords*	getTextureCoords()	{ return gtTextureCoords(); }
    const TextureCoords* getTextureCoords() const { return gtTextureCoords(); }

    virtual  void	  setCoordinates(Coordinates*);
    virtual  Coordinates* getCoordinates()	{ return coords_.ptr(); }
    virtual  const Coordinates* getCoordinates() const
				{ return coords_.ptr(); }
    virtual  void	  setLineStyle(const OD::LineStyle&){};

    void		setDisplayTransformation(const mVisTrans*) override;
			/*!<\note The transformation is forwarded to the
			     the coordinates, if you change coordinates,
			     you will have to setTransformation again.	*/
    const mVisTrans*	getDisplayTransformation() const override;
			/*!<\note Direcly relayed to the coordinates */

    void		dirtyCoordinates();

    void		addPrimitiveSet(Geometry::PrimitiveSet*);
    void		removePrimitiveSet(const Geometry::PrimitiveSet*);
    void		removeAllPrimitiveSets();
    int			nrPrimitiveSets() const;
    virtual void	touchPrimitiveSet(int);
    Geometry::PrimitiveSet*	getPrimitiveSet(int);
    const Geometry::PrimitiveSet* getPrimitiveSet(int) const;
    void		setMaterial(Material*) override;
    void		materialChangeCB(CallBacker*);
			//!< Chooses the colour binding, attaches the colours
    void		coordinatesChangedCB(CallBacker*);
    void		enableCoordinatesChangedCB(bool yn)
			{ usecoordinateschangedcb_ = yn; }
    void		useAutoNormalComputation(bool);
    bool		useAutoNormalComputation() const
			    { return useautonormals_; }
    Coord3		getComputedNormal(int) const;
			//!< Normal computed by the backend (auto normals)

    enum		BindType{ BIND_OFF = 0,BIND_OVERALL,
				       BIND_PER_PRIMITIVE_SET,
				       BIND_PER_PRIMITIVE, BIND_PER_VERTEX};
    void		setColorBindType(BindType);
    int			getNormalBindType();
    void		setNormalBindType(BindType);

// Textures: back when the Textures group is converted
#if 0
    void		setTextureChannels(TextureChannels*);
    const unsigned char*  getTextureData(int&,int&,int&) const;
    void		forceRedraw(bool=true);
#endif // Textures

protected:
			VertexShape(const char* backendkey,
				    Geometry::PrimitiveSet::PrimitiveType,
				    bool createpart=true);
			/*!< If createpart is false, the derived class makes
			     the backend part and gives it the coordinates. */

			~VertexShape();

    ShapePart*		shapePart() override	{ return part_.ptr(); }

    Normals*		gtNormals();
    const Normals*	gtNormals() const;
    TextureCoords*	gtTextureCoords();
    const TextureCoords* gtTextureCoords() const;

// Textures: back when the Textures group is converted
#if 0
    void		setUpdateVar(bool& var,bool yn);
			//!<Will trigger redraw request if necessary

    bool		needstextureupdate_			= false;
			// Only set via setUpdateVar(.)
#endif // Textures

    RefMan<Normals>	normals_;
    RefMan<Coordinates> coords_;
    RefMan<TextureCoords> texturecoords_;

    PtrMan<ShapePart>	part_;

    bool		useautonormals_				= false;
    bool		usecoordinateschangedcb_		= true;

    BindType		colorbindtype_			= BIND_OVERALL;
    BindType		normalbindtype_			= BIND_PER_VERTEX;

// Textures: back when the Textures group is converted
#if 0
    RefMan<TextureChannels>	channels_;
    NodeCallbackHandler*	nodecallbackhandler_		= nullptr;
    TextureCallbackHandler*	texturecallbackhandler_		= nullptr;
    Threads::Lock		redrawlock_;
    bool			isredrawing_			= false;
#endif // Textures

    Geometry::PrimitiveSet::PrimitiveType	primitivetype_;

    Threads::Lock				lock_;
						/*!<lock protects the
						primitive sets */
    RefObjectSet<Geometry::PrimitiveSet>	primitivesets_;

};

} // namespace visBase
