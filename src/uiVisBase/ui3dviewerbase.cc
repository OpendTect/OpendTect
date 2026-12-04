/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "ui3dviewerbase.h"

#include "bufstringset.h"
#include "stringview.h"


ui3DViewerBase::ui3DViewerBase( uiParent* parnt, const char* nm,
				uiObjectBody& body )
    : uiObject(parnt,nm,body)
    , viewmodechanged(this)
    , pageupdown(this)
{}


ui3DViewerBase::~ui3DViewerBase()
{}


visBase::Scene* ui3DViewerBase::getScene()
{
    return nullptr;
}


const visBase::Scene* ui3DViewerBase::getScene() const
{
    return nullptr;
}


void ui3DViewerBase::enableAnimation( bool )
{}


bool ui3DViewerBase::isAnimationEnabled() const
{
    return false;
}


void ui3DViewerBase::setMouseWheelZoomFactor( float )
{}


float ui3DViewerBase::getMouseWheelZoomFactor() const
{
    return 0.f;
}


void ui3DViewerBase::setReversedMouseWheelDirection( bool )
{}


bool ui3DViewerBase::getReversedMouseWheelDirection() const
{
    return false;
}


void ui3DViewerBase::setWheelDisplayMode( OD::WheelMode )
{}


OD::WheelMode ui3DViewerBase::getWheelDisplayMode() const
{
    return OD::WheelMode::OnHover;
}


void ui3DViewerBase::setKeyBindings( const char* )
{}


void ui3DViewerBase::getAllKeyBindings( BufferStringSet& ) const
{}


const char* ui3DViewerBase::getCurrentKeyBindings() const
{
    return nullptr;
}


void ui3DViewerBase::savePropertySettings() const
{}


Coord3 ui3DViewerBase::getCameraPosition() const
{
    return Coord3::udf();
}


StringView ui3DViewerBase::sKeyBindingSettingsKey()
{
    return "dTect.MouseControls.Default";
}
