/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiwindowfuncseldlg.h"
#include "uiaxishandler.h"
#include "uifuncdispbase.h"
#include "uigeninput.h"
#include "uigraphicsview.h"
#include "uigraphicsscene.h"
#include "uigraphicsitemimpl.h"
#include "uilistbox.h"
#include "uiworld2ui.h"

#include "arrayndimpl.h"
#include "arrayndalgo.h"
#include "randcolor.h"
#include "scaler.h"
#include "windowfunction.h"


#define mTransHeight	250
#define mTransWidth	500

uiFuncDrawerBase::uiFuncDrawerBase( const Setup& su )
    : setup_(su)
    , funcrg_(su.funcrg_)
{
}


uiFuncDrawerBase::~uiFuncDrawerBase()
{
    clearFunctions();

}


void uiFuncDrawerBase::clearFunction( int idx )
{
    delete functions_.removeSingle(idx);
}


uiFuncDrawerBase::DrawFunction* uiFuncDrawerBase::getFunction( int idx )
{
    return functions_.validIdx(idx) ? functions_.get( idx ) : nullptr;
}


bool uiFuncDrawerBase::hasFill( const DrawFunction& func ) const
{
    return func.highlight_ || fillall_;
}


OD::Color uiFuncDrawerBase::fillColor( const DrawFunction& func ) const
{
    if ( func.highlight_ )
	return uiFuncDispBase::zeroFillColor( func.color_ );

    int nrfilled = 0;
    for ( const int idx : selitemsidx_ )
    {
	if ( functions_.validIdx(idx) && !functions_.get(idx)->highlight_ )
	    nrfilled++;
    }

    return uiFuncDispBase::zeroFillColor( func.color_, nrfilled );
}
