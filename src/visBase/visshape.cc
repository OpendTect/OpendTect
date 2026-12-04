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
#include "vistexturechannels.h"
#include "vistexturecoords.h"
#include "vistransform.h"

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


} // namespace visBase
