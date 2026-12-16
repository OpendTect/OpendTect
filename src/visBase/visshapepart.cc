/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visshapepart.h"


mImplFactory1Param( visBase::ShapePart, visBase::VertexShape&,
		    visBase::ShapePart::factory )

mImplFactory1Param( visBase::PolyLine3DPart, visBase::VertexShape&,
		    visBase::PolyLine3DPart::factory )


visBase::ShapePart::ShapePart( VertexShape& owner )
    : owner_(owner)
{
}


visBase::ShapePart::~ShapePart()
{
}


visBase::TextureChannels* visBase::ShapePart::textureChannels()
{
    return owner_.channels_.ptr();
}


const visBase::TextureChannels* visBase::ShapePart::textureChannels() const
{
    return owner_.channels_.ptr();
}


bool visBase::ShapePart::needsTextureUpdate() const
{
    return owner_.needstextureupdate_;
}


void visBase::ShapePart::setTextureUpdate( bool yn )
{
    owner_.setUpdateVar( owner_.needstextureupdate_, yn );
}


visBase::Coordinates* visBase::ShapePart::coordinates()
{
    return owner_.coords_.ptr();
}


visBase::TextureCoords* visBase::ShapePart::textureCoords()
{
    return owner_.texturecoords_.ptr();
}


visBase::ShapePart* visBase::ShapePart::create( VertexShape& shape,
						const char* backendkey )
{
    return factory().create( backendkey, shape );
}


visBase::PolyLine3DPart::PolyLine3DPart( VertexShape& owner )
    : ShapePart(owner)
{
}


visBase::PolyLine3DPart* visBase::PolyLine3DPart::create( VertexShape& shape,
						const char* backendkey )
{
    return factory().create( backendkey, shape );
}
