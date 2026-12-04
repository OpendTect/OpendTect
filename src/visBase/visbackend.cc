/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbackend.h"

#include "bufstringset.h"
#include "filepath.h"
#include "oddirs.h"
#include "plugins.h"
#include "sharedlibs.h"
#include "stringview.h"


const char* visBase::sKeyOSGBackend()		{ return "OSG"; }
const char* visBase::sKeyVSGBackend()		{ return "VSG"; }

namespace visBase
{

static BufferString& defaultKey()
{
    static BufferString key( sKeyOSGBackend() );
    return key;
}

static BufferStringSet& knownBackends()
{
    static BufferStringSet keys;
    return keys;
}

} // namespace visBase


const char* visBase::defaultBackendKey()
{
    return defaultKey().buf();
}


void visBase::setDefaultBackendKey( const char* key )
{
    if ( !StringView(key).isEmpty() )
	defaultKey().set( key );
}


const char* visBase::backendKeyOrDefault( const char* key )
{
    return StringView(key).isEmpty() ? defaultBackendKey() : key;
}


bool visBase::isOSGBackend( const char* key )
{
    return StringView(backendKeyOrDefault(key)) == sKeyOSGBackend();
}


bool visBase::isVSGBackend( const char* key )
{
    return StringView(backendKeyOrDefault(key)) == sKeyVSGBackend();
}


void visBase::registerBackend( const char* key )
{
    if ( StringView(key).isEmpty() )
	return;

    knownBackends().addIfNew( key );
}


bool visBase::hasBackend( const char* key )
{
    return StringView(key).isEmpty() ? false : knownBackends().isPresent( key );
}


bool visBase::loadPresentPlugin( const char* modnm )
{
    if ( StringView(modnm).isEmpty() )
	return false;

    BufferString libnm;
    libnm.setMinBufSize( 32 );
    SharedLibAccess::getLibName( modnm, libnm.getCStr(), libnm.bufSize() );
    const FilePath libfp( GetLibPlfDir(), libnm );
    if ( !libfp.exists() )
	return false;

    return PIM().load( libfp.fullPath(), PluginManager::Data::AppDir,
		       PI_AUTO_INIT_EARLY );
}
