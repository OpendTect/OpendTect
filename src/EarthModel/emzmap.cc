/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "emzmap.h"

#include "arrayndimpl.h"
#include "od_istream.h"
#include "posinfodetector.h"
#include "separstr.h"
#include "survinfo.h"
#include "unitofmeasure.h"

namespace EM
{

ZMapImporter::ZMapImporter( const char* fnm, bool useforsip )
    : Executor("Reading ZMap data")
    , fnm_(fnm)
    , posdetector_(*new PosInfo::Detector(false))
    , useforsip_(useforsip)
{
    msg_ = tr("Importing ZMap data");
    initHeader();
}


ZMapImporter::~ZMapImporter()
{
    delete istrm_;
    delete data_;
    delete &posdetector_;
}


void ZMapImporter::setCoordSystem( const Coords::CoordSystem* crs )
{
    coordsystem_ = crs;
}


void ZMapImporter::setUOM( const UnitOfMeasure* uom )
{
    uom_ = uom;
}


uiString ZMapImporter::uiNrDoneText() const
{
    return ParallelTask::sPosFinished();
}


bool ZMapImporter::initHeader()
{
    totalnr_ = 1; //In case of early return
    istrm_ = new od_istream( fnm_ );
    BufferString linestr;
    while( true ) // comments
    {
	istrm_->getLine( linestr );
	if ( linestr.isEmpty() || linestr[0]=='!' )
	    continue;

	break;
    }

// header line 1
    SeparString ss( linestr, ',' );
    if ( ss.size() != 3 )
	return false;

    nrnodesperline_ = toInt( ss[2] );

//header line 2
    istrm_->getLine( linestr );
    ss = linestr.buf();
    if ( ss.size() != 5 )
	return false;

    nrchars_ = toInt( ss[0] );
    undefval_ = toFloat( ss[1] );
    undeftxt_ = ss[2];
    nrdec_ = toInt( ss[3] );
    firstcol_ = toInt( ss[4] );

//header line 3
    istrm_->getLine( linestr );
    ss = linestr.buf();
    if ( ss.size() != 6 )
	return false;

    nrrows_ = toInt( ss[0] );
    nrcols_ = toInt( ss[1] );
    xmin_ = toDouble( ss[2] );
    xmax_ = toDouble( ss[3] );
    ymin_ = toDouble( ss[4] );
    ymax_ = toDouble( ss[5] );

//header line 4
    istrm_->getLine( linestr );

// end
    istrm_->getLine( linestr );

    totalnr_ = nrrows_ * nrcols_;
    return true;
}


void ZMapImporter::applyCRS()
{
    mincrd_ = Coord( xmin_, ymin_ );
    maxcrd_ = Coord( xmax_, ymax_ );

    ConstRefMan<Coords::CoordSystem> fromcrs = coordsystem_;
    ConstRefMan<Coords::CoordSystem> tocrs = SI().getCoordSystem();
    if ( fromcrs && tocrs && !useforsip_ )
    {
	mincrd_ = Coords::CoordSystem::convert( mincrd_, *fromcrs, *tocrs );
	maxcrd_ = Coords::CoordSystem::convert( maxcrd_, *fromcrs, *tocrs );
    }

    const Coord dcrd = maxcrd_ - mincrd_;
    dx_ = dcrd.x_ / (nrcols_-1);
    dy_ = dcrd.y_ / (nrrows_-1);
}


bool ZMapImporter::doPrepare( od_ostream* strm )
{
    if ( mIsUdf(nrrows_) || mIsUdf(nrcols_) )
    {
	msg_ = tr("Found invalid data in header");
	deleteAndNullPtr( istrm_ );
	return false;
    }

    delete data_;
    data_ = new Array2DImpl<float>( nrrows_, nrcols_ );
    data_->setAll( mUdf(float) );
    applyCRS();

    return Executor::doPrepare( strm );
}


int ZMapImporter::nextStep()
{
    BufferString buf;
    istrm_->getWord( buf );
    float zval = toFloat( buf );
    if ( !useforsip_ && (mIsUdf(zval) || mIsEqual(zval,undefval_,mDefEps)) )
	return ++nrdone_ >= totalnr_ ? Finished() : MoreToDo();

    if ( uom_ )
	zval = uom_->internalValue( zval );

    // From ZMap format description:
    // grid nodes are stored in column major order. The first column of
    // data is written first, starting at the upper left corner of the grid.
    const int row = (nrrows_-1) - (int)(nrdone_ % nrrows_);
    const int col = (int)(nrdone_ / nrrows_);
    data_->set( row, col, zval );

    Coord curcrd;
    curcrd.x_ = mincrd_.x_ + dx_*col;
    curcrd.y_ = mincrd_.y_ + dy_*row;
    const BinID curbid = useforsip_ ?
			 BinID( col+1, row+1 ) :
			 SI().transform( curcrd );
    posdetector_.add( curcrd, curbid );

    return ++nrdone_ >= totalnr_ ? Finished() : MoreToDo();
}


bool ZMapImporter::doFinish( bool success, od_ostream* strm )
{
    if ( success )
	posdetector_.finish();

    return Executor::doFinish( success, strm );
}


Coord ZMapImporter::minCoord() const
{ return mincrd_; }

Coord ZMapImporter::maxCoord() const
{ return maxcrd_; }

Coord ZMapImporter::step() const
{ return Coord( dx_, dy_ ); }


TrcKeySampling ZMapImporter::sampling() const
{
    TrcKeySampling tks( false );

    if ( useforsip_ ) // Can be imporoved
    {
	tks.start_ = tks.stop_ = tks.step_ = BinID::udf();
	return tks;
    }

    tks.include( TrcKey(SI().transform(mincrd_)) );
    tks.include( TrcKey(SI().transform(maxcrd_)) );
    tks.include( TrcKey(SI().transform(Coord(mincrd_.x_,maxcrd_.y_))) );
    tks.include( TrcKey(SI().transform(Coord(maxcrd_.x_,mincrd_.y_))) );
    tks.step_ = BinID( Math::Abs(posdetector_.step().inl()),
		       Math::Abs(posdetector_.step().crl()) );
    return tks;
}

} // namespace EM
