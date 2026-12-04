#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vissurveymod.h"

#include "visaxes.h"
#include "vissurvobj.h"


namespace visSurvey
{

mExpClass(visSurvey) AxisDisplay : public visBase::Axes
				 , public SurveyObject
{ mODTextTranslationClass(AxisDisplay)
public:
				explicit AxisDisplay(const char* backendkey);

				mDefaultFactoryInstantiation1Param( SurveyObject, AxisDisplay, const char*,
				    "AxisDisplay",
				    ::toUiString(sFactoryKeyword()) )

protected:
				~AxisDisplay();
};

} // namespace visSurvey
