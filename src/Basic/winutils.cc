/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "winutils.h"

#include "bufstring.h"
#include "envvars.h"
#include "filepath.h"
#include "genc.h"
#include "perthreadrepos.h"

#include <QSettings>

#ifdef __win__
#include "dirlist.h"
#include "file.h"
#include "oscommand.h"
#include "ptrman.h"
#include "separstr.h"

# include <iostream>
# include <streambuf>
# include <string>
# include <unordered_map>
# include <unordered_set>
# include <windows.h>
# include <aclapi.h>
# include <lm.h>
# include <winnetwk.h>
# include <lmcons.h>
# include <process.h>
# include <regstr.h>
# include <shlobj_core.h>
# include <shlwapi.h>
# include "Knownfolders.h"
# include <winreg.h>
# define SECURITY_WIN32
# include <security.h>
# include <tchar.h>
# ifdef __msvc__
#  pragma comment(lib, "mpr.lib")
#  pragma comment(lib, "netapi32.lib")
#  pragma comment(lib, "secur32.lib")
# endif

#endif



void DisableAutoSleep()
{
#ifdef __win__
    /* Prevents the machine from sleeping
	https://msdn.microsoft.com/en-us/library/windows/desktop/
		aa373208(v=vs.85).aspx */
    SetThreadExecutionState( ES_CONTINUOUS | ES_SYSTEM_REQUIRED );
#else
   //TODO
#endif
}

void EnableAutoSleep()
{
#ifdef __win__
   SetThreadExecutionState( ES_CONTINUOUS );
#else
   //TODO
#endif
}


const char* getCleanUnixPath( const char* path )
{
    const StringView pathstr = path;
    if ( pathstr.isEmpty() )
	return nullptr;

    mDeclStaticString( ret );

    BufferString buf = path;
    buf.trimBlanks();
    buf.replace( '\\' , '/' );
    buf.replace( ';', ':' );

    ret = buf;
    return ret.buf();
}


const char* getCleanWinPath( const char* path )
{
    const StringView pathstr = path;
    if ( pathstr.isEmpty() )
	return nullptr;

    mDeclStaticString( ret );
    ret = path;
    ret.replace( ';', ':' );
    ret.trimBlanks();

    if ( FilePath(ret).isURI() )
	return ret;

    ret.replace( '/', '\\' );
    return ret;
}


bool readRegKeyVal( const char* ky, const char* varnm, BufferString& val )
{
    const QSettings regkey( ky, QSettings::NativeFormat );
    const QVariant qvar = regkey.value( varnm );
    if ( qvar.isNull() )
	return false;

    val = qvar.toString();
    return !val.isEmpty();
}


bool setRegKeyVal( const char* ky, const char* varnm, const char *val )
{
    QSettings regkey( ky, QSettings::NativeFormat );
    regkey.setValue( varnm, val );
    regkey.sync();
    const bool ret = regkey.status() == QSettings::NoError;
    return ret;
}

bool removeRegKey( const char* ky )
{
    QSettings regkey( ky, QSettings::NativeFormat );
    regkey.clear();
    regkey.sync();
    return regkey.status() == QSettings::NoError;
}


bool removeRegKeyVal( const char* ky, const char* varnm )
{
    QSettings regkey( ky, QSettings::NativeFormat );
    regkey.remove( varnm );
    regkey.sync();
    return regkey.status() == QSettings::NoError;
}


#ifdef __win__

const char* GetKnownFolderLocation( REFKNOWNFOLDERID rfid )
{
    PWSTR path = NULL;
    HRESULT hr = SHGetKnownFolderPath( rfid, 0, NULL, &path );
    if ( !SUCCEEDED(hr) )
    {
	CoTaskMemFree( path );
	return nullptr;
    }

    mDeclStaticString( ret );
    WinUtils::copyWString( path, ret );
    CoTaskMemFree( path );

    return ret.buf();
}


const char* GetSpecialFolderLocation( int nFolder )
{
    LPITEMIDLIST pidl;
    HRESULT hr = SHGetSpecialFolderLocation( NULL, nFolder, &pidl );
    if ( !SUCCEEDED(hr) )
	return nullptr;

    TCHAR szPath[_MAX_PATH];
    if ( !SHGetPathFromIDList(pidl,szPath) )
	return nullptr;

    mDeclStaticString( ret );
    WinUtils::copyWString( szPath, ret );
    return ret;
}


bool winCopy( const char* from, const char* to, bool isfile, bool ismove )
{
    if ( isfile && File::getFileSize(from) < (od_int64) mDef1MB )
    {
	OS::MachineCommand mc( "copy", "/Y", from, to );
	return mc.execute();
    }

    SHFILEOPSTRUCT fileop;
    BufferString frm( from );
    if ( !isfile )
	frm += "\\*";

    LPCTSTR tfrm = nullptr;
    LPCTSTR tto = nullptr;
#ifdef UNICODE
    const std::wstring longfrm = FilePath::getWLongPath( frm.buf() );
    const std::wstring longto = FilePath::getWLongPath( to );
    tfrm = longfrm.c_str();
    tto = longto.c_str();
#else
    const BufferString longfrm = FilePath::getLongPath( frm.buf() );
    const BufferString longto = FilePath::getLongPath( to );
    tfrm = longfrm.buf();
    tto = longto.buf();
#endif

    ZeroMemory( &fileop, sizeof(fileop) );
    fileop.hwnd = NULL; fileop.wFunc = ismove ? FO_MOVE : FO_COPY;
    fileop.pFrom = tfrm;
    fileop.pTo = tto;
    fileop.fFlags = ( isfile ? FOF_FILESONLY : FOF_MULTIDESTFILES )
			       | FOF_NOCONFIRMMKDIR | FOF_NOCONFIRMATION;
			     //  | FOF_SILENT;

    int res = SHFileOperation( &fileop );
    return !res;
}


bool winRemoveDir( const char* dirnm )
{
    SHFILEOPSTRUCT fileop;
    const BufferString frm( dirnm );
    LPCTSTR tfrm = nullptr;
#ifdef UNICODE
    const std::wstring longfrm = FilePath::getWLongPath( frm.buf() );
    tfrm = longfrm.c_str();
#else
    const BufferString longfrm = FilePath::getLongPath( frm.buf() );
    tfrm = longfrm.buf();
#endif
    ZeroMemory( &fileop, sizeof(fileop) );
    fileop.hwnd = NULL;
    fileop.wFunc = FO_DELETE;
    fileop.pFrom = tfrm;
    fileop.fFlags = FOF_MULTIDESTFILES | FOF_NOCONFIRMATION | FOF_SILENT;
    int res = SHFileOperation( &fileop );
    return !res;
}


namespace WinUtils {

bool isFileInUse( const char* fnm )
{
    if ( StringView(fnm).isEmpty() )
	return false;

    const DWORD flags = File::isDirectory(fnm) ? FILE_FLAG_BACKUP_SEMANTICS
					       : FILE_ATTRIBUTE_NORMAL;
    LPCTSTR tfnm = nullptr;
#ifdef UNICODE
    const std::wstring longfnm = FilePath::getWLongPath( fnm );
    tfnm = longfnm.c_str();
#else
    const BufferString longfnm = FilePath::getLongPath( fnm );
    tfnm = longfnm.buf();
#endif
    HANDLE handle = CreateFile( tfnm, GENERIC_READ, 0, nullptr, OPEN_EXISTING,
				flags, nullptr );
    if ( handle == INVALID_HANDLE_VALUE )
    {
	const DWORD err = GetLastError();
	CloseHandle( handle );
	return err == ERROR_SHARING_VIOLATION || err == ERROR_LOCK_VIOLATION;
    }

    CloseHandle( handle );
    return false;
}


bool getFileSystemInfo( const char* path, BufferString& volname,
			BufferString& fstype )
{
    // Prefer this over QStorageInfo for UNC, where Qt reports an invalid volume
    // Samba/SMB advertise fstype "NTFS" for Windows compatibility; treat remote
    // volumes as SMB instead of trusting that string.
    volname.setEmpty();
    fstype.setEmpty();
    if ( StringView(path).isEmpty() )
	return false;

    LPCTSTR tpath = nullptr;
#ifdef UNICODE
    const std::wstring longpath = FilePath::getWLongPath( path );
    tpath = longpath.c_str();
#else
    const BufferString longpath = FilePath::getLongPath( path );
    tpath = longpath.str();
#endif

    TCHAR rootpath[MAX_PATH];
    if ( !GetVolumePathName(tpath,rootpath,MAX_PATH) )
	return false;

    const UINT drivetype = GetDriveType( rootpath );
    TCHAR volnm[MAX_PATH+1];
    TCHAR fsname[MAX_PATH+1];
    DWORD serial = 0, maxlen = 0, flags = 0;
    const bool ok = GetVolumeInformation( rootpath, volnm, MAX_PATH, &serial,
					  &maxlen, &flags, fsname, MAX_PATH );
    if ( ok )
	copyWString( volnm, volname );
    else if ( drivetype != DRIVE_REMOTE )
	return false;

    if ( drivetype == DRIVE_REMOTE )
	fstype.set( "SMB" );
    else
	copyWString( fsname, fstype );

    if ( volname.isEmpty() )
	copyWString( rootpath, volname );

    return !fstype.isEmpty();
}


mClass(Basic) SecurityID
{
public:
	    SecurityID( bool ismine )
		: ismine_(ismine)
	    {}
	    ~SecurityID()
	    {
		if ( ismine_ && sid_ )
		    FreeSid( sid_ );
	    }

    bool	isOK() const { return sid_; }

    bool operator==( const SecurityID& oth ) const
    { return EqualSid(sid_, oth.sid_); }
    bool operator!=( const SecurityID& oth ) const
    { return !(*this == oth); }

     PSID	 sid_ = nullptr;

private:
    bool	ismine_;

};

const SecurityID& getAdminSID()
{
    mDefineStaticLocalObject(PtrMan<SecurityID>, ret, = new SecurityID(true) );
    if ( !ret->isOK() )
    {
	PSID sid = NULL;
	SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
	if ( AllocateAndInitializeSid(&ntAuth, 2,
	     SECURITY_BUILTIN_DOMAIN_RID,
	     DOMAIN_ALIAS_RID_ADMINS,
	     0, 0, 0, 0, 0, 0, &sid))
	    ret->sid_ = sid;
    }
    return *ret.ptr();
}

const SecurityID& getTrustedInstallerSID()
{
    mDefineStaticLocalObject(PtrMan<SecurityID>, ret, = new SecurityID(true) );
    if ( !ret->isOK() )
    {
	PSID sid = NULL;
	SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
	if ( AllocateAndInitializeSid(&ntAuth, 6,
	    SECURITY_SERVICE_ID_BASE_RID,
	    SECURITY_TRUSTED_INSTALLER_RID1,
	    SECURITY_TRUSTED_INSTALLER_RID2,
	    SECURITY_TRUSTED_INSTALLER_RID3,
	    SECURITY_TRUSTED_INSTALLER_RID4,
	    SECURITY_TRUSTED_INSTALLER_RID5,
	    0, 0, &sid) )
	    ret->sid_ = sid;
    }
    return *ret.ptr();
}

SecurityID getFileSID( const char* fnm )
{
    // Get the handle of the file object.
    const DWORD dwFlagsAndAttributes = File::isFile(fnm)
	? FILE_ATTRIBUTE_NORMAL
	: (File::isDirectory(fnm) ? FILE_FLAG_BACKUP_SEMANTICS
	    : FILE_ATTRIBUTE_NORMAL);
    LPCTSTR tfnm = nullptr;
#ifdef UNICODE
    const std::wstring longfnm = FilePath::getWLongPath( fnm );
    tfnm = longfnm.c_str();
#else
    const BufferString longfnm = FilePath::getLongPath( fnm );
    tfnm = longfnm.buf();
#endif

    HANDLE hFile = CreateFile(
	tfnm,
	GENERIC_READ,
	FILE_SHARE_READ,
	NULL,
	OPEN_EXISTING,
	dwFlagsAndAttributes,
	NULL);

    SecurityID ret( false );
    if ( hFile == INVALID_HANDLE_VALUE )
	return ret;

    // Get the owner SID of the file.
    PSECURITY_DESCRIPTOR pSD = NULL;
    const DWORD dwRtnCode = GetSecurityInfo(
	hFile,
	SE_FILE_OBJECT,
	OWNER_SECURITY_INFORMATION,
	&ret.sid_,
	NULL,
	NULL,
	NULL,
	&pSD);

    if ( dwRtnCode != ERROR_SUCCESS )
	ret.sid_ = nullptr;

    CloseHandle(hFile);

    return ret;
}


bool pathContainsTrustedInstaller( const char* fnm )
{
    const FilePath fp( fnm );
    for ( int idx=0; idx<fp.nrLevels(); idx++ )
    {
	const BufferString filenm( fp.dirUpTo(idx) );
	if ( belongsToTrusterInstaller(filenm) )
	    return true;
    }

    return false;
}


bool belongsToStdUser( const char* fnm )
{
    const SecurityID retSid = getFileSID( fnm );
    if ( !retSid.isOK() ||
	 !getAdminSID().isOK() ||
	 !getTrustedInstallerSID().isOK() )
	return true;

    return retSid != getAdminSID() &&
	   retSid != getTrustedInstallerSID();
}


bool belongsToAdmin( const char* fnm )
{
    const SecurityID retSid = getFileSID( fnm );
    if ( !retSid.isOK() || !getAdminSID().isOK() )
	return false;

    return retSid == getAdminSID();
}


bool belongsToTrusterInstaller( const char* fnm )
{
    const SecurityID retSid = getFileSID( fnm );
    if ( !retSid.isOK() || !getTrustedInstallerSID().isOK() )
	return false;

    return retSid == getTrustedInstallerSID();
}


void GetUserName( BufferString& name )
{
    mDefineStaticLocalObject( TCHAR, usernm, [UNLEN+1] );
    DWORD len = UNLEN+1;
    ::GetUserName( usernm, &len );
    WinUtils::copyWString( usernm, name );
}


static void accountNameFromSid( PSID sid, BufferString& name,
				LPCTSTR system, bool withdomain )
{
    name.setEmpty();
    if ( !sid )
	return;

    TCHAR account[512];
    TCHAR domain[512];
    DWORD accountsz = 512;
    DWORD domainsz = 512;
    SID_NAME_USE use;
    if ( !LookupAccountSid(system,sid,account,&accountsz,
			   domain,&domainsz,&use) )
	return;

    BufferString accountnm, domainnm;
    copyWString( account, accountnm );
    copyWString( domain, domainnm );
    if ( accountnm.isEmpty() )
	return;

    if ( withdomain && !domainnm.isEmpty() &&
	 !domainnm.isEqual(accountnm.buf(),OD::CaseInsensitive) )
	name.set( domainnm ).add( '\\' ).add( accountnm );
    else
	name = accountnm;
}


static BufferString remoteServerName( const char* fnm )
{
    BufferString server;
    if ( StringView(fnm).isEmpty() )
	return server;

    const FilePath fp( fnm );
    const StringView prefix( fp.prefix() );
    if ( prefix.startsWith("\\\\") )
	server = prefix.buf() + 2;
    else if ( prefix.size() == 1 )
    {
	const char drive = prefix[0];
	if ( (drive<'A' || drive>'Z') && (drive<'a' || drive>'z') )
	    return server;

	TCHAR localnm[3] = { sCast(TCHAR,drive), __TEXT(':'), __TEXT('\0') };
	TCHAR remotenm[1024];
	DWORD remsz = 1024;
	if ( WNetGetConnection(localnm,remotenm,&remsz) != NO_ERROR )
	    return server;

	TCHAR* start = remotenm;
	if ( start[0] == __TEXT('\\') && start[1] == __TEXT('\\') )
	    start += 2;

	TCHAR* end = start;
	while ( *end && *end != __TEXT('\\') && *end != __TEXT('/') )
	    ++end;

	*end = __TEXT('\0');
	copyWString( start, server );
    }

    return server;
}


static bool remoteAccountName( const char* fnm, PSID sid, BufferString& name )
{
    const BufferString server = remoteServerName( fnm );
    if ( server.isEmpty() )
	return false;

#ifdef UNICODE
    const std::wstring wserver = StringView(server.buf()).toStdWString();
    accountNameFromSid( sid, name, wserver.c_str(), true );
#else
    accountNameFromSid( sid, name, server.buf(), true );
#endif
    return !name.isEmpty();
}


bool GetSessionUserNm( PSID sid, BufferString& name )
{
    accountNameFromSid( sid, name, nullptr, false );
    return !name.isEmpty();
}


using DisplayNameMap = std::unordered_map<std::string,std::string>;

static DisplayNameMap& winDisplayNames()
{
    mDefineStaticLocalObject( PtrMan<DisplayNameMap>, names,
			      = new DisplayNameMap )
    return *names.ptr();
}

static Threads::Lock& winDisplayNameLock()
{
    mDefineStaticLocalObject( PtrMan<Threads::Lock>, lock,
			      = new Threads::Lock(false) )
    return *lock.ptr();
}

static bool cachedDisplayName( const char* account, BufferString& name )
{
    if ( StringView(account).isEmpty() )
	return false;

    Threads::Locker lock( winDisplayNameLock() );
    const auto it = winDisplayNames().find( account );
    if ( it == winDisplayNames().end() )
	return false;

    name = it->second.c_str();
    return !name.isEmpty();
}

static void storeDisplayName( const char* account, const char* display )
{
    if ( StringView(account).isEmpty() || StringView(display).isEmpty() )
	return;

    Threads::Locker lock( winDisplayNameLock() );
    winDisplayNames()[account] = display;
}


using DisplayNameMissSet = std::unordered_set<std::string>;

static DisplayNameMissSet& winDisplayNameMisses()
{
    mDefineStaticLocalObject( PtrMan<DisplayNameMissSet>, misses,
			      = new DisplayNameMissSet )
    return *misses.ptr();
}

static bool cachedDisplayNameMiss( const char* account )
{
    if ( StringView(account).isEmpty() )
	return false;

    Threads::Locker lock( winDisplayNameLock() );
    return winDisplayNameMisses().find(account) != winDisplayNameMisses().end();
}

static void storeDisplayNameMiss( const char* account )
{
    if ( StringView(account).isEmpty() )
	return;

    Threads::Locker lock( winDisplayNameLock() );
    winDisplayNameMisses().insert( account );
}


using DomainDownSet = std::unordered_set<std::string>;

static DomainDownSet& winDownUserInfoDomains()
{
    mDefineStaticLocalObject( PtrMan<DomainDownSet>, domains,
			      = new DomainDownSet )
    return *domains.ptr();
}

static bool domainUserInfoDown( const char* domain )
{
    if ( StringView(domain).isEmpty() )
	return false;

    Threads::Locker lock( winDisplayNameLock() );
    return winDownUserInfoDomains().find(domain) !=
	   winDownUserInfoDomains().end();
}

static void markDomainUserInfoDown( const char* domain )
{
    if ( StringView(domain).isEmpty() )
	return;

    Threads::Locker lock( winDisplayNameLock() );
    winDownUserInfoDomains().insert( domain );
}


bool GetDisplayName( PSID sid, BufferString& name )
{
#ifdef UNICODE
    TCHAR account[512];
    TCHAR domain[512];
    DWORD accountsz = 512;
    DWORD domainsz = 512;
    SID_NAME_USE use;
    if ( !sid || !LookupAccountSid(nullptr,sid,account,&accountsz,
				   domain,&domainsz,&use) ||
	 use != SidTypeUser )
	return false;

    BufferString accountnm;
    BufferString domainnm;
    WinUtils::copyWString( account, accountnm );
    WinUtils::copyWString( domain, domainnm );
    if ( cachedDisplayName(accountnm.buf(),name) )
	return true;

    if ( cachedDisplayNameMiss(accountnm.buf()) )
	return false;

    LPUSER_INFO_10 info = nullptr;
    NET_API_STATUS status = NetUserGetInfo( nullptr, account, 10,
					    (LPBYTE*)&info );
    if ( status != NERR_Success && !domainnm.isEmpty() &&
	 !domainUserInfoDown(domainnm.buf()) )
    {
	info = nullptr;
	status = NetUserGetInfo( domain, account, 10, (LPBYTE*)&info );
	if ( status == RPC_S_SERVER_UNAVAILABLE )
	    markDomainUserInfoDown( domainnm.buf() );
    }

    if ( status == NERR_Success && info )
    {
	if ( info->usri10_full_name && info->usri10_full_name[0] != L'\0' )
	    WinUtils::copyWString( info->usri10_full_name, name );

	NetApiBufferFree( info );
	if ( !name.isEmpty() )
	{
	    storeDisplayName( accountnm.buf(), name.buf() );
	    return true;
	}
    }

    if ( domainnm.isEmpty() || domainUserInfoDown(domainnm.buf()) )
    {
	storeDisplayNameMiss( accountnm.buf() );
	return false;
    }

    TCHAR sam[1025];
    if ( _tcscpy_s(sam,1025,domain) || _tcscat_s(sam,1025,__TEXT("\\")) ||
	 _tcscat_s(sam,1025,account) )
    {
	storeDisplayNameMiss( accountnm.buf() );
	return false;
    }

    TCHAR display[512];
    ULONG displaysz = 512;
    if ( !TranslateName(sam,NameSamCompatible,NameDisplay,
			display,&displaysz) )
    {
	storeDisplayNameMiss( accountnm.buf() );
	return false;
    }

    WinUtils::copyWString( display, name );
    if ( name.isEmpty() )
	storeDisplayNameMiss( accountnm.buf() );
    else
	storeDisplayName( accountnm.buf(), name.buf() );

    return !name.isEmpty();
#else
    return false;
#endif
}


bool GetUserName( const char* fnm, BufferString& owner, BufferString* group,
		  bool resolve )
{
    LPCTSTR tfnm = nullptr;
#ifdef UNICODE
    const std::wstring longfnm = FilePath::getWLongPath( fnm );
    tfnm = longfnm.c_str();
#else
    const BufferString longfnm = FilePath::getLongPath( fnm );
    tfnm = longfnm.str();
#endif
    PSID ownersid = nullptr;
    PSID groupsid = nullptr;
    PSECURITY_DESCRIPTOR sd = nullptr;
    const DWORD rc = GetNamedSecurityInfo( tfnm, SE_FILE_OBJECT,
		OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION,
		&ownersid, &groupsid, nullptr, nullptr, &sd );
    const bool res = rc == ERROR_SUCCESS;
    if ( res )
    {
	const bool needowner = owner.isEmpty();
	const bool needgroup = group && group->isEmpty();
	if ( needowner )
	    GetSessionUserNm( ownersid, owner );

	if ( needgroup )
	    GetSessionUserNm( groupsid, *group );

	// Samba and other file servers own the account domain. The SID is
	// readable here, but only that server can turn it into a name.
	if ( (needowner && owner.isEmpty()) ||
	     (needgroup && group->isEmpty()) )
	{
	    if ( needowner && owner.isEmpty() )
		remoteAccountName( fnm, ownersid, owner );

	    if ( needgroup && group->isEmpty() )
		remoteAccountName( fnm, groupsid, *group );
	}

	BufferString display;
	if ( resolve && GetDisplayName(ownersid,display) )
	    owner = display;
    }

    if ( sd )
	LocalFree( sd );

    return res;
}


bool resolveSessionUserNm( const char* usernm, BufferString& name )
{
    name.setEmpty();
    if ( StringView(usernm).isEmpty() )
	return false;

    if ( cachedDisplayName(usernm,name) )
	return true;

    BYTE sidbuf[SECURITY_MAX_SID_SIZE];
    DWORD sidsz = SECURITY_MAX_SID_SIZE;
    LPCTSTR user = nullptr;
#ifdef UNICODE
    const std::wstring wuser = StringView(usernm).toStdWString();
    user = wuser.c_str();
#else
    user = usernm;
#endif
    TCHAR domain[512];
    DWORD domainsz = 512;
    SID_NAME_USE use;
    const BOOL found = LookupAccountName( nullptr, user, sidbuf,
			&sidsz, domain, &domainsz, &use );
    if ( !found || use != SidTypeUser )
	return false;

    const PSID sid = sCast(PSID,sidbuf);
    if ( !GetDisplayName(sid,name) && !GetSessionUserNm(sid,name) )
	return false;

    if ( name.isEmpty() )
	return false;

    storeDisplayName( usernm, name.buf() );
    return true;
}


bool serviceIsRunning( const char* nm )
{
    return getServiceStatus(nm) == SERVICE_RUNNING;
}


int getServiceStatus( const char* nm )
{
    SC_HANDLE theService, scm;
    SERVICE_STATUS_PROCESS ssStatus;
    DWORD dwBytesNeeded;

    scm = OpenSCManager( nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE );
    if (!scm )
	return 0;

    LPCTSTR tnm = nullptr;
#ifdef UNICODE
    const std::wstring wnm = StringView(nm).toStdWString();
    tnm = wnm.c_str();
#else
    tnm = nm;
#endif
    theService = OpenService( scm, tnm, SERVICE_QUERY_STATUS );
    if ( !theService )
    {
	CloseServiceHandle(scm);
        return 0;
    }

    auto result = QueryServiceStatusEx(theService, SC_STATUS_PROCESS_INFO,
        reinterpret_cast<LPBYTE>(&ssStatus), sizeof(SERVICE_STATUS_PROCESS),
        &dwBytesNeeded);

    CloseServiceHandle(theService);
    CloseServiceHandle(scm);

    return result == 0 ? 0 : ssStatus.dwCurrentState;
}


void TimespecToFileTime( const std::timespec& t, FILETIME& pft )
{
    ULARGE_INTEGER ull;
    ull.QuadPart = Time::getNTFSFromPosix( t );
    pft.dwLowDateTime = ull.LowPart;
    pft.dwHighDateTime = ull.HighPart;
}


void FileTimeToTimet( const FILETIME& ft, std::timespec& t )
{
    ULARGE_INTEGER ull;
    ull.LowPart = ft.dwLowDateTime;
    ull.HighPart = ft.dwHighDateTime;
    t = Time::getPosixFromNTFS( ull.QuadPart );
}


bool FormatDateTime( od_int64 unixms, BufferString& res )
{
    res.setEmpty();
    if ( mIsUdf(unixms) )
	return false;

    FILETIME ft;
    TimespecToFileTime( Time::fromMSecs(unixms), ft );

    TCHAR buf[128];
    DWORD flags = FDTF_DEFAULT;
    if ( SHFormatDateTime(&ft,&flags,buf,128) < 1 )
	return false;

    copyWString( buf, res );
    return !res.isEmpty();
}


void copyWString( LPCTSTR wstrptr, BufferString& str )
{
#ifdef UNICODE
    const std::wstring wstr( wstrptr ? wstrptr : L"" );
    str.setEmpty().add( wstr );
#else
    str.set( wstrptr );
#endif
}


bool writeUtf8ToStdConsole( const char* txt, std::ostream& strm )
{
    if ( StringView(txt).isEmpty() )
	return false;

    HANDLE handle = nullptr;
    if ( &strm == &std::cout )
	handle = GetStdHandle( STD_OUTPUT_HANDLE );
    else if ( &strm == &std::cerr )
	handle = GetStdHandle( STD_ERROR_HANDLE );
    else
	return false;

    DWORD consolemode = 0;
    if ( !handle || handle == INVALID_HANDLE_VALUE ||
	 !GetConsoleMode(handle,&consolemode) )
	return false;

    const int nbytes = sCast(int,strlen(txt));
    if ( nbytes <= 0 )
	return false;

    const int wlen = MultiByteToWideChar( CP_UTF8, 0, txt, nbytes,
					       nullptr, 0 );
    if ( wlen <= 0 )
	return false;

    std::wstring wide( sCast(size_t,wlen), L'\0' );
    MultiByteToWideChar( CP_UTF8, 0, txt, nbytes, wide.data(), wlen );

    std::wstring out;
    out.reserve( wide.size() + 4 );
    for ( int idx=0; idx<wlen; idx++ )
    {
	const wchar_t wch = wide[sCast(size_t,idx)];
	if ( wch == L'\n' && (out.empty() || out.back() != L'\r') )
	    out.push_back( L'\r' );

	out.push_back( wch );
    }

    // Drop any bytes still sitting in the C++ buffer so they stay in order.
    strm.flush();

    const wchar_t* ptr = out.data();
    int left = sCast(int,out.size());
    bool anywritten = false;
    while ( left > 0 )
    {
	const DWORD chunk = left > 30000 ? 30000 : sCast(DWORD,left);
	DWORD written = 0;
	if ( !WriteConsoleW(handle,ptr,chunk,&written,nullptr) ||
	     written == 0 )
	    return anywritten;

	anywritten = true;
	ptr += written;
	left -= sCast(int,written);
    }

    return true;
}


class Utf8ConsoleInBuf : public std::streambuf
{
public:

Utf8ConsoleInBuf( HANDLE handle )
    : handle_(handle)
{}

protected:

int_type underflow() override
{
    if ( gptr() < egptr() )
	return traits_type::to_int_type( *gptr() );

    while ( !ateof_ )
    {
	wchar_t wbuf[1024];
	DWORD nread = 0;
	if ( !ReadConsoleW(handle_,wbuf,1024,&nread,nullptr) || nread == 0 )
	    break;

	DWORD nuse = nread;
	for ( DWORD idx=0; idx<nread; idx++ )
	{
	    if ( wbuf[idx] == L'\x1a' )
	    {
		nuse = idx;
		ateof_ = true;
		break;
	    }
	}

	std::wstring chars;
	if ( heldcr_ )
	{
	    heldcr_ = false;
	    if ( nuse == 0 || wbuf[0] != L'\n' )
		chars.push_back( L'\r' );
	}

	for ( DWORD idx=0; idx<nuse; idx++ )
	{
	    if ( wbuf[idx] == L'\r' && idx + 1 == nuse )
	    {
		heldcr_ = true;
		break;
	    }

	    if ( wbuf[idx] == L'\r' && wbuf[idx+1] == L'\n' )
		continue;

	    chars.push_back( wbuf[idx] );
	}

	if ( chars.empty() )
	    continue;

	if ( !storeUtf8(chars) )
	    return traits_type::eof();

	return traits_type::to_int_type( *gptr() );
    }

    ateof_ = true;
    if ( !flushHeldCR() )
	return traits_type::eof();

    return traits_type::to_int_type( *gptr() );
}

private:

bool flushHeldCR()
{
    if ( !heldcr_ )
	return false;

    heldcr_ = false;
    const std::wstring cr( 1, L'\r' );
    return storeUtf8( cr );
}

bool storeUtf8( const std::wstring& chars )
{
    const int wlen = sCast(int,chars.size());
    const int nbytes = WideCharToMultiByte( CP_UTF8, 0, chars.data(), wlen,
					     nullptr, 0, nullptr, nullptr );
    if ( nbytes <= 0 )
	return false;

    utf8_.resize( sCast(size_t,nbytes) );
    WideCharToMultiByte( CP_UTF8, 0, chars.data(), wlen,
			  utf8_.data(), nbytes, nullptr, nullptr );
    char* data = utf8_.data();
    setg( data, data, data + nbytes );
    return true;
}

    HANDLE		handle_;
    std::string		utf8_;
    bool		heldcr_ = false;
    bool		ateof_	= false;

};


void useUtf8StdConsoleInput()
{
    static bool tried = false;
    if ( tried )
	return;

    tried = true;
    HANDLE handle = GetStdHandle( STD_INPUT_HANDLE );
    DWORD consolemode = 0;
    if ( !handle || handle == INVALID_HANDLE_VALUE ||
	 !GetConsoleMode(handle,&consolemode) )
	return;

    std::cin.rdbuf( new Utf8ConsoleInBuf(handle) );
}


bool NTUserBelongsToAdminGrp()
{
    mDefineStaticLocalObject(int, res, = -2);
    //-2: not tested, -1: cannot determine
    if ( res > -2 )
	return res == 1;

    if ( IsUserAnAdmin() )
    {
	res = 1;
	return true;
    }

    byte rawGroupList[4096];
    TOKEN_GROUPS& groupList = *((TOKEN_GROUPS*)rawGroupList);
    HANDLE hTok;
    if ( !OpenThreadToken(GetCurrentThread(),TOKEN_QUERY,false,&hTok) )
    {
	if ( !OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&hTok) )
	{
	    res = -1;
	    return false;
	}
    }

    // normally, I should get the size of the group list first, but ...
    DWORD lstsz = sizeof rawGroupList;
    if ( !GetTokenInformation(hTok,TokenGroups,&groupList,lstsz,&lstsz) )
    {
	res = -1;
	return false;
    }

    if ( !getAdminSID().isOK() )
    {
	res = -1;
	return false;
    }

    // now, loop through groups in token and compare
    res = 0;
    for ( od_uint32 idx=0; idx<groupList.GroupCount; idx++)
    {
	if ( EqualSid(getAdminSID().sid_,groupList.Groups[idx].Sid) )
	{
	    res = 1;
	    break;
	}
    }

    CloseHandle( hTok );
    return res == 1;
}


bool IsUserAnAdmin()
{
    mDefineStaticLocalObject(bool, isadmin, = ::IsUserAnAdmin() );
    return isadmin;
}

static bool isWindows11()
{
    if ( IsWindowsServer() )
	return false;

    static int res = -1;
    if ( res < 0 )
    {
	const StringView buildnrstr( getWinBuildNumber() );
	if ( buildnrstr.isNumber(true) )
	{
	    const int buildnr = buildnrstr.toInt();
	    res = buildnr >= 22000 ? 1 : 0;
	    // Will break down unless we known the upper limit as well (30000?)
	}
	else
	{
	    res = buildnrstr.contains( "Unknown" ) ? 0
		: ((buildnrstr.startsWith("22") ||
		    buildnrstr.startsWith("26") ||
		    buildnrstr.startsWith("28")) ? 1 : 0);
	}
    }

    return res == 1;
}

} // namespace WinUtils

#define HKLMCV \
    "HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"


const char* getWinVersion()
{
    mDeclStaticString( ret );
    if ( ret.isEmpty() )
    {
	if ( WinUtils::isWindows11() )
	    ret = 11;
	else
	{
	    if ( !readRegKeyVal(HKLMCV,"CurrentMajorVersionNumber",ret) )
	    {
		if ( readRegKeyVal(HKLMCV,"CurrentVersion",ret) )
		{
		    const SeparString ss( ret.buf(), '.' );
		    if ( ss.size() > 0 )
			ret = ss[0];
		}

		if ( ret.isEmpty() )
		    ret.set( "Unknown major version" );
	    }
	}
    }

    return ret.buf();
}


const char* getWinMinorVersion()
{
    mDeclStaticString( ret );
    if ( ret.isEmpty() )
    {
	if ( !readRegKeyVal(HKLMCV,"CurrentMinorVersionNumber",ret) )
	{
	    if ( readRegKeyVal(HKLMCV,"CurrentVersion",ret) )
	    {
		const SeparString ss( ret.buf(), '.' );
		if ( ss.size() > 1 )
		    ret = ss[1];
	    }

	    if ( ret.isEmpty() )
		ret.set( "Unknown minor version" );
	}
    }

    return ret.buf();
}


const char* getWinBuildNumber()
{
    mDeclStaticString( ret );
    if ( ret.isEmpty() )
    {
	if ( !readRegKeyVal(HKLMCV,"CurrentBuildNumber",ret) )
	    ret.set( "Unknown build number" );
    }

    return ret.buf();
}

const char* getFullWinVersion()
{
    mDeclStaticString( ret );
    if ( ret.isEmpty() )
    {
	const BufferString winverstr( getWinVersion() );
	const BufferString winminverstr( getWinMinorVersion() );
	if ( winverstr.contains("Unknown") && winminverstr.contains("Unknown"))
	{
	    ret.add( getWinProductName() );
	}
	else
	{
	    ret.add( getWinVersion() ).add( "." )
	       .add( getWinMinorVersion() );
	}
    }

    return ret.buf();

}


const char* getWinDisplayName()
{
    mDeclStaticString( ret );
    if ( ret.isEmpty() )
    {
	if ( !readRegKeyVal(HKLMCV,"DisplayVersion",ret ) )
	    ret.set( "Unknown display name" );
    }

    return ret.buf();
}


const char* getWinEdition()
{
    mDeclStaticString( ret );
    if ( ret.isEmpty() )
    {
	if ( !readRegKeyVal(HKLMCV,"EditionID",ret) )
	    ret.set( "Unknown edition" );
    }

    return ret;
}


const char* getWinProductName()
{
    mDeclStaticString( ret );
    if ( ret.isEmpty() )
    {
	if ( !readRegKeyVal(HKLMCV,"ProductName",ret) )
	    ret.set( "Unknown product name" );

	if ( WinUtils::isWindows11() )
	    ret.replace( "10", "11" );
    }

    return ret;
}


bool IsWindowsServer()
{
    static int res = -1;
    if ( res < 0 )
    {
	res = 0;
	BufferString ret;
	if ( readRegKeyVal(HKLMCV,"InstallationType",ret) && ret == "Server" )
	    res = 1;
    }

    return res == 1;
}


bool canHaveAppLocker()
{
    const BufferString editionnm( getWinEdition() );
    if ( !editionnm.matches("Enterprise") )
        return false;

    const FilePath applockercachefp( GetKnownFolderLocation(FOLDERID_System),
				     "AppLocker" );

    const DirList dl( applockercachefp.fullPath(),
                      File::DirListType::FilesInDir );
    return dl.isEmpty() ? WinUtils::serviceIsRunning("AppIDSvc")
                        : true;
}


bool hasAppLocker()
{
    mDefineStaticLocalObject(bool, forceapplockertest,
	    = GetEnvVarYN("OD_EMULATE_APPLOCKER", false));
    if ( forceapplockertest )
	return true;

    return canHaveAppLocker();
}


bool execShellCmd( const char* comm, const char* parm, const char* runin )
{
    LPCTSTR tcomm = nullptr;
    LPCTSTR tparm = nullptr;
    LPCTSTR trunin = nullptr;
#ifdef UNICODE
    const std::wstring wcomm = FilePath::getWLongPath( comm );
    const std::wstring wparm = FilePath::getWLongPath( parm );
    const std::wstring wrunin = FilePath::getWLongPath( runin );
    tcomm = wcomm.c_str();
    tparm = wparm.c_str();
    trunin = wrunin.c_str();
#else
    tcomm = comm;
    tparm = parm;
    trunin = runin;
#endif

    const HINSTANCE res = ShellExecute( NULL, __TEXT("runas"),
				 tcomm, tparm, trunin, SW_SHOW );
    return static_cast<int>(reinterpret_cast<uintptr_t>(res)) >
			    HINSTANCE_ERROR;
}


bool execProc( const char* comm, bool inconsole, bool inbg, const char* runin )
{
    if ( StringView(comm).isEmpty() )
	return false;

    STARTUPINFO si;
    PROCESS_INFORMATION pi;

    ZeroMemory(&si, sizeof(STARTUPINFO));
    ZeroMemory( &pi, sizeof(pi) );
    si.cb = sizeof(STARTUPINFO);

    if ( !inconsole )
    {
	si.dwFlags = STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
	si.hStdInput  = GetStdHandle(STD_INPUT_HANDLE);
	si.wShowWindow = SW_HIDE;
    }

    LPTSTR tcomm = nullptr;
    LPCTSTR trunin = nullptr;
#ifdef UNICODE
    std::wstring longcomm = FilePath::getWLongPath( comm );
    std::wstring longrunin;
    tcomm = longcomm.data();
    if ( !StringView(runin).isEmpty() )
    {
	longrunin = FilePath::getWLongPath( runin );
	trunin = longrunin.c_str();
    }
#else
    BufferString longcomm( comm );
    tcomm = longcomm.getCStr();
    if ( !StringView(runin).isEmpty() )
	trunin = runin;
#endif
    // Start the child process. CreateProcess may modify the command line.
    const int res = CreateProcess( NULL, // No module name (use command line).
	tcomm,
        NULL,				// Process handle not inheritable.
        NULL,				// Thread handle not inheritable.
        FALSE,				// Set handle inheritance to FALSE.
        0,				// Creation flags.
        NULL,				// Use parent's environment block.
	trunin,				// Parent's starting directory if NULL.
        &si, &pi );

    if ( res )
    {
	if ( !inbg )
	    WaitForSingleObject( pi.hProcess, INFINITE );

	CloseHandle( pi.hProcess );
	CloseHandle( pi.hThread );
    }
    else
    {
	LPTSTR ptr = NULL;
	FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER |
		       FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0,
		       (LPTSTR)&ptr, 1024, NULL );

	BufferString errmsg;
	if ( ptr )
	    WinUtils::copyWString( ptr, errmsg );

	fprintf( stderr, "\nError: %s\n", errmsg.buf() );
	LocalFree( ptr );
    }

    return res;
}


bool executeWinProg( const char* comm, const char* parm, const char* runin )
{
mStartAllowDeprecatedSection
     if ( StringView(comm).isEmpty() )
	return false;

     const StringView winversionstr( getWinVersion() );
     const int winversion = winversionstr.isNumber( true )
			  ? winversionstr.toInt() : 0;
     if ( winversion < 6 )
     {
	 BufferString com( comm, " " );
	 com += parm;
	 return execProc( com, true, true, runin );
     }

     return execShellCmd( comm, parm, runin );
mStopAllowDeprecatedSection
}


bool getDefaultApplication( const char* filetype,
			    BufferString& cmd, BufferString& errmsg )
{
    const FilePath hkeyfp( "HKEY_CLASSES_ROOT", filetype,
			   "shell", "open", "command" );
    const bool res = readRegKeyVal( hkeyfp.fullPath(), "Default", cmd );
    if ( !res )
    {
	errmsg =  "Cannot query registry for default application"
		  " with file type ";
	errmsg.add( filetype );
    }

    return res;
}


bool getDefaultBrowser( BufferString& cmd, BufferString& errmsg )
{
    FilePath hkeyfp( "HKEY_CURRENT_USER", "Software", "Microsoft", "Windows",
		     "Shell" );
    hkeyfp.add( "Associations" ).add( "UrlAssociations" ).add( "http" )
	  .add( "UserChoice" );
    BufferString appkey;
    const bool res = readRegKeyVal( hkeyfp.fullPath(), "ProgId", appkey );
    if ( !res )
	appkey = "HTTP";

    return getDefaultApplication( appkey, cmd, errmsg );
}


bool readKey( const HKEY hkey, const char* path, const char* key,
			BufferString& ret,
			LPDWORD dwFlagsRet, LPDWORD dwTypeRet )
{
    const int sz = dwFlagsRet && *dwFlagsRet == RRF_RT_REG_DWORD
	? sizeof( DWORD )*2: 1024;
    mDeclareAndTryAlloc( BYTE*, Value_data, BYTE[sz] );
    DWORD Value_size = (DWORD)sz;
    const DWORD dwFlags = dwFlagsRet ? *dwFlagsRet : RRF_RT_ANY;
    DWORD dwType;
    LPCTSTR tpath = nullptr;
    LPCTSTR tkey = nullptr;
#ifdef UNICODE
    const std::wstring wpath = StringView(path).toStdWString();
    const std::wstring wkey = StringView(key).toStdWString();
    tpath = wpath.c_str();
    tkey = wkey.c_str();
#else
    tpath = path;
    tkey = key;
#endif
    const LSTATUS retcode = RegGetValue( hkey, tpath, tkey, dwFlags,
	    &dwType, Value_data, &Value_size );
    if ( retcode != ERROR_SUCCESS )
    {
	delete [] Value_data;
	return false;
    }

    if ( dwFlagsRet && *dwFlagsRet == RRF_RT_REG_DWORD )
    {
	const DWORD lowval = LOWORD( *Value_data );
	const od_uint32 lowvali = (od_uint32)lowval;
	ret.set( lowvali );
    }
    else
#ifdef UNICODE
	WinUtils::copyWString( (LPCTSTR)Value_data, ret );
#else
	ret.set( (const char*)Value_data );
#endif

    if ( dwTypeRet )
	*dwTypeRet = dwType;

    delete [] Value_data;

    return true;
}


void disableAutoSleep()
{
    /*Prevents the machine from sleeping
    https://msdn.microsoft.com/en-us/library/windows/
    desktop/aa373208(v=vs.85).aspx*/
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED );
}

void enableAutoSleep()
{
   SetThreadExecutionState(ES_CONTINUOUS);
}

#endif // __win__
