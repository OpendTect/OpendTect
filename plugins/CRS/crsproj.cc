/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "crsproj.h"

#include "bufstringset.h"
#include "file.h"
#include "filepath.h"
#include "oddirs.h"
#include "odjson.h"
#include "separstr.h"
#include "tablemodel.h"
#include "thread.h"
#include "threadwork.h"
#include "uistrings.h"
#include "unitofmeasure.h"

#include "proj.h"


Coords::AuthorityCode Coords::AuthorityCode::sWGS84AuthCode()
{ return AuthorityCode(sKeyEPSG(),4326); }


Coords::AuthorityCode&
	Coords::AuthorityCode::operator=( const AuthorityCode& oth )
{
    authority_ = oth.authority_;
    code_ = oth.code_;
    return *this;
}


bool Coords::AuthorityCode::operator==( const AuthorityCode& oth ) const
{ return authority_ == oth.authority_ && code_ == oth.code_; }


Coords::AuthorityCode Coords::AuthorityCode::fromString( const char* str )
{
    const FileMultiString fms( str );
    const bool hasauth = fms.size() == 2;
    const BufferString authstr = hasauth ? fms[0].buf() : sKeyEPSG();
    return AuthorityCode( authstr, fms[hasauth ? 1 : 0].buf() );
}


BufferString Coords::AuthorityCode::toString() const
{
    FileMultiString ret( authority_ );
    ret.add( code_ );
    return BufferString( ret.buf() );
}


BufferString Coords::AuthorityCode::toURNString() const
{
    BufferString urnstr( "urn:ogc:def:crs:" );
    urnstr.add( authority_ ).add( "::" ).add( code_ );
    return urnstr;
}


static const Coords::Projection* getWGS84Proj()
{
    mDefineStaticLocalObject(const Coords::Projection*,proj,
				= Coords::Projection::getByAuthCode(
				    Coords::AuthorityCode::sWGS84AuthCode()) );
    return proj;
}


// Projection

Coords::Projection::Projection( const AuthorityCode& code )
    : authcode_(code)
{
}


Coords::Projection::~Projection()
{
}


LatLong Coords::Projection::toGeographic( const Coord& crd, bool wgs84 ) const
{
    const Projection* proj = wgs84 ? getWGS84Proj() : this;
    if ( !proj || !proj->isOK() || crd.isUdf() )
	return LatLong::udf();

    return transformTo( *proj, crd );
}


Coord Coords::Projection::fromGeographic( const LatLong& ll, bool wgs84 ) const
{
    const Projection* proj = wgs84 ? getWGS84Proj() : this;
    if ( !proj || !proj->isOK() || ll.isUdf() )
	return Coord::udf();

    return proj->transformTo( *this, ll );
}


Coord Coords::Projection::transformTo( const Projection& target,
				       LatLong ll ) const
{
    return Coord::udf();
}


LatLong Coords::Projection::transformTo( const Projection& target,
					 Coord pos ) const
{
    return LatLong::udf();
}


Coords::AuthorityCode Coords::Projection::getGeodeticAuthCode() const
{
    return AuthorityCode::sWGS84AuthCode();
}


BufferString Coords::Projection::getProjDispString() const
{
    return BufferString::empty();
}


BufferString Coords::Projection::getGeodeticProjDispString() const
{
    return BufferString::empty();
}


BufferString Coords::Projection::getWKTString() const
{
    return BufferString::empty();
}


BufferString Coords::Projection::getJSONString() const
{
    return BufferString::empty();
}


BufferString Coords::Projection::getURL() const
{
    return BufferString::empty();
}


BufferString Coords::Projection::sWGS84ProjDispString()
{
    const Projection* wgs84proj = getWGS84Proj();
    return wgs84proj ? wgs84proj->getProjDispString()
		     : AuthorityCode::sWGS84AuthCode().toString();
}


namespace Coords
{

struct ProjCache
{
    PJ*		from_		= nullptr;
    PJ*		to_		= nullptr;
    PJ*		transform_	= nullptr;
};

class ProjProjection : public Projection
{
public:
			ProjProjection(const AuthorityCode&);
			ProjProjection(const AuthorityCode&,PJ&);
			~ProjProjection();

    static PJ*		fromString(const char*);
    static PJ*		fromWKTString(const char*,BufferString& msg);

    const char*		userName() const override;
    bool		isOK() const override;
    bool		isOrthogonal() const override;
    bool		isLatLong() const override;
    bool		isMeter() const override;
    bool		isFeet() const override;

    AuthorityCode	getGeodeticAuthCode() const override;

    BufferString	getProjDispString() const override;
    BufferString	getGeodeticProjDispString() const override;
    BufferString	getWKTString() const override;
    BufferString	getJSONString() const override;
    BufferString	getURL() const override;

    Coord		transformTo(const Projection&,LatLong) const override;
    LatLong		transformTo(const Projection&,Coord) const override;

    Coord		convertTo(const ProjProjection& target,Coord) const;

    inline PJ*		getProj() const		{ return proj_; }
    inline PJ*		getLLProj() const
			{ return llproj_ ? llproj_ : proj_; }

private:

    void		init();
    void		calcData();
    PJ*			getTransform(PJ* from,PJ* to) const;

    PJ*			proj_		= nullptr;
    PJ*			llproj_		= nullptr;
    mutable ProjCache	cache_;

};

} // namespace Coords


static Coord convertCoord( const Coord& pos, PJ* projtransform )
{
    if ( !projtransform )
	return Coord::udf();

    const PJ_COORD inpcrd = proj_coord( pos.x_, pos.y_, 0, 0 );
    const PJ_COORD retcoord = proj_trans( projtransform, PJ_FWD, inpcrd );

    if ( retcoord.v[0] == HUGE_VAL || retcoord.v[1] == HUGE_VAL )
	return Coord::udf();

    return Coord( retcoord.v[0], retcoord.v[1] );
}


Coords::ProjProjection::ProjProjection( const AuthorityCode& code )
    : Projection(code)
{
    proj_ = proj_create( PJ_DEFAULT_CTX, authCode().toURNString().buf() );
    init();
}


Coords::ProjProjection::ProjProjection( const AuthorityCode& code, PJ& proj )
    : Projection(code)
    , proj_(&proj)
{
    init();
}


Coords::ProjProjection::~ProjProjection()
{
    proj_destroy( proj_ );
    proj_destroy( llproj_ );
    proj_destroy( cache_.transform_ );
}


void Coords::ProjProjection::init()
{
    if ( !proj_ )
	return;

    if ( isOrthogonal() )
	llproj_ = proj_crs_get_geodetic_crs( PJ_DEFAULT_CTX, proj_ );

    calcData();
}


bool Coords::ProjProjection::isOK() const
{
    return proj_;
}


const char* Coords::ProjProjection::userName() const
{
    return proj_ ? proj_get_name( proj_ ) : "Unknown";
}


Coords::AuthorityCode Coords::ProjProjection::getGeodeticAuthCode() const
{
    if ( !llproj_ && (!proj_ || isOrthogonal()) )
	return AuthorityCode::sWGS84AuthCode();

    PJ* llproj = getLLProj();
    return AuthorityCode( proj_get_id_auth_name(llproj,0),
			  proj_get_id_code(llproj,0) );
}


static BufferString makeProjDispString( PJ* pj )
{
    if ( !pj )
	return BufferString::empty();

    BufferString ret( "[" );
    ret.add( proj_get_id_auth_name(pj,0) ).add( ":" )
	.add( proj_get_id_code(pj,0) ).add( "] " )
	.add( proj_get_name(pj) );
    return ret;
}


BufferString Coords::ProjProjection::getProjDispString() const
{
    return makeProjDispString( proj_ );
}


BufferString Coords::ProjProjection::getGeodeticProjDispString() const
{
    if ( !isOrthogonal() && !isLatLong() )
	return getProjDispString();

    if ( !llproj_ && isOrthogonal() )
	return BufferString::empty();

    return makeProjDispString( getLLProj() );
}


BufferString Coords::ProjProjection::getWKTString() const
{
    return proj_as_wkt( PJ_DEFAULT_CTX, proj_, PJ_WKT2_2019, nullptr );
}


BufferString Coords::ProjProjection::getJSONString() const
{
    return proj_as_projjson( PJ_DEFAULT_CTX, proj_, nullptr );
}


BufferString Coords::ProjProjection::getURL() const
{
    pErrMsg("Not implemented");
    return nullptr;
}


PJ* Coords::ProjProjection::fromString( const char* str )
{
    return proj_create( PJ_DEFAULT_CTX, str );
}


PJ* Coords::ProjProjection::fromWKTString( const char* wktstr,
					   BufferString& msg )
{
    PROJ_STRING_LIST warnings = nullptr;
    PROJ_STRING_LIST errors = nullptr;

    PJ* proj = proj_create_from_wkt( PJ_DEFAULT_CTX, wktstr, nullptr,
				     &warnings, &errors );
    BufferStringSet msgs;
    for ( auto strs=warnings; strs && *strs; ++strs )
	msgs.add( *strs );

    for ( auto strs=errors; strs && *strs; ++strs )
	msgs.add( *strs );

    msg = msgs.cat();

    proj_string_list_destroy( warnings );
    proj_string_list_destroy( errors );

    return proj;
}


bool Coords::ProjProjection::isOrthogonal() const
{
    if ( !proj_ )
	return false;

    const PJ_TYPE pjtype = proj_get_type( proj_ );
    return pjtype == PJ_TYPE_PROJECTED_CRS;
}


bool Coords::ProjProjection::isLatLong() const
{
    if ( !proj_ )
	return false;

    const PJ_TYPE pjtype = proj_get_type( proj_ );
    return pjtype == PJ_TYPE_GEOGRAPHIC_2D_CRS ||
	   pjtype == PJ_TYPE_GEOGRAPHIC_3D_CRS;
}


bool Coords::ProjProjection::isMeter() const
{
    return uom_ && uom_->scaler().isEmpty();
}


bool Coords::ProjProjection::isFeet() const
{
    return uom_ && uom_->name() == "Feet";
}


void Coords::ProjProjection::calcData()
{
    BufferString str = getJSONString();
    OD::JSON::Object obj;
    const uiRetVal retval = obj.parseJSon( str.getCStr(), str.size() );
    if ( retval.isError() )
	return;

    const OD::JSON::Object* crsobj = obj.getObject( "coordinate_system" );
    if ( !crsobj )
	return;

    const OD::JSON::Array* crsarr = crsobj->getArray( "axis" );
    if ( !crsarr || crsarr->isEmpty() )
	return;

    const OD::JSON::Object& axisobj = crsarr->object( 0 );
    const OD::JSON::ValueSet::ValueType type = axisobj.valueType(
						    axisobj.indexOf("unit") );
    BufferString unitstr;
    if ( type == OD::JSON::ValueSet::Data )
	unitstr = axisobj.getStringValue( "unit" );
    else
    {
	const OD::JSON::Object* unitobj = axisobj.getObject( "unit" );
	if ( unitobj )
	    unitstr = unitobj->getStringValue( "name" );
    }

    uom_ = UnitOfMeasure::getGuessed( unitstr );
    if ( !uom_ )
    {
	if ( unitstr.matches("*met*",OD::CaseInsensitive) )
	    uom_ = UnitOfMeasure::getGuessed( "Meter" );
	else if ( unitstr.matches("*foot*",OD::CaseInsensitive) )
	    uom_ = UnitOfMeasure::getGuessed( "Feet" );
	else if ( unitstr.matches("*yard*",OD::CaseInsensitive) )
	    uom_ = UnitOfMeasure::getGuessed( "Yard" );
    }

    if ( uom_ )
	convfac_ = uom_->scaler().factor;
    else if ( !uom_ && type == OD::JSON::ValueSet::SubObject )
    {
	const OD::JSON::Object* unitobj = axisobj.getObject( "unit" );
	if ( unitobj )
	    convfac_ = unitobj->getDoubleValue( "conversion_factor" );
    }
}


PJ* Coords::ProjProjection::getTransform( PJ* from, PJ* to ) const
{
    if ( from==cache_.from_ && to==cache_.to_ )
	return cache_.transform_;

    proj_destroy( cache_.transform_ );
    cache_.transform_ = proj_create_crs_to_crs_from_pj( PJ_DEFAULT_CTX, from,
							to, nullptr, nullptr );
    cache_.from_ = from;
    cache_.to_ = to;
    return cache_.transform_;
}


Coord Coords::ProjProjection::transformTo( const Projection& target,
					   LatLong ll ) const
{
    if ( !isOK() || !target.isOK() )
	return Coord::udf();

    PJ* srcpj = getLLProj();
    mDynamicCastGet(const ProjProjection*,targetproj,&target)
    PJ* targetpj = targetproj ? targetproj->proj_ : nullptr;
    if ( !srcpj || !targetpj || targetproj->isLatLong() )
	return Coord::udf();

    const Coord pos( ll.lat_, ll.lng_ );
    PJ* pjtr = getTransform( srcpj, targetpj );
    return convertCoord( pos, pjtr );
}


LatLong Coords::ProjProjection::transformTo( const Projection& target,
					     Coord pos ) const
{
    if ( !isOK() || !target.isOK() )
	return LatLong::udf();

    mDynamicCastGet(const ProjProjection*,targetproj,&target)
    PJ* targetpj = targetproj ? targetproj->getLLProj() : nullptr;
    if ( !targetpj )
	return LatLong::udf();

    PJ* pjtr = getTransform( proj_, targetpj );
    const Coord llpos = convertCoord( pos, pjtr );
    return LatLong::fromCoord( llpos );
}


Coord Coords::ProjProjection::convertTo( const ProjProjection& target,
					 Coord pos ) const
{
    if ( !isOK() || !target.isOK() )
	return Coord::udf();

    PJ* targetpj = target.proj_;
    if ( !targetpj )
	return Coord::udf();

    PJ* pjtr = getTransform( proj_, targetpj );
    return convertCoord( pos, pjtr );
}


Coord Coords::Projection::convert( const Coord& pos,
				   const Projection& from,
				   const Projection& to )
{
    if ( pos.isUdf() )
	return Coord::udf();

    mDynamicCastGet(const ProjProjection*,fromproj,&from)
    mDynamicCastGet(const ProjProjection*,toproj,&to)
    if ( !fromproj || !toproj )
	return Coord::udf();

    return fromproj->convertTo( *toproj, pos );
}


Coords::Projection* Coords::Projection::getByAuthCode(
						const AuthorityCode& code )
{
    auto* newproj = new Coords::ProjProjection( code );
    if ( !newproj->isOK() )
    {
	delete newproj;
	return nullptr;
    }

    return newproj;
}


Coords::Projection* Coords::Projection::fromString( const char* str,
						    BufferString& msg )
{
    const FileMultiString fms( str );
    if ( fms.size() == 2  && fms[0] == AuthorityCode::sKeyEPSG() )
    {
	const AuthorityCode authority = AuthorityCode::fromString( str );
	return getByAuthCode( authority );
    }

    PJ* proj = ProjProjection::fromString( str );
    if ( !proj )
	proj = ProjProjection::fromWKTString( str, msg );
    if ( !proj )
	return nullptr;

    const AuthorityCode code( proj_get_id_auth_name(proj,0),
			      proj_get_id_code(proj,0) );
    auto* newproj = new Coords::ProjProjection( code, *proj );
    if ( !newproj || !newproj->isOK() )
    {
	delete newproj;
	return nullptr;
    }

    return newproj;
}


namespace Coords {

static int crstwmqueueid_ = mUdf(int);

class ProjCRSInfoList : public CRSInfoList
		      , public CallBacker
{
public:
ProjCRSInfoList( bool orthogonal )
{
    PJ_TYPE orthogonalprojtypes[] = { PJ_TYPE_PROJECTED_CRS };
    PJ_TYPE geodeticprojtypes[] = { PJ_TYPE_GEOGRAPHIC_CRS };
    PROJ_CRS_LIST_PARAMETERS* params = proj_get_crs_list_parameters_create();
    if ( params )
    {
	params->types = orthogonal ? orthogonalprojtypes : geodeticprojtypes;
	params->typesCount = 1;
    }

    PJ_CONTEXT* ctx = proj_context_clone( PJ_DEFAULT_CTX );
    infos_ = proj_get_crs_info_list_from_database( ctx, nullptr, params,
						   &sz_ );
    proj_get_crs_list_parameters_destroy( params );
    proj_context_destroy( ctx );
    mAttachCB( Threads::WorkManager::twm().isShuttingDown,
	       ProjCRSInfoList::shutdownCB );
}

~ProjCRSInfoList()
{
    detachAllNotifiers();
    proj_crs_info_list_destroy( infos_ );
}

int size() const override
{
    return sz_;
}

const char* authCode( int index ) const override
{
    const PROJ_CRS_INFO* crsinfo = getInfo( index );
    return crsinfo ? crsinfo->code : nullptr;
}

const char* authName( int index ) const override
{
    const PROJ_CRS_INFO* crsinfo = getInfo( index );
    return crsinfo ? crsinfo->auth_name : nullptr;
}

const char* name( int index ) const override
{
    const PROJ_CRS_INFO* crsinfo = getInfo( index );
    return crsinfo ? crsinfo->name : nullptr;
}

const char* areaName( int index ) const override
{
    const PROJ_CRS_INFO* crsinfo = getInfo( index );
    return crsinfo ? crsinfo->area_name : nullptr;
}

const char* projMethod( int index ) const override
{
    const PROJ_CRS_INFO* crsinfo = getInfo( index );
    return crsinfo ? crsinfo->projection_method_name : nullptr;
}

int indexOf( const Coords::AuthorityCode& authcode ) const override
{
    for ( int idx=0; idx<sz_; idx++ )
    {
	if ( infos_[idx] &&
		StringView(authcode.authority()) == infos_[idx]->auth_name &&
		StringView(authcode.code()) == infos_[idx]->code )
	    return idx;
    }

    return -1;
}

private:

const PROJ_CRS_INFO* getInfo( int index ) const
{
    if ( index < 0 || index >= sz_ )
	return nullptr;

    return infos_[index];
}

void shutdownCB( CallBacker* )
{
    if ( mIsUdf(crstwmqueueid_) )
	return;

    auto& twm = Threads::WorkManager::twm();
    twm.removeQueue( crstwmqueueid_, false );
    crstwmqueueid_ = mUdf(int);
}

    PROJ_CRS_INFO**	infos_	= nullptr;
    int			sz_	= 0;
};


static bool createCRSLists()
{
    (void) getCRSInfoList( true );
    (void) getCRSInfoList( false );
    return true;
}

} // namespace Coords


const char* Coords::initCRSDatabase()
{
    static bool inited = false;
    static Threads::Mutex initlock;
    static BufferString msg;
    Threads::MutexLocker locker( initlock, false );
    if ( !locker.isLocked() )
	return msg.buf();

    if ( !inited )
    {
#ifdef __PROJ_DB_FILEPATH__
	const FilePath projdbfp( __PROJ_DB_FILEPATH__ );
	FilePath fp( GetSWSetupShareFileName("CRS",true), projdbfp.fileName() );
	if ( !fp.exists() )
	{
	    if ( !OD::isDeveloperBuild() || !projdbfp.exists() )
		msg.set( "Cannot load the proj database" );
	    else
		fp = projdbfp;
	}

	if ( msg.isEmpty() )
	{
	    proj_context_set_database_path( PJ_DEFAULT_CTX, fp.fullPath(),
					    nullptr, nullptr );
	    auto& twm = Threads::WorkManager::twm();
	    crstwmqueueid_ =
		twm.addQueue( Threads::WorkManager::SingleThread, "CRS" );
	    twm.addWork( Threads::Work(&createCRSLists), nullptr,
			 crstwmqueueid_ );
	}
	else
	    createCRSLists();
#else
	msg.set( "Cannot load the proj database" );
	createCRSLists();
#endif

	inited = true;
    }

    return msg.buf();
}


const Coords::CRSInfoList& Coords::getCRSInfoList( bool orthogonal )
{
    if ( orthogonal )
    {
	static const ProjCRSInfoList xycrslist( true );
	return xycrslist;
    }

    static const ProjCRSInfoList latlongcrslist( false );
    return latlongcrslist;
}


BufferString Coords::getProjVersion()
{
    BufferString version;
    version.add( PROJ_VERSION_MAJOR ).add(".")
	   .add(PROJ_VERSION_MINOR).add(".")
	   .add(PROJ_VERSION_PATCH);
    return version;
}


BufferString Coords::getCRSExplorerURL( bool orthogonal )
{
    const CRSInfoList& crslist = getCRSInfoList( orthogonal );
    BufferStringSet authnames;
    for ( int idx=0; idx<crslist.size(); idx++ )
	authnames.addIfNew( crslist.authName(idx) );

    BufferString url( "https://crs-explorer.proj.org/?activeTypes=" );
    url.add( orthogonal ? "PROJECTED_CRS"
			: "GEOGRAPHIC_2D_CRS,GEOGRAPHIC_3D_CRS" )
       .add( "&authorities=" ).add( authnames.cat(",") )
       .add( "&allowDeprecated=false&ignoreWorld=false" )
       .add( "&v=" ).add( getProjVersion() );
    return url;
}


BufferString Coords::getEPSGDBStr()
{
    mDeclStaticString( dbstr );
    if ( dbstr.isEmpty() )
    {
	initCRSDatabase();
	const PJ_INIT_INFO info = proj_init_info( "EPSG" );
	dbstr.set( "Using " ).add( info.origin ).add( " database " )
	     .add( info.version ).add( " from " ).add( info.lastupdate );
    }

    return dbstr;
}


// CRSInfoList

uiString Coords::CRSInfoList::getDispString( int idx ) const
{
    return ::toUiString( "[%1:%2] %3" ).arg( authName(idx) )
				       .arg( authCode(idx) )
				       .arg( name(idx) );
}


uiString Coords::CRSInfoList::getDescString( int idx ) const
{
    BufferString areastr( areaName(idx) );
    BufferString areapretty;
    int cidx = 1;
    while ( cidx<areastr.size()-1 )
    {
	const char c = areastr[cidx++];
	if ( c == ';' || c == '.' || c == ',' )
	{
	    BufferString segment( areastr );
	    segment[cidx] = '\0';
	    segment.trimBlanks();
	    areapretty.addTab().add( segment ).addNewLine();
	    areastr = BufferString( areastr.getCStr() + cidx );
	    cidx = 1;
	}
    }

    areastr.trimBlanks();
    if ( !areastr.isEmpty() )
	areapretty.addTab().add( areastr ).addNewLine();

    return ::toUiString( "Authority:\t%1\nCode:\t%2\nName:\t%3\n"
			 "Projection method:\t%4\nArea of use:\t%5\n" )
			 .arg( authName(idx) ).arg( authCode(idx) )
			 .arg( name(idx) ).arg( projMethod(idx) )
			 .arg( areapretty );
}


// CRSInfoTableModel

static const int sAuthCol	= 0;
static const int sCodeCol	= 1;
static const int sNameCol	= 2;
static const int sProjCol	= 3;
static const int sAreaCol	= 4;


Coords::CRSInfoTableModel::CRSInfoTableModel( const CRSInfoList& crslist )
    : TableModel()
    , crslist_(crslist)
{
}


Coords::CRSInfoTableModel::~CRSInfoTableModel()
{
}


int Coords::CRSInfoTableModel::nrRows() const
{
    return crslist_.size();
}


int Coords::CRSInfoTableModel::nrCols() const
{
    return 5;
}


int Coords::CRSInfoTableModel::flags( int row, int col ) const
{
    return ItemSelectable | ItemEnabled;
}


void Coords::CRSInfoTableModel::setCellData( int row, int col,
					      const CellData& )
{
}


TableModel::CellData Coords::CRSInfoTableModel::getCellData( int row,
							      int col ) const
{
    if ( row < 0 || row >= crslist_.size() )
	return CellData();

    if ( col == sAuthCol )
	return CellData( crslist_.authName(row) );
    if ( col == sCodeCol )
	return CellData( crslist_.authCode(row) );
    if ( col == sNameCol )
	return CellData( crslist_.name(row) );
    if ( col == sProjCol )
	return CellData( crslist_.projMethod(row) );
    if ( col == sAreaCol )
	return CellData( crslist_.areaName(row) );

    return CellData();
}


OD::Color Coords::CRSInfoTableModel::textColor( int row, int col ) const
{
    return OD::Color::Black();
}


OD::Color Coords::CRSInfoTableModel::cellColor( int row, int col ) const
{
    return row == curselidx_ ? OD::Color(150,255,150) : OD::Color::NoColor();
}


PixmapDesc Coords::CRSInfoTableModel::pixmap( int row, int col ) const
{
    return PixmapDesc();
}


uiString Coords::CRSInfoTableModel::headerText( int rowcol,
						 OD::Orientation orient ) const
{
    if ( orient == OD::Vertical )
	return toUiString( rowcol+1 );

    if ( rowcol == sAuthCol )
	return tr("Authority");
    if ( rowcol == sCodeCol )
	return tr("Code");
    if ( rowcol == sNameCol )
	return uiStrings::sName();
    if ( rowcol == sProjCol )
	return tr("Projection Method");
    if ( rowcol == sAreaCol )
	return tr("Area of use");

    return uiString::empty();
}


uiString Coords::CRSInfoTableModel::tooltip( int row, int col ) const
{
    if ( row < 0 || row >= crslist_.size() )
	return uiString::empty();

    if ( col == sAuthCol )
	return toUiString( crslist_.authName(row) );
    if ( col == sCodeCol )
	return toUiString( crslist_.authCode(row) );
    if ( col == sNameCol )
	return toUiString( crslist_.name(row) );
    if ( col == sProjCol )
	return toUiString( crslist_.projMethod(row) );
    if ( col == sAreaCol )
	return toUiString( crslist_.areaName(row) );

    return uiString::empty();
}


int Coords::CRSInfoTableModel::currentSelection() const
{
    return curselidx_;
}


void Coords::CRSInfoTableModel::setCurrentSelection( int idx )
{
    const int previdx = curselidx_;
    if ( previdx == idx )
	return;

    beginReset();
    curselidx_ = idx;
    endReset();
}
