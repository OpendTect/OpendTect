/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "svnaccess.h"

#include "bufstringset.h"
#include "dirlist.h"
#include "file.h"
#include "filepath.h"
#include "genc.h"
#include "od_iostream.h"
#include "oscommand.h"


static bool executeCommand( OS::MachineCommand& mc, const BufferString& dir )
{
    OS::CommandExecPars pars( OS::Wait4Finish );
    if ( !dir.isEmpty() )
	pars.workingdir( dir );

    return mc.execute( pars );
}


static BufferString getTmpFnm( const char* op, const char* fnm )
{
    return FilePath( File::getTempPath(),
		     BufferString(fnm,GetPID(),op)).fullPath();
}


SVNAccess::SVNAccess( const char* dir )
    : messageAvailable(this)
    , havesvn_(File::exists( FilePath(dir,".svn").fullPath()) )
    , dir_(dir)
{
}


SVNAccess::~SVNAccess()
{
    detachAllNotifiers();
}


static void getLastLine( const BufferString& txt, BufferString& line )
{
    BufferStringSet lines;
    lines.unCat( txt.buf(), "\n" );
    for ( int idx=lines.size()-1; idx>=0; idx-- )
    {
	BufferString ln( lines.get(idx) );
	ln.trimBlanks();
	if ( !ln.isEmpty() )
	{
	    line = ln;
	    return;
	}
    }
}


bool SVNAccess::exec( OS::MachineCommand& mc )
{
    BufferString outstr, errstr;
    const bool res = mc.execute( outstr, &errstr, dir_ );

    BufferString line;
    getLastLine( res ? outstr : errstr, line );
    if ( line.isEmpty() && !res )
	getLastLine( outstr, line );

    lastmsg_ = "svn";
    if ( !mc.args().isEmpty() )
	lastmsg_.add( " " ).add( mc.args().get(0) );
    lastmsg_.add( res ? ": " : " failed: " ).add( line );
    messageAvailable.trigger();
    return res;
}


bool SVNAccess::isOK() const
{
    OS::MachineCommand machcomm( "svn", "info" );
    return havesvn_ && executeCommand( machcomm, dir_ );
}


bool SVNAccess::isInSVN( const char* fnm ) const
{
    if ( !fnm || !*fnm || !isOK() )
	return false;

    const FilePath fnmfp( fnm );
    const BufferString reqfnm( fnmfp.isAbsolute() ? BufferString(fnm)
				: FilePath(dir_,fnm).fullPath() );

    // 'svn info' fails (non-zero exit) for unversioned or missing paths,
    // whereas 'svn status' succeeds in those cases.
    OS::MachineCommand machcomm( "svn", "info", reqfnm );
    return executeCommand( machcomm, dir_ );
}


bool SVNAccess::update( const char* fnm )
{
    if ( !isOK() )
	return true;

    const BufferString reqfnm( FilePath(dir_,fnm).fullPath() );
    OS::MachineCommand machcomm( "svn", "update", reqfnm );
    return exec( machcomm );
}


bool SVNAccess::lock( const char* fnm )
{
    BufferStringSet bss( fnm );
    return lock( bss );
}


bool SVNAccess::lock( const BufferStringSet& fnms )
{
    if ( !isOK() )
	return true;

    OS::MachineCommand machcomm( "svn", "edit" );
    for ( int idx=0; idx<fnms.size(); idx++ )
    {
	const char* fnm = fnms.get(idx).buf();
	const BufferString reqfnm( FilePath(dir_,fnm).fullPath() );
	machcomm.addArg( reqfnm );
    }

    return exec( machcomm );
}


bool SVNAccess::add( const char* fnm )
{
    BufferStringSet bss( fnm );
    return add( bss );
}


bool SVNAccess::add( const BufferStringSet& fnms )
{
    if ( fnms.isEmpty() )
	return true;
    if ( !isOK() )
	return false;

    OS::MachineCommand machcomm( "svn", "add" );
    machcomm.addArg( "--parents" );
    for ( int idx=0; idx<fnms.size(); idx++ )
    {
	const char* fnm = fnms.get(idx).buf();
	const BufferString reqfnm( FilePath(dir_,fnm).fullPath() );
	machcomm.addArg( reqfnm );
    }

    return exec( machcomm );
}


bool SVNAccess::remove( const char* fnm )
{
    if ( !isInSVN(fnm) )
	return File::remove(fnm);

    BufferStringSet bss( fnm );
    return remove( bss );
}


bool SVNAccess::remove( const BufferStringSet& fnms )
{
    if ( fnms.isEmpty() )
	return true;

    const bool isok = isOK();

    OS::MachineCommand machcomm( "svn", "delete" );
    for ( int idx=0; idx<fnms.size(); idx++ )
    {
	const char* fnm = fnms.get(idx).buf();
	if ( !isok )
	    File::remove( fnm );
	else
	    machcomm.addArg( fnm );
    }
    if ( !isok )
	return true;

    return exec( machcomm );
}


bool SVNAccess::commit( const char* fnm, const char* msg )
{
    BufferStringSet bss( fnm );
    return commit( bss, msg );
}


bool SVNAccess::commit( const BufferStringSet& fnms, const char* msg )
{
    if ( fnms.isEmpty() || !isOK() )
	return true;

    OS::MachineCommand machcomm( "svn", "commit" );
    const BufferString tmpfnm = getTmpFnm( "svncommit", fnms.get(0) );
    bool havetmpfile = false;
    if ( !msg || !*msg )
	machcomm.addArg( "-m" ).addArg( "update" );
    else
    {
	od_ostream strm( tmpfnm );
	if ( strm.isOK() )
	{
	    strm << msg << od_endl;
	    havetmpfile = true;
	    machcomm.addArg( "-F" ).addArg( tmpfnm );
	}
    }

    for ( int idx=0; idx<fnms.size(); idx++ )
    {
	const char* fnm = fnms.get(idx).buf();
	if ( fnm && *fnm )
	{
	    const BufferString reqfnm( FilePath(dir_,fnm).fullPath() );
	    machcomm.addArg( reqfnm );
	}
    }

    const bool res = exec( machcomm );
    if ( havetmpfile )
	File::remove( tmpfnm );
    return res;
}


bool SVNAccess::rename( const char* subdir, const char* from, const char* to )
{
    const FilePath fromfp( subdir, from );
    const FilePath tofp( subdir, to );
    OS::MachineCommand machcomm( "svn", "rename" );
    machcomm.addArg( fromfp.fullPath() )
	    .addArg( tofp.fullPath() );
    return exec( machcomm );
}


bool SVNAccess::changeFolder( const char* fnm, const char* fromsubdir,
			      const char* tosubdir )
{
    const FilePath fromfp( fromsubdir, fnm );
    const FilePath tofp( tosubdir, fnm );
    OS::MachineCommand machcomm( "svn", "move" );
    machcomm.addArg( fromfp.fullPath() )
	    .addArg( tofp.fullPath() );
    return exec( machcomm );
}


void SVNAccess::diff( const char* fnm, BufferString& res ) const
{
    res.setEmpty();
    if ( !isOK() )
	return;

    const BufferString reqfnm( FilePath(dir_,fnm).fullPath() );

    if ( __iswin__ )
	return; //TODO

    const BufferString tmpfnm = getTmpFnm( "svndiff", fnm );
    OS::MachineCommand machcomm( "svn", "diff", reqfnm );
    machcomm.addFileRedirect( tmpfnm );
    const bool commres = executeCommand( machcomm, dir_ );
    if ( !commres )
    {
	if ( File::exists(tmpfnm) )
	    File::remove(tmpfnm);
	return;
    }

    od_istream strm( tmpfnm );
    if ( !strm.isOK() )
    {
	if ( File::exists(tmpfnm) )
	    File::remove(tmpfnm);
	return;
    }

    BufferString line;
    while ( strm.getLine(line) )
    {
	if ( line.isEmpty() )
	    continue;
	if ( !res.isEmpty() )
	    res.add( "\n" );
	res.add( line );
    }

    if ( File::exists(tmpfnm) )
	File::remove(tmpfnm);
}
