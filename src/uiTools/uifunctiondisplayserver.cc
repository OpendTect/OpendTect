/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uifunctiondisplayserver.h"

#include "uidirectionalplot.h"
#include "uifunctiondisplay.h"
#include "uihistogramdisplay.h"
#include "uipolardiagram.h"
#include "uiwindowfuncseldlg.h"
#include "uimsg.h"


mExternCPP(uiTools) uiFunctionDisplayServer&
GetFunctionDisplayServer( bool set, uiFunctionDisplayServer* fds )
{
    static PtrMan<uiFunctionDisplayServer> funcdispsvr_ =
						new uiODFunctionDisplayServer;
    if ( set && fds )
	funcdispsvr_ = fds;
    else if ( set && !fds && !funcdispsvr_->isBasic() )
	funcdispsvr_ = new uiODFunctionDisplayServer;

    return *funcdispsvr_.ptr();
}


uiFunctionDisplayServer::uiFunctionDisplayServer()
{}


uiFunctionDisplayServer::~uiFunctionDisplayServer()
{}


uiPolarDiagramBase* uiFunctionDisplayServer::createPolarDiagram( uiParent* p )
{
    return new uiPolarDiagram( p );
}


uiDirectionalPlotBase* uiFunctionDisplayServer::createDirectionalPlot(
			uiParent* p, const uiDirectionalPlotBase::Setup& su )
{
    return new uiDirectionalPlot( p, su );
}


uiHistogramDisplayBase* uiFunctionDisplayServer::createHistogramDisplay(
			uiParent* p, const uiFuncDispBase::Setup& su,
			bool withheader )
{
    return new uiHistogramDisplay( p, su, withheader );
}


uiODFunctionDisplayServer::uiODFunctionDisplayServer()
    : uiFunctionDisplayServer()
{}


uiODFunctionDisplayServer::~uiODFunctionDisplayServer()
{}


uiFuncDispBase* uiODFunctionDisplayServer::createFunctionDisplay( uiParent* p,
					     const uiFuncDispBase::Setup& su )
{
    return new uiFunctionDisplay( p, su );
}


uiFuncDrawerBase* uiODFunctionDisplayServer::createFunctionDrawer( uiParent* p,
					     const uiFuncDrawerBase::Setup& su )
{
    return new uiFunctionDrawer( p, su );
}


uiMultiFuncDispBase* uiODFunctionDisplayServer::createMultiFunctionDisplay(
			uiParent* p, const uiMultiFuncDispBase::Setup& su )
{
    return nullptr;
}
