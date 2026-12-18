/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visshape.h"

#include "iopar.h"
#include "viscoord.h"
#include "visdataman.h"
#include "visevent.h"
#include "vismaterial.h"
#include "visnormals.h"
#include "visshapepart.h"
#include "vistexturechannels.h"
#include "vistexturecoords.h"
#include "vistransform.h"

mCreateFactoryEntry( visBase::VertexShape );

namespace visBase
{
const char* Shape::sKeyOnOff()			{ return  "Is on";	}
const char* Shape::sKeyTexture()		{ return  "Texture";	}
const char* Shape::sKeyMaterial()		{ return  "Material";	}



Shape::Shape( const char* backendkey )
    : VisualObject( backendkey, false )
{
}


Shape::~Shape()
{
}


void Shape::setMaterialBinding( int nv )
{
    pErrMsg("Not Implemented" );
}


int Shape::getMaterialBinding() const
{
    pErrMsg("Not implemented");

    return cOverallMaterialBinding();
}


void Shape::setMaterial( Material* newitem )
{
    if ( material_ )
	removeNodeState( material_.ptr() );

    material_ = newitem;
    if ( newitem )
	addNodeState( newitem );
}


Material* Shape::gtMaterial()
{
    return material_.ptr();
}


const Material* Shape::gtMaterial() const
{
    return material_.ptr();
}


void Shape::enableRenderLighting( bool yn )
{
    ShapePart* part = shapePart();
    if ( part )
	part->enableRenderLighting( yn );
}


void Shape::setRenderMode( RenderMode mode )
{
    ShapePart* part = shapePart();
    if ( part )
	part->setRenderMode( mode );
}


void Shape::fillPar( IOPar& iopar ) const
{
    if ( material_ )
    {
	IOPar matpar;
	material_->fillPar( matpar );
	iopar.mergeComp( matpar, sKeyMaterial() );
    }

    iopar.setYN( sKeyOnOff(), isOn() );
}


int Shape::usePar( const IOPar& par )
{
    bool ison;
    if ( par.getYN( sKeyOnOff(), ison) )
	turnOn( ison );

    if ( material_ )
    {
	PtrMan<IOPar> matpar = par.subselect( sKeyMaterial() );
	material_->usePar( *matpar );
    }

    return 1;
}

//=============================================================================


VertexShape::VertexShape( const char* backendkey )
    : VertexShape(backendkey,Geometry::PrimitiveSet::Other)
{
}


VertexShape::VertexShape( const char* backendkey,
			  Geometry::PrimitiveSet::PrimitiveType tp,
			  bool createpart )
    : Shape( backendkey )
    , primitivetype_(tp)
{
    ref();
    if ( createpart )
	part_ = ShapePart::create( *this, backendkey );

    RefMan<Coordinates> coords = Coordinates::create( backendKey() );
    setCoordinates( coords.ptr() );
    setPrimitiveType( tp );
    unRefNoDelete();
}


VertexShape::~VertexShape()
{
    detachAllNotifiers();
    if ( getMaterial() )
	getMaterial()->change.remove( mCB(this,VertexShape,materialChangeCB) );

    setCoordinates( nullptr );
}


void VertexShape::setMaterial( Material* mt )
{
    if ( !mt )
	return;

    if ( material_ && part_ )
	part_->detachMaterial( *material_ );

    Shape::setMaterial( mt );
    materialChangeCB( nullptr );
}


void VertexShape::setCoordinates( Coordinates* coords )
{
    if ( coords == coords_.ptr() )
	return;

    if ( coords_ )
	mDetachCB( coords_->change, VertexShape::coordinatesChangedCB );

    coords_ = coords;
    if ( coords_ )
	mAttachCB( coords_->change, VertexShape::coordinatesChangedCB );

    if ( part_ )
	part_->setCoordinates( coords_.ptr() );
}


void VertexShape::setPrimitiveType( Geometry::PrimitiveSet::PrimitiveType tp )
{
    primitivetype_ = tp;
    if ( part_ )
	part_->setPrimitiveType( tp );
}


void VertexShape::dirtyCoordinates()
{
    if ( part_ )
	part_->dirtyCoordinates( useautonormals_, normalbindtype_ );
}


Coord3 VertexShape::getComputedNormal( int idx ) const
{
    return part_ ? part_->getComputedNormal( idx ) : Coord3( 0., 0., 0. );
}


void VertexShape::useAutoNormalComputation( bool yn )
{
    useautonormals_ = yn;
}


void VertexShape::setColorBindType( BindType bt )
{
    colorbindtype_ = bt;
}


int VertexShape::getNormalBindType()
{
    return normalbindtype_;
}


void VertexShape::setNormalBindType( BindType normalbindtype )
{
    normalbindtype_ = normalbindtype;
}


void VertexShape::materialChangeCB( CallBacker* )
{
    if ( !part_ || !material_ || !coords_ )
	return;

    if ( colorbindtype_ == BIND_OFF )
    {
	if ( coords_->size() && coords_->size()==material_->nrOfMaterial() )
	    colorbindtype_ = BIND_PER_VERTEX;
	else
	    colorbindtype_ = BIND_OVERALL;
    }

    material_->setColorBindType( colorbindtype_ );
    if ( coords_->size() > 0 )
	part_->attachMaterial( *material_ );

    requestSingleRedraw();
}


void VertexShape::coordinatesChangedCB( CallBacker* )
{
    if ( !usecoordinateschangedcb_ )
	return;

    if ( part_ && primitivesets_.size() && coords_->size() )
	dirtyCoordinates();
}


void VertexShape::setDisplayTransformation( const mVisTrans* tr )
{
    coords_->setDisplayTransformation( tr );
    if ( part_ )
	part_->dirtyGeometry();
}


const mVisTrans* VertexShape::getDisplayTransformation() const
{ return  coords_->getDisplayTransformation(); }


void VertexShape::setNormals( Normals* newitem )
{
    const bool hadnormals = normals_.ptr() != nullptr;
    normals_ = newitem;
    if ( part_ && (hadnormals || newitem) )
	part_->setNormals( newitem, normalbindtype_ );
}


Normals* VertexShape::gtNormals()
{
    return normals_.ptr();
}


const Normals* VertexShape::gtNormals() const
{
    return normals_.ptr();
}


void VertexShape::setTextureCoords( TextureCoords* newitem )
{
    if ( texturecoords_ )
	setUpdateVar( needstextureupdate_, true );

    texturecoords_ = newitem;
    if ( newitem )
	setUpdateVar( needstextureupdate_, true );
}


TextureCoords* VertexShape::gtTextureCoords()
{
    return texturecoords_.ptr();
}


const TextureCoords* VertexShape::gtTextureCoords() const
{
    return texturecoords_.ptr();
}


void VertexShape::addPrimitiveSet( Geometry::PrimitiveSet* p )
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    if ( !p || primitivesets_.indexOf( p ) != -1 )
	return;

    p->setPrimitiveType( primitivetype_ );
    if ( part_ )
	part_->addPrimitiveSet( *p );

    primitivesets_.add( p );
}


void VertexShape::removePrimitiveSet( const Geometry::PrimitiveSet* p )
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    const int pidx = primitivesets_.indexOf( p );
    if ( pidx == -1 )
	return;

    if ( part_ )
	part_->removePrimitiveSet( *primitivesets_[pidx] );

    primitivesets_.removeSingle( pidx );
}


void VertexShape::removeAllPrimitiveSets()
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    if ( part_ )
	part_->removeAllPrimitiveSets();

    primitivesets_.erase();
}


void VertexShape::touchPrimitiveSet( int idx )
{
    if ( part_ )
	part_->touchPrimitiveSet( idx );
}


int VertexShape::nrPrimitiveSets() const
{ return primitivesets_.size(); }


Geometry::PrimitiveSet* VertexShape::getPrimitiveSet( int idx )
{
    return primitivesets_[idx];
}


const Geometry::PrimitiveSet* VertexShape::getPrimitiveSet( int idx ) const
{
    return primitivesets_[idx];
}


void VertexShape::setTextureChannels( TextureChannels* channels )
{
    RefMan<TextureChannels> previous = channels_;
    channels_ = channels;
    if ( part_ )
	part_->setTextureChannels( previous.ptr(), channels );

    setUpdateVar( needstextureupdate_, true );
}


const unsigned char* VertexShape::getTextureData( int& width, int& height,
						  int& pixelsz ) const
{
    return part_ ? part_->getTextureData(width,height,pixelsz) : nullptr;
}


void VertexShape::forceRedraw( bool yn )
{
    if ( part_ )
	part_->forceRedraw( yn );
}


void VertexShape::setUpdateVar( bool& variable, bool yn )
{
    if ( yn )
	forceRedraw( true );

    variable = yn;
}

} // namespace visBase
