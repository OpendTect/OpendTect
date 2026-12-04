/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdataobject.h"
#include "visgeomindexedshape.h"
#include "coltab.h"
#include "datacoldef.h"
#include "datapointset.h"
#include "indexedshape.h"
#include "posvecdataset.h"
#include "survinfo.h"
#include "viscoord.h"
#include "visnormals.h"
#include "vispolygonoffset.h"
#include "vispolyline.h"
#include "vistexturecoords.h"
#include <osg/Geometry>
#include <osg/Geode>
#include <osg/UserDataContainer>
#include <osg/LightModel>

#define mNrMaterials		256
#define mNrMaterialSteps	255
#define mUndefMaterial		255
mCreateFactoryEntry( visBase::GeomIndexedShape );

namespace visBase
{
GeomIndexedShape::ColorHandler::ColorHandler( const char* backendkey )
    : attributecache_(0)
{
    material_ = Material::create( backendkey );
}


void GeomIndexedShape::setMaterial( Material* mat )
{
    if ( !vtexshape_ )
	return;

    if ( material_ )
	mDetachCB( material_->change, GeomIndexedShape::matChangeCB );

    if ( !mat )
	return;

    VisualObjectImpl::setMaterial( mat );
    if ( material_ )
	mAttachCB( material_->change, GeomIndexedShape::matChangeCB );

    colorhandler_->material_->setPropertiesFrom( *mat );
}


void GeomIndexedShape::updateMaterialFrom( const Material* mat )
{
    if ( !mat ) return;

    singlematerial_->setFrom( *mat );

    if ( isColTabEnabled() && colorhandler_ )
    {
	colorhandler_->material_->setPropertiesFrom( *mat );
	mapAttributeToColorTableMaterial();
    }
    enableColTab( colortableenabled_ );
}


void GeomIndexedShape::updateGeometryMaterial()
{
    if ( getMaterial() )
    {
	colorhandler_->material_->setPropertiesFrom( *getMaterial() );
	mapAttributeToColorTableMaterial();
	vtexshape_->setColorBindType( VertexShape::BIND_PER_VERTEX );
	vtexshape_->setMaterial( coltabmaterial_.ptr() );
    }
}

void GeomIndexedShape::setDataSequence( const ColTab::Sequence& seq )
{
    if ( seq!=colorhandler_->sequence_ )
    {
	colorhandler_->sequence_ = seq;
	TypeSet<OD::Color> colors;
	for ( int idx=0; idx<mNrMaterialSteps; idx++ )
	{
	    const float val = ( (float) idx )/( mNrMaterialSteps-1 );
	    const OD::Color col = seq.color( val );
	    colors += col;
	}

	colors += seq.undefColor();
	colorhandler_->material_->setColors( colors, false );
    }

   if ( isColTabEnabled() )
	updateGeometryMaterial();
}


void GeomIndexedShape::mapAttributeToColorTableMaterial()
{
    if ( !colorhandler_ || colorhandler_->attributecache_.size()<=0 )
	return;

    TypeSet<OD::Color> colors;

    for ( int idx=0; idx<vtexshape_->getCoordinates()->size(); idx++ )
    {
	const int coloridx = ColTab::Mapper::snappedPosition(
	    &colorhandler_->mapper_,colorhandler_->attributecache_[idx],
	    mNrMaterialSteps, mUndefMaterial );

	colors.add( colorhandler_->material_->getColor(coloridx ) );
    }

    coltabmaterial_->setColors( colors, false );
    coltabmaterial_->setPropertiesFrom( *colorhandler_->material_ );
}


} // namespace visBase
