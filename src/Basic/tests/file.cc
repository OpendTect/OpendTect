/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "dirlist.h"
#include "file.h"
#include "filepath.h"
#include "genc.h"
#include "od_istream.h"
#include "od_ostream.h"
#include "oddirs.h"
#include "testprog.h"
#include "timefun.h"
#include "winutils.h"

#ifdef __unix__
# include <sys/stat.h>
#endif

static StringView testcontent_ = "test text";
static const BufferStringSet& testcontentSet()
{
    static BufferStringSet content;
    if ( content.isEmpty() )
    {
	content.add( testcontent_.str() );
	content.add( "A second line" );
	content.add( "A third line" );
	content.add( "" );
	content.add( "A fifth line" );
	content.add( "" );
	content.add( "A seventh line" );
    }

    return content;
};

static int testcontentSetSize()
{
    int size = 0;
    for ( const auto* line : testcontentSet() )
    {
	size += line->size();
	size++;
    }

    return size;
}


class FileDisposer
{
public:

FileDisposer( const char* fnm )
    : fnm_(fnm)
{}

~FileDisposer()
{
    const char* fnm = fnm_.buf();
    if ( File::isDirectory(fnm) && !File::isSymLink(fnm) )
	File::removeDir( fnm );
    else
	File::remove( fnm );
}

void detach()
{
    fnm_.setEmpty();
}

private:
    BufferString fnm_;
};


static bool testWriteContent( BufferString& emptytmpcontentfnm,
			      BufferString& tmpcontentfnm,
			      BufferString& tmpcontentsetfnm )
{
    emptytmpcontentfnm = FilePath::getTempFullPath( "test", "txt" );
    tmpcontentfnm = FilePath::getTempFullPath( "test", "txt" );
    tmpcontentsetfnm = FilePath::getTempFullPath( "test", "txt" );
    mRunStandardTest( !emptytmpcontentfnm.isEmpty(), "Temp filepath created" )
    mRunStandardTest( !tmpcontentfnm.isEmpty(), "Temp filepath created " )
    mRunStandardTest( !tmpcontentsetfnm.isEmpty(), "Temp filepath created" )
    FileDisposer disposer1( emptytmpcontentfnm.buf() );
    FileDisposer disposer2( tmpcontentfnm.buf() );
    FileDisposer disposer3( tmpcontentsetfnm.buf() );

    od_ostream emptystrm( emptytmpcontentfnm.buf() );
    mRunStandardTest( emptystrm.isOK(), "Empty file stream is open" )
    emptystrm.close();
    mRunStandardTest( File::exists(emptytmpcontentfnm.buf()),
		      "Empty file exists" )
    mRunStandardTest( File::getFileSize(emptytmpcontentfnm.buf()) == 0,
	    	      "Empty file size is 0" )

    od_ostream tmpstrm( tmpcontentfnm.buf() );
    mRunStandardTest( tmpstrm.isOK(), "Non-empty file stream is open" )
    tmpstrm << testcontent_.buf();
    mRunStandardTest( tmpstrm.isOK(), "Non-empty file stream is written" )
    tmpstrm.close();

    mRunStandardTest( File::exists(tmpcontentfnm.buf()),
		      "Non-empty file exists" )
    mRunStandardTest( File::getFileSize(tmpcontentfnm.buf()) ==
		      testcontent_.size(),
		      "Non-empty file size is correct" )

    od_ostream tmpcontentsetstrm( tmpcontentsetfnm.buf() );
    mRunStandardTest( tmpcontentsetstrm.isOK(),
	    	      "Non-empty file set stream is open" )
    for ( const auto* line : testcontentSet() )
    {
	if ( !line->isEmpty() )
	    tmpcontentsetstrm << line->buf();

	tmpcontentsetstrm << od_endl;
    }
    mRunStandardTest( tmpcontentsetstrm.isOK(),
		      "Non-empty file set stream is written" )
    tmpcontentsetstrm.close();

    mRunStandardTest( File::exists(tmpcontentsetfnm.buf()),
	    	      "Non-empty file exists" );
    mRunStandardTest( File::getFileSize(tmpcontentsetfnm.buf()) ==
		      testcontentSetSize(),
		      "Non-empty file size is correct" )

    disposer1.detach();
    disposer2.detach();
    disposer3.detach();

    return true;
}


static bool testReadContent( const char* emptytempfile,
			     const char* tmpcontentfile,
			     const char* tmpcontentsetfile )
{
    FileDisposer disposer1( emptytempfile );
    FileDisposer disposer2( tmpcontentfile );
    FileDisposer disposer3( tmpcontentsetfile );

    const BufferString nonexitfnm =
	FilePath::getTempFullPath( "nonexistent", "txt" ).str();
    BufferString content;
    mRunStandardTest( (!File::getContent(nonexitfnm.buf(),content) &&
    		       content.isEmpty()), "Non-existent file read")

    content.setEmpty();
    mRunStandardTest( File::getContent(emptytempfile,content),
	    	      "Empty file read" );
    mRunStandardTest( content.isEmpty(), "empty file: No data to be read" )

    content.setEmpty();
    mRunStandardTest( File::getContent(tmpcontentfile,content),
		      "Non-empty file read" );
    mRunStandardTest( content == testcontent_.str(), "Valid data read" )

    BufferStringSet contents;
    mRunStandardTest( File::getContent(tmpcontentsetfile,contents),
		      "Non-empty file set read" );
    mRunStandardTest( contents == testcontentSet(), "Valid data read" )

    mRunStandardTest( File::remove(emptytempfile), "Remove temporary file" )
    mRunStandardTest( File::remove(tmpcontentfile), "Remove temporary file" )
    mRunStandardTest( File::remove(tmpcontentsetfile), "Remove temporary file" )
    mRunStandardTest( !File::exists(emptytempfile), "Temp file removed" )
    mRunStandardTest( !File::exists(tmpcontentfile), "Temp file removed" )
    mRunStandardTest( !File::exists(tmpcontentsetfile), "Temp file removed" )

    return true;
}


static bool testIStream( const char* file )
{
    od_istream invalidstream( "IUOIUOUOF");
    mRunStandardTest( !invalidstream.isOK(), "isOK on open non-existing file" )

    od_istream stream( file );
    mRunStandardTest( stream.isOK(), "isOK on open existing file" )

    int i;
    stream.get(i);
    mRunStandardTest( i==1 && stream.isOK(),
		      "Reading positive integer to int" )

    stream.get(i);
    mRunStandardTest( i==-1 && stream.isOK(),
		      "Reading negative integer to int" )

    stream.get(i);
    mRunStandardTest( stream.isOK(), "Reading float into integer" )

    return true;
}


static bool testFilePath( const char* inputpath,
			  const char* prefix, const char* domain,
			  const char* expfullpath,
			  const char* pathonly,
			  const char* localpath,
			  const char* basename,
			  const char* filename,
			  const char* extension,
			  const char* postfix,
			  const char* modifiedfullpath,
			  int nrlevels, bool absolute, bool isuri )
{
    const FilePath path( inputpath );
    const StringView expfp( expfullpath ? expfullpath : inputpath );
    const FilePath::Style st = path.isURI()
			     ? FilePath::Local
			     : ( StringView(path.prefix()) == "C"
				? FilePath::Windows : FilePath::Unix );

    mRunStandardTest( path.isAbsolute()==absolute,
	    BufferString( inputpath, " detects absolute status" ) )

    mRunStandardTest( path.isURI()==isuri,
	BufferString( inputpath, " detects URI status" ) )

    mRunStandardTest( StringView(path.prefix())==prefix,
	BufferString( inputpath, " prefix: ", path.prefix() ) )

    mRunStandardTest( StringView(path.domain())==domain,
	BufferString( inputpath, " domain: ", path.domain() ) )

    mRunStandardTest( path.fullPath(st)==expfp,
	BufferString( inputpath, " fullpath: ", path.fullPath(st) ) )

    mRunStandardTest( path.pathOnly(st)==pathonly,
	BufferString( inputpath, " path: ", path.pathOnly(st) ) )

    mRunStandardTest( path.fileFrom(0,st)==localpath,
	BufferString( inputpath, " local path: ", path.fileFrom(0,st) ) )

    mRunStandardTest( path.baseName() == basename,
	BufferString( inputpath, " basename: ", path.baseName() ) )

    mRunStandardTest( path.fileName()==filename,
	    BufferString( inputpath, " filename: ", path.fileName() ) )

    mRunStandardTest( StringView(path.extension())==extension,
	    BufferString( inputpath, " extension: ", path.extension() ) )

    mRunStandardTest( StringView(path.postfix())==postfix,
	    BufferString( inputpath, " postfix: ", path.postfix() ) )

    mRunStandardTest( path.nrLevels()==nrlevels,
	    BufferString( inputpath, " nrLevels: ", toString(path.nrLevels())) )

    FilePath newpath( path );
    newpath.insert( "inserted/folder" );
    mRunStandardTest( newpath.fullPath( st )==modifiedfullpath,
	BufferString( modifiedfullpath, " extended path: ",
		      newpath.fullPath(st) ) )
    mRunStandardTest( newpath.isURI() == path.isURI() &&
		      newpath.isAbsolute() == path.isAbsolute(),
		      BufferString(inputpath,": Paths types remain identical") )

    newpath = StringView(postfix).isEmpty() ? FilePath(filename)
			    : FilePath(BufferString(filename, "?", postfix));
    newpath.insert( pathonly );
    mRunStandardTest( newpath.fullPath(st)==expfp, BufferString(
				"Expected: ", expfp,
				" got: " ).add(newpath.fullPath(st)) )
    mRunStandardTest( newpath.isURI() == path.isURI() &&
		      newpath.isAbsolute() == path.isAbsolute(),
		      BufferString(inputpath,": Paths types remain identical") )

    return true;
}


static bool testFilePathParsing()
{
    if ( !testFilePath( "C:\\path\\to\\me.txt",
			"C", "",	//prefix/domain
			nullptr,	//same fullpath
			"C:\\path\\to", //path
			"path\\to\\me.txt", //local
			"me",		//basename
			"me.txt",	//filename
			"txt",		//extension
			"",		//postfix
			"C:\\inserted\\folder\\path\\to\\me.txt",
			3,		//nrlevels
			true,false) )	//absolute/uri
    {
	return false;
    }

    if ( !testFilePath( "/data/apps/OpendTect 5.0.0/file.txt",
			"", "",		//prefix/domain
			nullptr,	//same fullpath
			"/data/apps/OpendTect 5.0.0", //path
			"data/apps/OpendTect 5.0.0/file.txt", //local
			"file",		//basename
			"file.txt",	//filename
			"txt",		//extension
			"",		//postfix
			"/inserted/folder/data/apps/OpendTect 5.0.0/file.txt",
			4,		//nrlevels
			true,false) )	//absolute/uri
    {
	return false;
    }

    if ( !testFilePath( "C:\\Program Files/OpendTect\\5.0.0/file.txt",
			"C", "",	//prefix/domain
			"C:\\Program Files\\OpendTect\\5.0.0\\file.txt", //full
			"C:\\Program Files\\OpendTect\\5.0.0", //path
			"Program Files\\OpendTect\\5.0.0\\file.txt", //local
			"file",		//basename
			"file.txt",	//filename
			"txt",		//extension
			"",		//postfix
	"C:\\inserted\\folder\\Program Files\\OpendTect\\5.0.0\\file.txt",
			4,		//nrlevels
			true,false) )	//absolute/uri
    {
	return false;
    }

    if ( !testFilePath( "https://dgbes.com/surveys/aap/noot?x=y&&a=b",
			"https", "dgbes.com", //prefix/domain
			nullptr,	//same fullpath
			"https://dgbes.com/surveys/aap", //path
			"surveys/aap/noot", //local
			"noot",		//basename
			"noot",		//filename
			"",		//extension
			"x=y&&a=b",	//postfix
		"https://dgbes.com/inserted/folder/surveys/aap/noot?x=y&&a=b",
			3,		//nrlevels
			true,true) )	//absolute/uri
    {
	return false;
    }

    if ( !testFilePath(
       "https://dgbes.amazon.com/surveys/F3 Demo/Seismics/median_filtered.cbvs",
			"https", "dgbes.amazon.com", //prefix/domain
			nullptr,		//same fullpath
       "https://dgbes.amazon.com/surveys/F3 Demo/Seismics", //path
			"surveys/F3 Demo/Seismics/median_filtered.cbvs",//local
			"median_filtered",	//basename
			"median_filtered.cbvs",	//filename
			"cbvs",		//extension
			"",		//postfix
			"https://dgbes.amazon.com/inserted/folder/"
			"surveys/F3 Demo/Seismics/median_filtered.cbvs",
			4,		//nrlevels
			true,true) )	//absolute/uri
    {
	return false;
    }

    if ( !testFilePath( "s3://dgb-test-bucket/seismics/median_filtered.cbvs",
			"s3", "dgb-test-bucket", //prefix/domain
			nullptr,	//same fullpath
			"s3://dgb-test-bucket/seismics", //path
			"seismics/median_filtered.cbvs", //local
			"median_filtered", //basename
			"median_filtered.cbvs", //filename
			"cbvs",		//extension
			"",		//postfix
			"s3://dgb-test-bucket/inserted/folder/"
			"seismics/median_filtered.cbvs",
			2,		//nrlevels
			true,true) )	//absolute/uri
    {
	return false;
    }

    return true;
}

static bool testUNCFilePathParsing()
{
#ifdef __win__
    const FilePath forwardunc( "//server/share/dir/file.txt" );
    const FilePath backslashunc( "\\\\server\\share\\dir\\file.txt" );

    mRunStandardTest( forwardunc.isAbsolute(),
	    "Forward-slash UNC path is absolute" )
    mRunStandardTest( FilePath::hasUncPrefix("//server/share/dir/file.txt"),
	    "hasUncPrefix accepts forward-slash UNC" )
    mRunStandardTest(FilePath::hasUncPrefix("\\\\server\\share\\dir\\file.txt"),
	    "hasUncPrefix accepts backslash UNC" )
    mRunStandardTest( !FilePath::hasUncPrefix("C:\\data\\file.txt"),
	    "hasUncPrefix rejects drive path" )
    mRunStandardTest( forwardunc.isUNC() && backslashunc.isUNC(),
	    "Parsed UNC paths report isUNC" )
    mRunStandardTest( !FilePath("C:\\data\\file.txt").isUNC(),
	    "Drive path is not UNC" )
    mRunStandardTest( StringView(forwardunc.prefix()) == "\\\\server",
	    BufferString("Forward-slash UNC server prefix: ",
			 forwardunc.prefix()) )
    mRunStandardTest( forwardunc == backslashunc,
	    "Forward-slash and backslash UNC parse identically" )

    const FilePath base( "\\\\server\\survey\\Proc" );
    FilePath rel( "../Seismics/data.cbvs" );
    rel.makeAbsolute( base );
    mRunStandardTest(
	rel.fullPath(FilePath::Windows)
				== "\\\\server\\survey\\Seismics\\data.cbvs",
	BufferString("UNC relative path made absolute: ",
		     rel.fullPath(FilePath::Windows)) )

    FilePath abs( "\\\\server\\survey\\Seismics\\data.cbvs" );
    const FilePath relbase( "\\\\server\\survey\\Proc" );
    abs.makeRelativeTo( relbase );
    mRunStandardTest( !abs.isAbsolute(),
		      "UNC path made relative is not absolute" )
    mRunStandardTest(
	abs.fullPath(FilePath::Unix) == "../Seismics/data.cbvs",
	BufferString("UNC path made relative: ",
		    abs.fullPath(FilePath::Unix)) )

    // File::getCanonicalPath must resolve ".." and normalize //server UNC,
    // even when the path does not exist (Qt's canonicalPath is empty then).
    const BufferString canon = File::getCanonicalPath(
		"\\\\server\\survey\\Proc\\..\\Seismics\\data.cbvs" );
    mRunStandardTest(
	canon == "\\\\server\\survey\\Seismics\\data.cbvs",
	BufferString("UNC getCanonicalPath resolves ..: ", canon) )

    const BufferString canonfwd = File::getCanonicalPath(
		"//server/survey/Proc/../Seismics/data.cbvs" );
    mRunStandardTest(
	canonfwd == "\\\\server\\survey\\Seismics\\data.cbvs",
	BufferString("Forward-slash UNC getCanonicalPath: ", canonfwd) )

    const BufferString relpath = File::getRelativePath(
		"\\\\server\\survey\\Proc",
		"\\\\server\\survey\\Seismics\\data.cbvs" );
    mRunStandardTest(
	relpath == "../Seismics/data.cbvs",
	BufferString("UNC getRelativePath: ", relpath) )

    const BufferString abspath = File::getAbsolutePath(
		"\\\\server\\survey\\Proc", "../Seismics/data.cbvs" );
    mRunStandardTest(
	abspath == "\\\\server\\survey\\Seismics\\data.cbvs",
	BufferString("UNC getAbsolutePath: ", abspath) )
#endif

    return true;
}


static bool testCleanPath()
{
    const BufferString uri = "s3://od-awsplugin/vdsdata/VDS_small";
    const BufferString uriunix = getCleanUnixPath( uri.buf() );
    const BufferString uriwin = getCleanWinPath( uri.buf() );
    mRunStandardTest( uriunix==uri, "getCleanUnixPath" )
    mRunStandardTest( uriwin==uri, "getCleanWinPath" )

    const BufferString unixpath = "RawData/file.vds";
    const BufferString winpath = "RawData\\file.vds";
    const BufferString unixpath2win = getCleanWinPath( unixpath.buf() );
    const BufferString winpath2unix = getCleanUnixPath( winpath.buf() );
    mRunStandardTest( unixpath==winpath2unix, "Windows style path to Unix" )
    mRunStandardTest( winpath==unixpath2win, "Unix style path to Windows" )

    const BufferString cwinpath =
		"C:\\Program Files\\OpendTect\\7.0.0\\INSTALL.txt";
    const BufferString cunixpath =
		FilePath(cwinpath.buf()).fullPath( FilePath::Unix );
    const BufferString cunixpathres =
		"C:/Program Files/OpendTect/7.0.0/INSTALL.txt";
    mRunStandardTest( cunixpath==cunixpathres, "Windows path with Unix delim" )

    FilePath fp( cunixpathres );
    mRunStandardTest( cwinpath==fp.fullPath(FilePath::Windows),
		"From Windows path with Unix delim back to Windows delim" )
    return true;
}


static bool testFileReadWrite()
{
    const BufferString filenm =
		FilePath::getTempFullPath( "test with space", "txt" );
    const char* fnm = filenm.str();
    mRunStandardTest( !File::exists(fnm), "Temporary file does not exist" )
    od_ostream strm( fnm );
    strm << "some content";
    mRunStandardTestWithError( strm.isOK(), "test file is created",
			       strm.errMsg().getString() )
    if ( __iswin__ )
	mRunStandardTest( File::isInUse(fnm), "File is being used" )

    strm.close();
    FileDisposer disposer( fnm );

    if ( __iswin__ )
	mRunStandardTest( !File::isInUse(fnm), "File is not being used" )

    mRunStandardTest( File::exists(fnm), "File exists" )
    mRunStandardTest( File::isReadable(fnm), "File is readable" )
    mRunStandardTest( File::setReadOnly(fnm), "File set read-only" )
    mRunStandardTest( !File::isWritable(fnm), "File is read-only" )
    mRunStandardTest( File::setWritable(fnm,true), "File set writable" )
    mRunStandardTest( File::isWritable(fnm), "File is writable" )

    if ( __iswin__ )
    {
	bool mUnusedVar res = File::isWritable( "C:\\temp" );
	res = File::isWritable("C:\\Program Files");
	res = File::isWritable("C:\\Program Files\\OpendTect");
	res = File::isWritable("C:\\Program Files\\OpendTect\\7.0.0");
	res = File::isWritable("C:\\Program Files\\OpendTect\\7.0.0\\bla");
	res = File::isWritable(
	    "C:\\Program Files\\OpendTect\\7.0.0\\relinfo\\ver.base_win64.txt");
	res = File::isWritable("D:\\ODData");
	res = File::isWritable("E:\\surveys");
	res = File::isWritable("F:");
    }

    mRunStandardTest( File::remove(fnm), "Remove file" )
    mRunStandardTest( !File::exists(fnm), "File is removed" )

    return true;
}


static bool isEqual( std::timespec a, std::timespec b )
{
    return a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec;
}


static bool isLarger( std::timespec a, std::timespec b )
{
    if ( a.tv_sec > b.tv_sec )
	return true;

    if ( a.tv_sec < b.tv_sec )
	return false;

    return a.tv_nsec > b.tv_nsec;
}


static bool isEqual( const Time::FileTimeSet& a,
		     const Time::FileTimeSet& b )
{
    if ( !isEqual(a.getModificationTime(),b.getModificationTime()) ||
	 !isEqual(a.getCreationTime(),b.getCreationTime()) )
	return false;

    return __iswin__ ? true
		     : isEqual( a.getAccessTime(), b.getAccessTime() );
}


static BufferString getErrString( std::timespec tm, std::timespec exptm )
{
    const BufferString tmstr = Time::getDateTimeString( tm );
    const BufferString exptmstr = Time::getDateTimeString( exptm );
    BufferString res ( "Got: " );
    res.add( tmstr.buf() ).add( ", Expected: " ).add( exptmstr.buf() );
    return res;
}


static bool testFileTime( const char* fnm )
{
    const od_int64 timesec = File::getTimeInSeconds( fnm );
    mRunStandardTest( !mIsUdf(timesec) && timesec > 0,
		      "File time in seconds from path" )
    const od_int64 timeinms = File::getTimeInMilliSeconds( fnm );
    mRunStandardTest( !mIsUdf(timeinms) && timeinms > 0,
		      "File time in milliseconds from path")
    BufferString crtimestr = File::timeCreated( fnm );
    mRunStandardTest( !crtimestr.isEmpty() && crtimestr != "-",
		      "File time created string from path" )
    BufferString modtimestr = File::timeLastModified( fnm );
    mRunStandardTest( !modtimestr.isEmpty() && modtimestr != "-",
		      "File time last modified string from path" )

    Time::FileTimeSet times;
    mRunStandardTest( File::getTimes( fnm, times ),
		      "Get all file timestamps from path" )

    modtimestr.set( Time::getDateTimeString(timeinms) );
    mRunStandardTest( !modtimestr.isEmpty() && modtimestr != "-",
		      "File time last modified string from od_int64" )

    modtimestr.set( Time::getDateTimeString(times.getModificationTime()) );
    mRunStandardTest( !modtimestr.isEmpty() && modtimestr != "-",
		      "File time last modified string from std::timespec" )
    const BufferString acctimestr(
		Time::getDateTimeString(times.getAccessTime()) );
    mRunStandardTest( !acctimestr.isEmpty() && acctimestr != "-",
		      "File time access string from std::timespec" )
    crtimestr.set( Time::getDateTimeString(times.getCreationTime()) );
    mRunStandardTest( !crtimestr.isEmpty() && crtimestr != "-",
		      "File time creation string from std::timespec" )

    FilePath fp( fnm );
    fp.makeCanonical();
    const BufferString realfnm = fp.fullPath();
    const BufferString linknm =
		FilePath::getTempFullPath( "test_file",
			__iswin__ ? "lnk" : fp.extension() );
    FileDisposer disposer1( linknm.buf() );
    mRunStandardTest( File::createLink(realfnm,linknm.buf()),
		      "Created symbolic link" )
    const BufferString linkend = File::linkEnd( linknm.buf() );
    mRunStandardTest( linkend == realfnm,
		      "Retrieve absolule path to a symbolic link" )

    const od_int64 filesz = File::getFileSize( realfnm );
    mRunStandardTest( File::getFileSize(linknm.buf()) == filesz,
		      "File size by following a link" )
    if ( !__iswin__ )
    {
	mRunStandardTest(
		File::getFileSize(linknm.buf(),false) == realfnm.size(),
			 "File size of a symbolic link" )
    }

    Threads::sleep( 0.1 ); //100ms
    Time::FileTimeSet filetimes, linktimes;
    mRunStandardTest( File::getTimes( linknm.buf(), filetimes ),
		      "Get all file timestamps from a link target" )
    mRunStandardTest( File::getTimes( linknm.buf(), linktimes, false ),
		      "Get all file timestamps from a symbolic link" )
    mRunStandardTestWithError(
	isLarger( linktimes.getCreationTime(), times.getCreationTime() ),
	"File timestamps of a symbolic link - creation time",
	getErrString( linktimes.getCreationTime(), times.getCreationTime() ) )
    mRunStandardTestWithError(
	isLarger( linktimes.getModificationTime(), times.getModificationTime()),
	"File timestamps of a symbolic link - modification time",
	getErrString( linktimes.getModificationTime(),
		      times.getModificationTime() ) )
    mRunStandardTestWithError(
	isLarger( linktimes.getAccessTime(), times.getAccessTime() ),
	"File timestamps of a symbolic link - access time",
	getErrString( linktimes.getAccessTime(), times.getAccessTime() ) )
    mRunStandardTest( !isEqual( linktimes, times ),
		      "File timestamps of a symbolic link (object)" )
    std::timespec modtime = linktimes.getModificationTime();
    od_int64 timens = modtime.tv_nsec + 5e7; //50ms
    if ( timens > 999999999LL )
    {
	modtime.tv_sec += 1;
	modtime.tv_nsec = long (timens) - 1e9;
    }
    else
	modtime.tv_nsec = long (timens);

    Time::FileTimeSet linktimesedit( linktimes );
    linktimesedit.setModificationTime( modtime );
    Threads::sleep( 0.1 ); //100ms
    mRunStandardTest( File::setTimes( linknm.buf(), linktimesedit, false ),
		      "Set the modification time of a symbolic link" )
    Threads::sleep( 0.1 ); //100ms
    Time::FileTimeSet linktimesret;
    mRunStandardTest( File::getTimes( linknm.buf(), linktimesret, false ),
		      "Get all file timestamps from a symbolic link" )
    mRunStandardTest( isEqual( linktimesret.getModificationTime(),
			       linktimesedit.getModificationTime() ) &&
		      !isEqual( linktimesret.getModificationTime(),
				linktimes.getModificationTime() ) &&
	isLarger( linktimesret.getModificationTime(),
		  linktimes.getModificationTime() ),
		      "File timestamps of a modified symbolic link" )

    uiString msg;
    const BufferString linkcpnm =
		FilePath::getTempFullPath( "test_file",
				    __iswin__ ? "lnk" : fp.extension() );
    FileDisposer disposer2( linkcpnm );
    mRunStandardTestWithError(
	    File::copy( linknm.buf(), linkcpnm.buf(), true, &msg ) &&
	    File::exists(linkcpnm.buf()) && File::isSymLink(linkcpnm),
	    "Copying a link as a link", msg.getString().buf() )

    msg.setEmpty();
    const BufferString linkdeepcpnm =
		FilePath::getTempFullPath( "test_file", fp.extension() );
    FileDisposer disposer3( linkdeepcpnm );
    mRunStandardTestWithError(
	    File::copy( linknm.buf(), linkdeepcpnm.buf(), false, &msg )
		 && File::exists(linkdeepcpnm.buf()) &&
		      !File::isSymLink(linkdeepcpnm),
		      "Deep copy from a link", msg.getString().buf() )
    const bool isdir = File::isDirectory( fnm );
    if ( isdir )
    {
	mRunStandardTest( File::isDirectory(linkdeepcpnm.buf()),
			  "Deep copied link of a directory" )
    }
    else
    {
	mRunStandardTest( File::isFile(linkdeepcpnm.buf()),
			  "Deep copied link of a file" )
    }

    if ( !isdir )
	return true;

    mRunStandardTest( File::remove( linkcpnm ) &&
		      File::removeDir( linkdeepcpnm ),
		      "Removed temporary files" )
    msg.setEmpty();
    mRunStandardTestWithError(
	    File::copyDir( linknm.buf(), linkcpnm.buf(), true, &msg ) &&
	    File::exists(linkcpnm.buf()) && File::isSymLink(linkcpnm),
	    "Copying a link to a directory as a link", msg.getString().buf() )

    msg.setEmpty();
    mRunStandardTestWithError(
	    File::copyDir( linknm.buf(), linkdeepcpnm.buf(), false, &msg ) &&
	    File::exists( linkdeepcpnm.buf() ) &&
	    !File::isSymLink( linkdeepcpnm ) &&
	    File::isDirectory( linkdeepcpnm.buf() ),
	      "Deep copy from a link to a directory", msg.getString().buf() )

    return true;
}


static bool testPathTimestamps( const char* path, const char* description )
{
    if ( StringView(path).isEmpty() || !File::exists(path) )
	return true;

    const od_int64 timesec = File::getTimeInSeconds( path );
    mRunStandardTest( !mIsUdf(timesec) && timesec > 0,
	BufferString( "File time in seconds for ", description ) )
    const od_int64 timeinms = File::getTimeInMilliSeconds( path );
    mRunStandardTest( !mIsUdf(timeinms) && timeinms > 0,
	BufferString( "File time in milliseconds for ", description ) )

    const BufferString crtimestr = File::timeCreated( path );
    mRunStandardTest( !crtimestr.isEmpty() && crtimestr != "-",
	BufferString( "File time created string for ", description ) )
    const BufferString modtimestr = File::timeLastModified( path );
    mRunStandardTest( !modtimestr.isEmpty() && modtimestr != "-",
	BufferString( "File time last modified string for ", description ) )

    Time::FileTimeSet times;
    mRunStandardTest( File::getTimes( path, times ),
	BufferString( "Get all timestamps for ", description ) )
    mRunStandardTest( times.getModificationTime().tv_sec > 0,
	BufferString( "Modification timestamp set for ", description ) )
    mRunStandardTest( times.getCreationTime().tv_sec > 0,
	BufferString( "Creation timestamp set for ", description ) )

    return true;
}


static bool testSharePathTimestamps( const char* dirnm,
				     const char* description )
{
    if ( StringView(dirnm).isEmpty() || !File::isDirectory(dirnm) )
	return true;

    if ( !testPathTimestamps(dirnm,
	    BufferString(description," folder").buf()) )
	return false;

    const DirList files( dirnm, File::DirListType::FilesInDir );
    if ( files.isEmpty() )
	return true;

    const BufferString filenm = files.fullPath( 0 );
    return testPathTimestamps( filenm.buf(),
	    BufferString(description," file").buf() );
}


static bool testNetworkShareFileTimes()
{
#ifdef __win__
    const FilePath mountedfp( "H:", "Downloads" );
    const BufferString mounteddir = mountedfp.fullPath();
    if ( !testSharePathTimestamps(mounteddir.buf(),
				  "Mounted share Downloads") )
	return false;

    // Same layout as test_systeminfo: homeserver.<domain>\<user>\Downloads
    BufferString servernm( "homeserver.enschede.dgbes.com" );
    const BufferString usernm = GetUserNm();
    if ( !usernm.isEmpty() )
    {
	const FilePath uncfp( BufferString("\\\\",servernm.buf()).buf(),
			      usernm.buf(), "Downloads" );
	const BufferString uncdir = uncfp.fullPath();
	if ( !testSharePathTimestamps(uncdir.buf(),
				      "UNC share Downloads") )
	    return false;
    }
#elif defined(__linux__)
    // Often a network home mount on Linux workstations
    if ( !testSharePathTimestamps(GetDownloadsDir(),
				  "Downloads") )
	return false;
#endif

    return true;
}


static bool testMergeDir()
{
    const BufferString input1 =
		FilePath::getTempFullPath( "test_merge_in1", nullptr );
    const BufferString input2 =
		FilePath::getTempFullPath( "test_merge_in2", nullptr );
    const BufferString output =
		FilePath::getTempFullPath( "test_merge_out", nullptr );
    mRunStandardTest( File::createDir(input1.buf()) &&
		      File::createDir(input2.buf()) &&
		      File::createDir(output.buf()),
		      "Create merge source directories" )
    FileDisposer disposer1( input1.buf() );
    FileDisposer disposer2( input2.buf() );
    FileDisposer disposer3( output.buf() );

    const BufferString input1sub = FilePath(input1,"My Folder").fullPath();
    const BufferString input2sub = FilePath(input2,"My Folder").fullPath();
    const BufferString outputsub = FilePath(output,"My Folder").fullPath();
    mRunStandardTest( File::createDir(input1sub.buf()) &&
		      File::createDir(input2sub.buf()),
		      "Create merge source subdirectories" )

    const BufferString file_a = FilePath(input1sub,"a.txt").fullPath();
    const BufferString file_b1 = FilePath(input1sub,"b.txt").fullPath();
    const BufferString file_b2 = FilePath(input2sub,"b.txt").fullPath();
    const BufferString file_c = FilePath(input2sub,"c.txt").fullPath();
    const BufferString only1dir = FilePath(input1sub,"only1").fullPath();
    const BufferString only2dir = FilePath(input2sub,"only2").fullPath();
    const BufferString file_x = FilePath(only1dir,"x.txt").fullPath();
    const BufferString file_y = FilePath(only2dir,"y.txt").fullPath();
    mRunStandardTest( File::createDir(only1dir.buf()) &&
		      File::createDir(only2dir.buf()) &&
		      File::putContent(BufferString("from1-a"),file_a.buf()) &&
		      File::putContent(BufferString("from1-b"),file_b1.buf()) &&
		      File::putContent(BufferString("from2-b"),file_b2.buf()) &&
		      File::putContent(BufferString("from2-c"),file_c.buf()) &&
		      File::putContent(BufferString("x"),file_x.buf()) &&
		      File::putContent(BufferString("y"),file_y.buf()),
		      "Populate merge source trees" )

    uiString msg;
    mRunStandardTestWithError(
	    File::mergeDir( input1sub.buf(), outputsub.buf(), true, &msg ),
	    "First mergeDir into non-existing destination",
	    msg.getString().buf() )

    BufferString content;
    mRunStandardTest(
	    File::exists(FilePath(outputsub,"a.txt").fullPath()) &&
	    File::exists(FilePath(outputsub,"b.txt").fullPath()) &&
	    File::exists(FilePath(outputsub,"only1","x.txt").fullPath()) &&
	    File::getContent(FilePath(outputsub,"b.txt").fullPath(),content) &&
	    content == "from1-b",
	    "First mergeDir copied all source files" )

    msg.setEmpty();
    mRunStandardTestWithError(
	    File::mergeDir( input2sub.buf(), outputsub.buf(), true, &msg ),
	    "Second mergeDir into existing destination",
	    msg.getString().buf() )

    mRunStandardTest(
	    File::exists(FilePath(outputsub,"a.txt").fullPath()) &&
	    File::exists(FilePath(outputsub,"c.txt").fullPath()) &&
	    File::exists(FilePath(outputsub,"only1","x.txt").fullPath()) &&
	    File::exists(FilePath(outputsub,"only2","y.txt").fullPath()),
	    "Second mergeDir kept existing and added missing files" )

    content.setEmpty();
    mRunStandardTest(
	    File::getContent(FilePath(outputsub,"b.txt").fullPath(),content) &&
	    content == "from2-b",
	    "Second mergeDir overwrote existing file" )

    content.setEmpty();
    mRunStandardTest(
	    File::getContent(FilePath(outputsub,"a.txt").fullPath(),content) &&
	    content == "from1-a",
	    "Second mergeDir left non-conflicting file unchanged" )

    mRunStandardTest( !File::copyDir( input2sub.buf(), outputsub.buf() ),
		      "copyDir still refuses existing destination" )

    return true;
}


static bool testPerms( const char* fnm, const File::Permissions& expperms )
{
    const File::Permissions perms = File::getPermissions( fnm );
    if ( perms != expperms )
	return false;

#ifdef __win__
    return true;
#else
    struct stat filestat;
    lstat( fnm, &filestat );
    const int res = File::Permissions::get_st_mode( fnm );
    return res == filestat.st_mode;
#endif
}


static bool testFilePermissions()
{
    const auto unixfileperms = File::Permissions::getDefault( true, false );
    const auto unixdirperms = File::Permissions::getDefault( false, false );
    const auto winfileperms = File::Permissions::getDefault( true, true );
    const auto windirperms = File::Permissions::getDefault( false, true );
    mRunStandardTest( unixfileperms.asInt() == 26180 ||
		      unixfileperms.asInt() == 26212 ,
		      "default Unix file permissions" )
    mRunStandardTest( unixdirperms.asInt() == 30549 ||
		      unixdirperms.asInt() == 30581 ,
		      "default Unix directory permissions" )
    mRunStandardTest( winfileperms.asInt() == 32,
		      "default Windows file permissions" )
    mRunStandardTest( windirperms.asInt() == 16,
		      "default Windows directory permissions" )

    const BufferString filename =
		FilePath::getTempFullPath( "test_file", "txt" );
    const char* fnm = filename.str();
    FileDisposer disposer( fnm );
    od_ostream strm( fnm );
    strm.add( "some text" );
    mRunStandardTestWithError( strm.isOK(), "test file is created",
			       strm.errMsg().getString() )
    strm.close();

#ifdef __win__
    const File::Permissions perms = File::Permissions::getDefault( true );
    if ( !(perms.asInt() & FILE_ATTRIBUTE_ARCHIVE) )
	return false;

    mRunStandardTest( testPerms(fnm,perms), "Standard file permissions" )

    File::Permissions permstest( perms );
    permstest.setHidden( true );
    mRunStandardTest( File::setHiddenFileAttrib(fnm,true) &&
		      File::isHidden(fnm) &&
		      permstest.isHidden() &&
		      testPerms(fnm,permstest),
		      "Hidden file permissions (set)" )

    permstest.setHidden( false );
    mRunStandardTest( File::setHiddenFileAttrib(fnm,false) &&
		      !File::isHidden(fnm) &&
		      !permstest.isHidden() &&
		      testPerms(fnm,permstest),
		      "Hidden file permissions (unset)" )

    permstest.setSystem( true );
    mRunStandardTest( File::setSystemFileAttrib(fnm,true) &&
		      File::isSystem(fnm) &&
		      permstest.isSystem() &&
		      testPerms(fnm,permstest),
		      "System file permissions (set)" )

    permstest.setSystem( false );
    mRunStandardTest( File::setSystemFileAttrib(fnm,false) &&
		      !File::isSystem(fnm) &&
		      !permstest.isSystem() &&
		      testPerms(fnm,permstest),
		      "System file permissions (unset)" )

    return true;
#else
    struct stat filestat;
    lstat( fnm, &filestat );
    const File::Permissions stdperms =
		File::Permissions::getFrom( filestat.st_mode, filestat.st_uid );
    const File::Permissions perms = File::getPermissions( fnm );
    mRunStandardTest( perms == stdperms, "Retrieve default file permissions" )
    const bool hasgroupmask = perms.testFlag( File::Permission::WriteGroup );
    const bool hasothermask = perms.testFlag( File::Permission::WriteOther );

    File::Permissions permstest = File::Permissions::getDefault( true );
    permstest.setFlag( File::Permission::WriteOwner, false )
	     .setFlag( File::Permission::WriteUser, false )
	     .setFlag( File::Permission::WriteGroup, false )
	     .setFlag( File::Permission::WriteOther, false );
    mRunStandardTest( File::setReadOnly(fnm) && testPerms(fnm,permstest),
		      "Read-only file permissions" )
    permstest.setFlag( File::Permission::WriteOwner, true )
	     .setFlag( File::Permission::WriteUser, true );
    if ( hasgroupmask )
	permstest.setFlag( File::Permission::WriteGroup, true );
    if ( hasothermask )
	permstest.setFlag( File::Permission::WriteOther, true );

    mRunStandardTest( File::setWritable(fnm,true) && testPerms(fnm,permstest),
		      "Writable file permissions" )

    permstest.setFlag( File::Permission::ExeOwner, true )
	     .setFlag( File::Permission::ExeUser, true )
	     .setFlag( File::Permission::ExeGroup, true )
	     .setFlag( File::Permission::ExeOther, true );

    mRunStandardTest( File::setExecutable(fnm,true) &&
		      File::isExecutable(fnm) &&
		      testPerms(fnm,permstest),
		      "Executable file permissions (set)" )

    permstest.setFlag( File::Permission::ExeOwner, false )
	     .setFlag( File::Permission::ExeUser, false )
	     .setFlag( File::Permission::ExeGroup, false )
	     .setFlag( File::Permission::ExeOther, false );

    mRunStandardTest( File::setExecutable(fnm,false) &&
		      !File::isExecutable(fnm) &&
		      testPerms(fnm,permstest),
		      "Executable file permissions (unset)" )
    return true;
#endif
}


static bool testDirPermissions()
{
#ifdef __win__
    const BufferString dirname = FilePath::getTempFullPath( "test_dir",nullptr);
    mRunStandardTest( File::createDir(dirname.buf()),
		      "Create new directory" )
    const char* dirnm = dirname.str();
    FileDisposer disposer( dirnm );

    const File::Permissions perms = File::Permissions::getDefault( false );
    if ( !(perms.asInt() & FILE_ATTRIBUTE_DIRECTORY) )
	return false;

    mRunStandardTest( testPerms(dirnm,perms), "Standard directory permissions" )

    File::Permissions permstest( perms );
    permstest.setHidden( true );
    mRunStandardTest( File::setHiddenFileAttrib(dirnm,true) &&
		      File::isHidden(dirnm) &&
		      permstest.isHidden() &&
		      testPerms(dirnm,permstest),
		      "Hidden directory permissions (set)" )

    permstest.setHidden( false );
    mRunStandardTest( File::setHiddenFileAttrib(dirnm,false) &&
		      !File::isHidden(dirnm) &&
		      !permstest.isHidden() &&
		      testPerms(dirnm,permstest),
		      "Hidden directory permissions (unset)" )

    permstest.setSystem( true );
    mRunStandardTest( File::setSystemFileAttrib(dirnm,true) &&
		      File::isSystem(dirnm) &&
		      permstest.isSystem() &&
		      testPerms(dirnm,permstest),
		      "System directory permissions (set)" )

    permstest.setSystem( false );
    mRunStandardTest( File::setSystemFileAttrib(dirnm,false) &&
		      !File::isSystem(dirnm) &&
		      !permstest.isSystem() &&
		      testPerms(dirnm,permstest),
		      "System directory permissions (unset)" )
#endif
    return true;
}


static bool testUtf8FilePath()
{
    const char* const folder =
	"\xC3\xB8y_\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7";
    const char* const fname =
	"J\xC3\xBCrgen_\xE4\xBD\xA0\xE5\xA5\xBD.txt";
    const char* const phrase =
	"\xC3\xB8y j\xC3\xBCrgen "
	"\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7 "
	"\xCE\xB3\xCE\xB5\xCE\xB9\xCE\xB1 "
	"\xD0\xBF\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82 "
	"\xE4\xBD\xA0\xE5\xA5\xBD "
	"\xE3\x81\x93\xE3\x82\x93\xE3\x81\xAB\xE3\x81\xA1\xE3\x81\xAF";

    const FilePath tempfp = FilePath::getTempFullPath("utf8file",nullptr);
    const FilePath dirfp( tempfp, folder );
    const FilePath filefp( dirfp, fname );
    const BufferString dirnm = dirfp.fullPath();
    const BufferString fnm = filefp.fullPath();
    const int parentlvl = filefp.nrLevels() - 2;

    mRunStandardTest( parentlvl >= 0 && filefp.dir(parentlvl) == folder,
		      BufferString("FilePath folder: ",
				   filefp.dir(parentlvl)) )
    mRunStandardTest( filefp.fileName() == fname,
		      BufferString("FilePath filename: ",filefp.fileName()) )

    const FilePath parsed( fnm.buf() );
    mRunStandardTest( parsed.fileName() == fname &&
		      parsed.nrLevels() > 1 &&
		      parsed.dir(parsed.nrLevels()-2) == folder,
		      BufferString("FilePath parsed: ",parsed.fullPath()) )

    FileDisposer dirdisposer( tempfp.fullPath().buf() );
    mRunStandardTest( File::createDir(dirnm.buf()),
			  BufferString("Create directory: ",dirnm) )

    mRunStandardTest( File::putContent(BufferString(phrase),fnm.buf()),
			  BufferString("Write content to: ",fnm) )
    mRunStandardTest( File::exists(fnm.buf()) &&
		      File::isFile(fnm.buf()) &&
		      !File::isDirectory(fnm.buf()),
		      BufferString("File ops on file: ",fnm) )
    mRunStandardTest( File::exists(dirnm.buf()) &&
		      File::isDirectory(dirnm.buf()) &&
		      !File::isFile(dirnm.buf()),
		      BufferString("File ops on directory: ",dirnm) )

    BufferString recovered;
    mRunStandardTest( File::getContent(fnm.buf(),recovered) &&
		      recovered == phrase,
		      BufferString("Recovered content: ",recovered) )

    mRunStandardTest( File::remove( fnm.buf() ),
		      BufferString("Remove file: ",fnm) )

    mRunStandardTest( File::removeDir( dirnm.buf() ),
		      BufferString("Remove directory: ",dirnm) )

    mRunStandardTest( !File::exists(dirnm.buf()),
		      "File and directories removed" )

    return true;
}


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    FilePath fp( __FILE__ );
    fp.setExtension( "txt" );
    if ( !fp.exists() )
    {
	fp.set( GetSoftwareDir(false) ).add( __FILE__ ).setExtension( "txt" );
	if ( !fp.exists() )
	{
	    errStream() << "Input file not found\n";
	    return 1;
	}
    }

    const BufferString parfile( fp.fullPath() );
    const BufferString pardir( fp.pathOnly() );
    BufferString emptytmpcontentfnm, tmpcontentfnm, tmpcontentsetfnm;
    if ( !testWriteContent(emptytmpcontentfnm,tmpcontentfnm,tmpcontentsetfnm) ||
	 !testReadContent(emptytmpcontentfnm.str(),tmpcontentfnm.str(),
			  tmpcontentsetfnm.str()) ||
	 !testUtf8FilePath() ||
	 !testIStream(parfile.buf()) ||
	 !testFilePathParsing() ||
	 !testUNCFilePathParsing() ||
	 !testCleanPath() ||
	 !testFileReadWrite() ||
	 !testFileTime(parfile.buf()) ||
	 !testFileTime(pardir.buf()) ||
	 !testNetworkShareFileTimes() ||
	 !testMergeDir() ||
	 !testFilePermissions() ||
	 !testDirPermissions() )
	return 1;

    return 0;
}
