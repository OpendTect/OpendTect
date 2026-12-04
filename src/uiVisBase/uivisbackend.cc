/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivisbackend.h"

#include "bufstringset.h"
#include "iopar.h"
#include "keystrs.h"
#include "stringview.h"
#include "uivisbaseutil.h"
#include "visbackend.h"


namespace
{

using TimerFn = void (*)(const NotifierAccess&,const NotifierAccess&);

bool (*useqopenglfn_)() = nullptr;
TimerFn osgtimeoutfn_ = nullptr;

struct ViewerEntry
{
    BufferString			key_;
    uiVisBase::ViewerCreator		creator_ = nullptr;
};

ObjectSet<ViewerEntry>& viewerEntries()
{
    static ObjectSet<ViewerEntry> entries;
    return entries;
}

uiVisBase::PrintSceneFn printscenefn_ = nullptr;
uiVisBase::GLInfoFn glinfofn_ = nullptr;
uiVisBase::GrabImageFn grabimagefn_ = nullptr;

} // namespace


bool OD::useQOpenGL()
{
    return useqopenglfn_ ? useqopenglfn_() : false;
}


void OD::setUseQOpenGLFn( bool (*fn)() )
{
    useqopenglfn_ = fn;
}


void OD::setOSGTimerCallbacks( const NotifierAccess& start,
			       const NotifierAccess& stop )
{
    if ( osgtimeoutfn_ )
	osgtimeoutfn_( start, stop );
}


void OD::setOSGTimerCallbacksFn( TimerFn fn )
{
    osgtimeoutfn_ = fn;
}


mDefineNameSpaceEnumUtils(OD,StereoType,"StereoType")
{ sKey::None().str(), "RedCyan", "QuadBuffer", nullptr };

mDefineNameSpaceEnumUtils(OD,WheelMode,"WheelMode")
{ "Never", "Always", "On Hover", nullptr };


namespace uiVisBase
{

void registerViewerCreator( const char* backendkey, ViewerCreator creator )
{
    if ( !backendkey || !*backendkey || !creator )
	return;

    ObjectSet<ViewerEntry>& entries = viewerEntries();
    for ( int idx=0; idx<entries.size(); idx++ )
    {
	if ( entries[idx]->key_ == backendkey )
	{
	    entries[idx]->creator_ = creator;
	    return;
	}
    }

    auto* entry = new ViewerEntry;
    entry->key_.set( backendkey );
    entry->creator_ = creator;
    entries += entry;
}


bool hasViewer( const char* backendkey )
{
    const char* key = visBase::backendKeyOrDefault( backendkey );
    const ObjectSet<ViewerEntry>& entries = viewerEntries();
    for ( int idx=0; idx<entries.size(); idx++ )
    {
	if ( entries[idx]->key_ == key )
	    return true;
    }

    return false;
}


ui3DViewerBase* createViewer( uiParent* parent, const char* backendkey,
			      const char* nm )
{
    const char* key = visBase::backendKeyOrDefault( backendkey );
    const ObjectSet<ViewerEntry>& entries = viewerEntries();
    for ( int idx=0; idx<entries.size(); idx++ )
    {
	if ( entries[idx]->key_ == key )
	    return entries[idx]->creator_( parent, nm );
    }

    return nullptr;
}


void registerPrintSceneDlg( PrintSceneFn fn )
{
    printscenefn_ = fn;
}


void showPrintSceneDlg( uiParent* parent, ObjectSet<ui3DViewerBase>& viewers )
{
    if ( printscenefn_ )
	printscenefn_( parent, viewers );
}


void registerGLInfo( GLInfoFn fn )
{
    glinfofn_ = fn;
}


void showGLInfo( bool addwarnings, IOPar* graphicspar,
		 const char* dontshowagainkey )
{
    if ( glinfofn_ )
	glinfofn_( addwarnings, graphicspar, dontshowagainkey );
}


void registerGrabImage( GrabImageFn fn )
{
    grabimagefn_ = fn;
}


bool grabViewerImage( ui3DViewerBase& viewer, const char* fnm )
{
    return grabimagefn_ ? grabimagefn_( viewer, fnm ) : false;
}

} // namespace uiVisBase
