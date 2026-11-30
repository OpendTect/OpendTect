#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiosgmod.h"

#include "enums.h"

class NotifierAccess;

namespace OD
{
    mGlobal(uiOSG) bool useQOpenGL();
    mGlobal(uiOSG) void setOSGTimerCallbacks(const NotifierAccess&,
					     const NotifierAccess&);

    enum class WheelMode : std::int8_t { Never=0, Always=1, OnHover=2 };
				mDeclareNameSpaceEnumUtils(uiOSG,WheelMode)
    enum class WheelStyle : std::int8_t { Classic=0, Glass=1 };
				mDeclareNameSpaceEnumUtils(uiOSG,WheelStyle)
    enum class AxesStyle : std::int8_t { Classic=0, Modern=1 };
				mDeclareNameSpaceEnumUtils(uiOSG,AxesStyle)
    enum class StereoType : std::int8_t { None, RedCyan, QuadBuffer };
				mDeclareNameSpaceEnumUtils(uiOSG,StereoType)

} // namespace OD
