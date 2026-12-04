#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivisbasemod.h"

#include "enums.h"

class NotifierAccess;

namespace OD
{

mGlobal(uiVisBase) bool useQOpenGL();
mGlobal(uiVisBase) void setUseQOpenGLFn(bool(*)());

mGlobal(uiVisBase) void setOSGTimerCallbacks(const NotifierAccess&,
					     const NotifierAccess&);
mGlobal(uiVisBase) void setOSGTimerCallbacksFn(void(*)(const NotifierAccess&,
						       const NotifierAccess&));

enum class WheelMode : std::int8_t { Never=0, Always=1, OnHover=2 };
			mDeclareNameSpaceEnumUtils(uiVisBase,WheelMode)
enum class StereoType : std::int8_t { None, RedCyan, QuadBuffer };
			mDeclareNameSpaceEnumUtils(uiVisBase,StereoType)

} // namespace OD
