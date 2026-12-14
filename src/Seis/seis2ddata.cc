/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "seis2ddata.h"

#include "binidvalset.h"
#include "keystrs.h"
#include "linesetposinfo.h"
#include "plfdefs.h"
#include "seis2dlineio.h"
#include "seisbuf.h"
#include "seisioobjinfo.h"
#include "survgeom2d.h"
#include "survgeom.h"
#include "survinfo.h"


Seis2DDataSet::Seis2DDataSet( const IOObj& ioobj )
    : NamedObject(ioobj.name())
    , ioobj_(*ioobj.clone())
{
    ioobj.pars().get( sKey::Type(), datatype_ );
    init();
}


Seis2DDataSet::Seis2DDataSet( const Seis2DDataSet& s2dds )
    : NamedObject(s2dds.name())
    , ioobj_(*s2dds.ioobj_.clone())
    , datatype_(s2dds.dataType())
{
    init();
}


Seis2DDataSet::~Seis2DDataSet()
{
    delete &ioobj_;
}


void Seis2DDataSet::init()
{
    readonly_ = false;
    const BufferString typestr = ioobj_.translator();

    geomids_.erase();
    liop_ = S2DLIOPF().provider( typestr.buf() );
    if ( !liop_ )
    {
	// Legacy plug
mStartAllowDeprecatedSection
	const ObjectSet<Seis2DLineIOProvider>& liops = S2DLIOPs();
mStopAllowDeprecatedSection
	for ( const auto* liop : liops )
	{
	    if ( typestr == liop->type() )
	    {
		liop_ = const_cast<Seis2DLineIOProvider*>( liop );
		break;
	    }
	}
    }

    if ( liop_ )
	liop_->getGeomIDs( ioobj_, geomids_ );
}


const char* Seis2DDataSet::type() const
{
    return liop_ ? liop_->type() : ioobj_.translator();
}


bool Seis2DDataSet::isEmpty() const
{
    return !nrLines();
}


const char* Seis2DDataSet::lineName( int idx ) const
{
    return Survey::GM().getName( geomID(idx) );
}


Pos::GeomID Seis2DDataSet::geomID( int idx ) const
{
    return geomids_.validIdx(idx) ? geomids_[idx] : Pos::GeomID::udf();
}


int Seis2DDataSet::indexOf( Pos::GeomID geomid ) const
{
    return geomids_.indexOf( geomid );
}


int Seis2DDataSet::indexOf( const char* linename ) const
{
    const Pos::GeomID geomid = Survey::GM().getGeomID( linename );
    return indexOf( geomid );
}

bool Seis2DDataSet::isPresent( Pos::GeomID geomid ) const
{
    return indexOf( geomid ) >= 0;
}

bool Seis2DDataSet::isPresent( const char* linename ) const
{
    return indexOf( linename ) >= 0;
}

bool Seis2DDataSet::getGeometry( Pos::GeomID geomid,
				 PosInfo::Line2DData& geom ) const
{
    if ( !liop_ )
    {
	ErrMsg("No suitable 2D line information object found");
	return false;
    }

    if ( !isPresent(geomid) )
    {
	ErrMsg("Requested line not found in Dataset");
	return false;
    }

    return liop_->getGeometry( ioobj_, geomid, geom );
}


void Seis2DDataSet::getLineNames( BufferStringSet& nms ) const
{
    nms.erase();
    for ( int idx=0; idx<nrLines(); idx++ )
	nms.add( lineName(idx) );
}


void Seis2DDataSet::getGeomIDs( TypeSet<Pos::GeomID>& geomids ) const
{
    geomids = geomids_;
}


Executor* Seis2DDataSet::lineFetcher( Pos::GeomID geomid, SeisTrcBuf& tbuf,
				      int ntps, const Seis::SelData* sd ) const
{
    if ( !liop_ )
    {
	ErrMsg("No suitable 2D line extraction object found");
	return nullptr;
    }

    if ( !isPresent(geomid) )
    {
	ErrMsg("Requested line not found in Dataset");
	return nullptr;
    }

    Executor* fetcher = liop_->getFetcher( ioobj_, geomid, tbuf, ntps, sd );
    auto* getter = dynamic_cast<Seis2DLineGetter*>(fetcher);
    const SeisTrcTranslator* trl = getter ? getter->translator() : nullptr;
    if ( trl )
    {
	if ( trl->curGeomID() != geomid )
	{
	    pErrMsg("Should not happen");
	    const_cast<SeisTrcTranslator*>(trl)->setCurGeomID( geomid );
	}
    }

    return fetcher;
}


Seis2DLinePutter* Seis2DDataSet::linePutter( Pos::GeomID newgeomid )
{
    if ( !liop_ )
    {
	ErrMsg("No suitable 2D line creation object found");
	return nullptr;
    }

    if ( !isPresent(newgeomid) )
    {
	if ( !readonly_ )
	    geomids_ += newgeomid;
	else
	{
	    BufferString msg( "Read-only Dataset chg req: " );
	    msg += Survey::GM().getName(newgeomid); msg += " not yet in set ";
	    msg += name();
	    pErrMsg( msg );
	    return nullptr;
	}
    }

    return liop_->getPutter( ioobj_, newgeomid );
}


bool Seis2DDataSet::isEmpty( Pos::GeomID geomid ) const
{
    return liop_ ? liop_->isEmpty( ioobj_, geomid ) : true;
}


bool Seis2DDataSet::remove( Pos::GeomID geomid )
{
    if ( readonly_ || !liop_ || !isPresent(geomid) )
	return false;

    liop_->removeImpl( ioobj_, geomid );
    geomids_ -= geomid;
    return true;
}


bool Seis2DDataSet::rename( const char* newname )
{
    return liop_ && liop_->renameImpl( ioobj_, newname );
}


bool Seis2DDataSet::getTxtInfo( Pos::GeomID geomid, BufferString& uinf,
				BufferString& stdinf ) const
{
    return liop_ && liop_->getTxtInfo( ioobj_, geomid, uinf, stdinf );
}


bool Seis2DDataSet::getRanges( Pos::GeomID geomid, StepInterval<int>& sii,
			       StepInterval<float>& sif ) const
{
    return liop_ && liop_->getRanges( ioobj_, geomid, sii, sif );
}


bool Seis2DDataSet::haveMatch( Pos::GeomID geomid,
			       const BinIDValueSet& bivs ) const
{
    const Survey::Geometry* geometry = Survey::GM().getGeometry( geomid );
    mDynamicCastGet( const Survey::Geometry2D*, geom2d, geometry )
    if ( !geom2d )
	return false;

    const PosInfo::Line2DData& geom = geom2d->data();
    for ( int idx=0; idx<geom.positions().size(); idx++ )
    {
	const BinID postocheck =
	    bivs.is2D() ? BinID( geomid.asInt(), geom.positions()[idx].nr_ )
	    		: SI().transform( geom.positions()[idx].coord_ );
	if ( bivs.includes(postocheck) )
	    return true;
    }

    return false;
}


void Seis2DDataSet::getDataSetsOnLine( const char* lnm, BufferStringSet& ds )
{
    Seis2DDataSet::getDataSetsOnLine( Survey::GM().getGeomID(lnm), ds );
}


void Seis2DDataSet::getDataSetsOnLine( Pos::GeomID geomid,
				       BufferStringSet& ds )
{
    SeisIOObjInfo::getDataSetNamesForLine( geomid, ds );
}
