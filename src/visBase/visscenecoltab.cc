/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visscenecoltab.h"

mCreateBackendFactoryEntry( visBase::SceneColTab )

namespace visBase
{

SceneColTab::SceneColTab( const char* backendkey )
    : VisualObjectImpl(backendkey,false)
{
}


SceneColTab::~SceneColTab()
{
}

} // namespace visBase
