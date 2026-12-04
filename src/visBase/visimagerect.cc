/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visimagerect.h"
#include "pickset.h"
#include "odimage.h"
#include "viscoord.h"
#include "vismaterial.h"

namespace visBase
{
void ImageRect::setDisplayTransformation( const mVisTrans* trans )
{
    trans_ = trans;
}


} // namespace visBase
