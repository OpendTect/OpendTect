/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "posinfodetector.h"

#include "binidsorting.h"
#include "iopar.h"
#include "posidxpair2coord.h"
#include "survinfo.h"
#include "uistrings.h"


PosInfo::Detector::Detector( const Setup& su )
    : setup_(su)
    , sorting_(*new BinIDSorting(su.is2d_))
    , sortanal_(0)
    , errmsg_(tr("No positions found"))
{
    reInit();
}

PosInfo::Detector::Detector( const Detector& oth )
    : setup_(oth.is2D())
    , sorting_(*new BinIDSorting(oth.is2D()))
    , sortanal_(0)
{
    *this = oth;
}


PosInfo::Detector::~Detector()
{
    delete sortanal_;
    deepErase( lds_ );
    delete &sorting_;
}


void PosInfo::Detector::reInit()
{
    delete sortanal_;
    sortanal_ = new BinIDSortingAnalyser( setup_.is2d_ );
    cbobuf_.erase();
    deepErase( lds_ );
    inlirreg_ = crlirreg_ = false;
    allstd_ = true;
    curline_ = curseg_ = -1;
    nrpos_ = nruniquepos_ = nroffsperpos_ = 0;
    offsrg_.start_ = offsrg_.stop_ = 0;
    firstduppos_.binid_.inl() = firstaltnroffs_.binid_.inl() = mUdf(int);
    mSetUdf(distrg_.start_); avgdist_ = 0;
    step_.inl() = step_.crl() = 1;
    azimuthrg_.set( 0, 0 );
}


PosInfo::Detector& PosInfo::Detector::operator =( const PosInfo::Detector& oth )
{
    if ( this == &oth )
	return *this;

    setup_ = oth.setup_;
    sorting_ = oth.sorting_;
    deepCopy( lds_, oth.lds_ );
    nruniquepos_ = oth.nruniquepos_;
    nrpos_ = oth.nrpos_;
    mincoord_ = oth.mincoord_;
    maxcoord_ = oth.maxcoord_;
    offsrg_ = oth.offsrg_;
    azimuthrg_ = oth.azimuthrg_;
    allstd_ = oth.allstd_;
    nroffsperpos_ = oth.nroffsperpos_;
    start_ = oth.start_;
    stop_ = oth.stop_;
    step_ = oth.step_;
    inlirreg_ = oth.inlirreg_;
    crlirreg_ = oth.crlirreg_;
    distrg_ = oth.distrg_;
    avgdist_ = oth.avgdist_;
    firstcbo_ = oth.firstcbo_;
    lastcbo_ = oth.lastcbo_;
    llnstart_ = oth.llnstart_;
    llnstop_ = oth.llnstop_;
    firstduppos_ = oth.firstduppos_;
    firstaltnroffs_ = oth.firstaltnroffs_;

    deleteAndNullPtr( sortanal_ );
    if ( oth.sortanal_ )
	sortanal_ = new BinIDSortingAnalyser( *oth.sortanal_ );
    cbobuf_ = oth.cbobuf_;
    curline_ = oth.curline_;
    curseg_ = oth.curseg_;
    curcbo_ = oth.curcbo_;
    prevcbo_ = oth.prevcbo_;
    curusrcbo_ = oth.curusrcbo_;
    prevusrcbo_ = oth.prevusrcbo_;
    curlnstart_ = oth.curlnstart_;
    nroffsthispos_ = oth.nroffsthispos_;
    errmsg_ = oth.errmsg_;

    return *this;
}


bool PosInfo::Detector::add( const Coord& c, const BinID& b )
{ return add( CrdBidOffs(c,b,0) ); }
bool PosInfo::Detector::add( const Coord& c, const BinID& b, float o )
{ return add( CrdBidOffs(c,b,o) ); }
bool PosInfo::Detector::add( const Coord& c, int nr )
{ return add( CrdBidOffs(c,BinID(1,nr),0) ); }
bool PosInfo::Detector::add( const Coord& c, int nr, float o )
{ return add( CrdBidOffs(c,BinID(1,nr),o) ); }


bool PosInfo::Detector::add( const Coord& c, const BinID& b, int nr, float o )
{ return add( c, b, nr, o, 0 ); }


bool PosInfo::Detector::add( const Coord& c, const BinID& b, int nr,
			     float o, float azim )
{
    CrdBidOffs cbo( c, b, o );
    cbo.azimuth_ = azim;
    if ( !setup_.isps_ )
	cbo.offset_ = cbo.azimuth_ = 0;
    if ( setup_.is2d_ )
	 { cbo.binid_.inl() = 1; cbo.binid_.crl() = nr; }
    return add( cbo );
}


bool PosInfo::Detector::finish()
{
    if ( sortanal_ && !applySortAnal() )
	return false;

    lastcbo_ = curcbo_;
    getBinIDRanges();
    step_.inl() = getStep(true);
    step_.crl() = getStep(false);
    avgdist_ /= nruniquepos_;

    // Get rid of 0 step (for segments with one position)
    const int nrstep = crlSorted() ? step_.inl() : step_.crl();
    for ( int iln=0; iln<lds_.size(); iln++ )
    {
	LineData& ld = *lds_[iln];
	for ( int iseg=0; iseg<ld.segments_.size(); iseg++ )
	{
	    int& curstep = ld.segments_[iseg].step_;
	    if ( curstep < 1 ) curstep = nrstep;
	}
    }

    return true;
}


void PosInfo::Detector::mergeResults( const PosInfo::Detector& oth )
{
    const StepInterval<int> inlrg = getRange( true );
    int nrnewpos = 0;
    for ( int idx=oth.lds_.size()-1; idx>=0; idx-- )
    {
	const LineData& othld = *(oth.lds_[idx]);
	if ( othld.linenr_ < inlrg.start_ )
	{
	    lds_.insertAt( new LineData(othld), 0 );
	    nrnewpos += othld.size(); continue;
	}
	else if ( othld.linenr_ > inlrg.stop_ )
	{
	    lds_.add( new LineData(othld) );
	    nrnewpos += othld.size(); continue;
	}

	for ( int lidx=0; lidx<lds_.size(); lidx++ )
	{
	    if ( lds_[lidx]->linenr_ < othld.linenr_ )
		continue;

	    if ( lds_[lidx]->linenr_ < othld.linenr_ )
	    {
		lds_.insertAt( new LineData(othld), lidx );
		nrnewpos += othld.size(); continue;
	    }

	    const int oldsize = lds_[lidx]->size();
	    lds_[lidx]->merge( othld, true );
	    nrnewpos += ( lds_[lidx]->size() - oldsize );
	}
    }

    if ( oth.firstcbo_.binid_.inl() < firstcbo_.binid_.inl()
	    || ( oth.firstcbo_.binid_.inl() == firstcbo_.binid_.inl()
		&& oth.firstcbo_.binid_.crl() < firstcbo_.binid_.crl() ) )
	firstcbo_ = oth.firstcbo_;

    if ( oth.lastcbo_.binid_.inl() > lastcbo_.binid_.inl()
	    || ( oth.lastcbo_.binid_.inl() == lastcbo_.binid_.inl()
		&& oth.lastcbo_.binid_.crl() > lastcbo_.binid_.crl() ) )
	lastcbo_ = oth.lastcbo_;

    allstd_ = allstd_ && oth.allstd_; // can be improved
    inlirreg_ = inlirreg_ || oth.inlirreg_;
    crlirreg_ = crlirreg_ || oth.crlirreg_;

#   define mChkMin(memb) if ( memb > oth.memb ) memb = oth.memb
#   define mChkMax(memb) if ( memb < oth.memb ) memb = oth.memb
    mChkMin(mincoord_.x_); mChkMin(mincoord_.y_);
    mChkMax(maxcoord_.x_); mChkMax(maxcoord_.y_);
    mChkMin(offsrg_.start_); mChkMax(offsrg_.stop_);
    mChkMin(azimuthrg_.start_); mChkMax(azimuthrg_.stop_);
    mChkMin(start_.inl()); mChkMin(start_.crl());
    mChkMax(stop_.inl()); mChkMax(stop_.crl());
    mChkMin(distrg_.start_); mChkMax(distrg_.stop_);

    const int mylen = llnstop_.binid_.inl() - llnstart_.binid_.inl();
    const int othlen = oth.llnstop_.binid_.inl() - oth.llnstart_.binid_.inl();
    if ( mylen < othlen )
	{ llnstart_ = oth.llnstart_; llnstop_ = oth.llnstop_; }

    if ( mIsUdf(firstduppos_.binid_.inl()) )
	firstduppos_ = oth.firstduppos_;
    if ( mIsUdf(firstaltnroffs_.binid_.inl()) )
	firstaltnroffs_ = oth.firstaltnroffs_;

    if ( nruniquepos_+oth.nruniquepos_ > 0 )
	avgdist_ = (avgdist_*nruniquepos_ + oth.avgdist_*oth.nruniquepos_)
		 / (nruniquepos_+oth.nruniquepos_);

    nrpos_ += nrnewpos;
    nruniquepos_ += nrnewpos; // can be improved.
}


void PosInfo::Detector::appendResults( const PosInfo::Detector& oth )
{
    deepAppend( lds_, oth.lds_ );
    lastcbo_ = oth.lastcbo_;

    // following can be improved, there may be a gap between the two 'blocks'
    allstd_ = allstd_ && oth.allstd_; // can be improved
    inlirreg_ = inlirreg_ || oth.inlirreg_;
    crlirreg_ = crlirreg_ || oth.crlirreg_;

#   define mChkMin(memb) if ( memb > oth.memb ) memb = oth.memb
#   define mChkMax(memb) if ( memb < oth.memb ) memb = oth.memb
    mChkMin(mincoord_.x_); mChkMin(mincoord_.y_);
    mChkMax(maxcoord_.x_); mChkMax(maxcoord_.y_);
    mChkMin(offsrg_.start_); mChkMax(offsrg_.stop_);
    mChkMin(azimuthrg_.start_); mChkMax(azimuthrg_.stop_);
    mChkMin(start_.inl()); mChkMin(start_.crl());
    mChkMax(stop_.inl()); mChkMax(stop_.crl());
    mChkMin(distrg_.start_); mChkMax(distrg_.stop_);

    const int mylen = llnstop_.binid_.inl() - llnstart_.binid_.inl();
    const int othlen = oth.llnstop_.binid_.inl() - oth.llnstart_.binid_.inl();
    if ( mylen < othlen )
	{ llnstart_ = oth.llnstart_; llnstop_ = oth.llnstop_; }

    if ( mIsUdf(firstduppos_.binid_.inl()) )
	firstduppos_ = oth.firstduppos_;
    if ( mIsUdf(firstaltnroffs_.binid_.inl()) )
	firstaltnroffs_ = oth.firstaltnroffs_;

    if ( nruniquepos_+oth.nruniquepos_ > 0 )
	avgdist_ = (avgdist_*nruniquepos_ + oth.avgdist_*oth.nruniquepos_)
		 / (nruniquepos_+oth.nruniquepos_);

    nrpos_ += oth.nrpos_;
    nruniquepos_ += oth.nruniquepos_;
}


bool PosInfo::Detector::crlSorted() const
{ return setup_.is2d_ ? false : !sorting_.inlSorted(); }

bool PosInfo::Detector::inlSorted() const
{ return setup_.is2d_ ? true : sorting_.inlSorted(); }


void PosInfo::Detector::getTrcKeySampling( TrcKeySampling& hs ) const
{ hs.start_ = start_; hs.stop_ = stop_; hs.step_ = step_; }

void PosInfo::Detector::getCubeData( PosInfo::CubeData& cd ) const
{
    deepErase( cd );
    if ( allstd_ )
    {
	for ( int idx=0; idx<lds_.size(); idx++ )
	    cd += new LineData( *lds_[idx] );
	return;
    }

    const bool swpd = crlSorted();
    const bool revln = !(swpd ? sorting_.inlUpward() : sorting_.crlUpward());
    const bool revnr = !(swpd ? sorting_.crlUpward() : sorting_.inlUpward());

    const int startln = revln ? lds_.size() - 1 : 0;
    const int stopln = revln ? -1 : lds_.size();
    const int stepln = revln ? -1 : 1;
    for ( int iln=startln; iln!=stopln; iln+=stepln )
    {
	const LineData& ld = *lds_[iln];
	LineData* newld = new LineData( sorting_.inlUpward()
				      ? ld.linenr_ : -ld.linenr_ );
	const int nrsegs = ld.segments_.size();
	const int startseg = revnr ? nrsegs - 1 : 0;
	const int stopseg = revnr ? -1 : nrsegs;
	const int stepseg = revnr ? -1 : 1;
	for ( int iseg=startseg; iseg!=stopseg; iseg+=stepseg )
	{
	    const LineData::Segment& seg = ld.segments_[iseg];
	    if ( !revnr )
		newld->segments_ += seg;
	    else
		newld->segments_ +=
		    LineData::Segment( -seg.stop_, -seg.start_, -seg.step_ );
	}
	cd += newld;
    }
}


uiString PosInfo::Detector::getSurvInfoWithMsg( TrcKeySampling& hs,
					        Coord crd[3] ) const
{
    if ( setup_.is2d_ )
    {
	if ( nruniquepos_ < 2 )
	    return uiStrings::phrCannotFind(tr("enough unique positions"));

	double grdsp = 4. * avgdist_;
	if ( grdsp < 50 ) grdsp = 50;

	const Coord cmin = minCoord();
	Coord cmax = maxCoord();
	const Coord delta( cmax.x_ - cmin.x_, cmax.y_ - cmin.y_ );
	const bool xisinl = delta.x_ > delta.y_;
	const Coord icdelta( xisinl ? delta.x_ : delta.y_,
			     xisinl ? delta.y_ : delta.x_ );
	int nrinl = (int)(icdelta.x_ / grdsp + 1.5);
	if ( nrinl < 3 ) nrinl = 3;
	int nrcrl = (int)(icdelta.y_ / grdsp + 1.5);
	if ( nrcrl < 3 ) nrcrl = 3;
	cmax = Coord( cmin.x_ + grdsp * ( (xisinl?nrinl:nrcrl) - 1 ),
		      cmin.y_ + grdsp * ( (xisinl?nrcrl:nrinl) - 1 ) );

	crd[0] = cmin;
	crd[1] = cmax;
	crd[2].x_ = xisinl ? cmin.x_ : cmax.x_;
	crd[2].y_ = xisinl ? cmax.y_ : cmin.y_;
	hs.start_.inl() = hs.start_.crl() = 10000;
	hs.step_.inl() = hs.step_.crl() = 1;
	hs.stop_.inl() = 10000 + nrinl - 1;
	hs.stop_.crl() = 10000 + nrcrl -1;
    }
    else
    {
	if ( nruniquepos_ < 3 )
	    return uiStrings::phrCannotFind(tr("enough unique positions"));

	hs.start_ = start_; hs.stop_ = stop_; hs.step_ = step_;

	if ( hs.start_.inl() == hs.stop_.inl() )
	    return tr("The input data contains only one in-line: %1")
		   .arg(hs.start_.inl());
	else if ( hs.start_.crl() == hs.stop_.crl() )
	    return tr("The input data contains only one cross-line: %1")
		   .arg(hs.start_.crl());

	const CrdBidOffs llnstart( userCBO(llnstart_) );
	const CrdBidOffs llnstop( userCBO(llnstop_) );
	const CrdBidOffs firstcbo( userCBO(firstcbo_) );
	const CrdBidOffs lastcbo( userCBO(lastcbo_) );

	const uiString noinfomsg = tr("The input data does not contain the "
		"required information\nto establish a relation between the "
		"inline/crossline system and the coordinates.");

	Pos::IdxPair2Coord b2c;
	if ( inlSorted() )
	{
	    const CrdBidOffs& usecbo(
		      abs(firstcbo.binid_.inl()-llnstart.binid_.inl())
		    < abs(lastcbo.binid_.inl()-llnstart.binid_.inl())
		    ? lastcbo : firstcbo );
	    Coord c[3]; BinID b[2];
	    c[0] = llnstart.coord_;	b[0] = llnstart.binid_;
	    c[2] = llnstop.coord_;
	    c[1] = usecbo.coord_;	b[1] = usecbo.binid_;

	    if ( !b2c.set3Pts(c[0],c[1],c[2],b[0],b[1],llnstop.binid_.crl()) )
		return noinfomsg;
	}
	else
	{
	    const CrdBidOffs& usecbo(
		      abs(firstcbo.binid_.crl()-llnstart.binid_.crl())
		    < abs(lastcbo.binid_.crl()-llnstart.binid_.crl())
		    ? lastcbo : firstcbo );
	    const BinID& b0 = llnstart.binid_;
	    const BinID& b1 = llnstop.binid_;
	    const BinID& b2 = usecbo.binid_;
	    const double rowd = b1.inl() - b0.inl();
	    const double cold = b2.crl() - b0.crl();
	    if ( mIsZero(rowd,0.1) || mIsZero(cold,0.1) )
		return noinfomsg;

	    const Coord& c0 = llnstart.coord_;
	    const Coord& c1 = llnstop.coord_;
	    const Coord& c2 = usecbo.coord_;
	    const Coord rowvec( (c1.x_-c0.x_)/rowd, (c1.y_-c0.y_)/rowd );
	    const double rowdiff = b2.inl() - b0.inl();
	    const Coord colvec(
		    ((c2.x_-c0.x_) - rowvec.x_*rowdiff) / cold,
		    ((c2.y_-c0.y_) - rowvec.y_*rowdiff) / cold );
	    const Coord c2onrow0( c0.x_ + colvec.x_*cold,
				  c0.y_ + colvec.y_*cold );
	    if ( !b2c.set3Pts(c0,c1,c2onrow0,b0,b1,b2.crl()) )
		return noinfomsg;
	}

	// what coords would have been on the corners
	crd[0] = b2c.transform( hs.start_ );
	crd[1] = b2c.transform( hs.stop_ );
	crd[2] = b2c.transform( BinID(hs.start_.inl(),hs.stop_.crl()) );
    }

    return uiString::empty();
}


bool PosInfo::Detector::add( const PosInfo::CrdBidOffs& cbo )
{
    if ( !sortanal_ )
	return addNext( cbo );

    cbobuf_ += cbo;
    if ( !sortanal_->add(cbo.binid_) )
	return true;

    if ( setup_.reqsorting_ && sortanal_->errMsg().isSet() )
    {
	sortanal_->errMsg();
	return false;
    }

    return applySortAnal();
}


StepInterval<int> PosInfo::Detector::getRange( bool inldir ) const
{
    return inldir ? StepInterval<int>( start_.inl(), stop_.inl(), step_.inl() )
		  : StepInterval<int>( start_.crl(), stop_.crl(), step_.crl() );
}


bool PosInfo::Detector::applySortAnal()
{
    sorting_ = sortanal_->getSorting();
    delete sortanal_; sortanal_ = 0;
    allstd_ = sorting_.crlUpward();
    if ( !setup_.is2d_ )
	allstd_ = allstd_ && sorting_.inlUpward() && inlSorted();

    if ( cbobuf_.size() )
	addFirst( cbobuf_[0] );
    else
	return false;

    for ( int idx=1; idx<cbobuf_.size(); idx++ )
	addNext( cbobuf_[idx] );

    cbobuf_.erase();
    return true;
}


void PosInfo::Detector::addFirst( const PosInfo::CrdBidOffs& cbo )
{
    curusrcbo_ = cbo;
    setCur( cbo );
    firstcbo_ = prevcbo_ = curcbo_;
    llnstart_ = llnstop_ = curlnstart_ = curcbo_;
    mincoord_.x_ = maxcoord_.x_ = curcbo_.coord_.x_;
    mincoord_.y_ = maxcoord_.y_ = curcbo_.coord_.y_;
    if ( setup_.isps_ )
    {
	offsrg_.start_ = offsrg_.stop_ = cbo.offset_;
	azimuthrg_.start_ = azimuthrg_.stop_ = cbo.azimuth_;
    }

    nrpos_ = nruniquepos_ = nroffsthispos_ = 1;
    addLine();
    errmsg_ = uiString::emptyString();
}


uiString PosInfo::Detector::createPositionString(
			const PosInfo::CrdBidOffs& cbo ) const
{
    uiString ret = uiString(tr( "%1 %2%3" ))
	.arg( setup_.is2d_ ? tr("trace number") : tr("position") )
	.arg( cbo.binid_.toString(setup_.is2d_) )
	.arg( setup_.isps_ ? tr( " (offset %1)" ).arg( cbo.offset_ )
			   : uiString::emptyString() );
    return ret;
}


bool PosInfo::Detector::addNext( const PosInfo::CrdBidOffs& cbo )
{
    bool rv = true;

    if ( setup_.reqsorting_
      && !sorting_.isValid(prevusrcbo_.binid_,cbo.binid_) )
    {
	errmsg_ = tr("Sorting inconsistency at %1.\nLast valid sorting '%2'"
		     "\nThe previous position was %3")
		.arg( createPositionString( cbo ) )
		.arg( sorting_.description())
		.arg( createPositionString( prevusrcbo_ ));
	rv = false;
    }

    setCur( cbo );
    addPos();

    if ( curcbo_.coord_.x_ < mincoord_.x_ ) mincoord_.x_ = curcbo_.coord_.x_;
    if ( curcbo_.coord_.x_ > maxcoord_.x_ ) maxcoord_.x_ = curcbo_.coord_.x_;
    if ( curcbo_.coord_.y_ < mincoord_.y_ ) mincoord_.y_ = curcbo_.coord_.y_;
    if ( curcbo_.coord_.y_ > maxcoord_.y_ ) maxcoord_.y_ = curcbo_.coord_.y_;
    if ( setup_.isps_ )
    {
	offsrg_.include( cbo.offset_, false );
	azimuthrg_.include( cbo.azimuth_, false );
    }

    return rv;
}


#define mDefCurLineAndSegment \
    PosInfo::LineData& curline = *lds_[curline_]; \
    PosInfo::LineData::Segment& curseg = curline.segments_[curseg_]

void PosInfo::Detector::addLine()
{
    if ( curline_ > -1 )
    {
	double distsq = curlnstart_.coord_.sqDistTo( prevcbo_.coord_ );
	if ( distsq > llnstart_.coord_.sqDistTo( llnstop_.coord_ ) )
	    { llnstart_ = curlnstart_; llnstop_ = prevcbo_; }
    }

    lds_ += new PosInfo::LineData( curcbo_.binid_.inl() );
    curline_ = lds_.size() - 1;
    lds_[curline_]->segments_ += PosInfo::LineData::Segment(
				curcbo_.binid_.crl(), curcbo_.binid_.crl(), 0 );
    curseg_ = 0;
    curlnstart_ = curcbo_;
    nroffsthispos_ = 1;
}


void PosInfo::Detector::addPos()
{
    nrpos_++;
    if ( prevcbo_.binid_.inl() != curcbo_.binid_.inl() )
	{ addLine(); nruniquepos_++; return; }

    mDefCurLineAndSegment;
    int stp = curcbo_.binid_.crl() - prevcbo_.binid_.crl();
    if ( stp == 0 )
    {
	if ( setup_.isps_ )
	    nroffsthispos_++;
	else if ( mIsUdf(firstduppos_.binid_.inl()) )
	    firstduppos_ = curcbo_;
    }
    else
    {
	nruniquepos_++;
	if ( setup_.isps_ )
	{
	    if ( nroffsperpos_ < 1 )
		nroffsperpos_ = nroffsthispos_;
	    else if ( nroffsperpos_ != nroffsthispos_
		   && mIsUdf(firstaltnroffs_.binid_.inl()) )
		firstaltnroffs_ = curcbo_;
	    nroffsthispos_ = 1;
	}

	if ( curseg.step_ && stp != curseg.step_ )
	{
	    curline.segments_ += PosInfo::LineData::Segment(
				curcbo_.binid_.crl(), curcbo_.binid_.crl(), 0 );
	    curseg_++;
	}
	else
	{
	    curseg.stop_ = curcbo_.binid_.crl();
	    if ( curseg.step_ == 0 )
		curseg.step_ = curseg.stop_ - curseg.start_;
	}

	if ( setup_.is2d_ )
	{
	    const float dist = (float)curcbo_.coord_.distTo( prevcbo_.coord_ );
	    if ( mIsUdf(distrg_.start_) )
		distrg_.start_ = distrg_.stop_ = dist;
	    else
		distrg_.include( dist );
	    avgdist_ += dist;
	}
    }
}


void PosInfo::Detector::setCur( const PosInfo::CrdBidOffs& cbo )
{
    prevcbo_ = curcbo_;
    prevusrcbo_ = curusrcbo_;
    curusrcbo_ = cbo;
    curcbo_ = workCBO( curusrcbo_ );
}


void PosInfo::Detector::getBinIDRanges()
{
    Interval<int> inlrg( firstcbo_.binid_.inl(), firstcbo_.binid_.inl() );
    Interval<int> crlrg( firstcbo_.binid_.crl(), firstcbo_.binid_.crl() );
    int lnstep=mUdf(int), trcstep=mUdf(int);
    for ( int iln=0; iln<lds_.size(); iln++ )
    {
	const LineData& ld = *lds_[iln];
	inlrg.include( ld.linenr_ );
	if ( iln == 0 )
	    trcstep = ld.segments_[0].step_;

	const int nrseg = ld.segments_.size();
	if ( nrseg > 1 ) crlirreg_ = true;
	for ( int iseg=0; iseg<nrseg; iseg++ )
	{
	    const LineData::Segment& seg = ld.segments_[iseg];
	    crlrg.include( seg.start_ );
	    crlrg.include( seg.stop_ );
	    if ( seg.step_ != trcstep )
		crlirreg_ = true;
	}

	if ( iln == 1 )
	    lnstep = ld.linenr_ - lds_[0]->linenr_;
	else if ( iln > 1 && ld.linenr_ - lds_[iln-1]->linenr_ != lnstep )
	    inlirreg_ = true;
    }

    if ( crlSorted() )
    {
	Swap( inlrg, crlrg );
	Swap( inlirreg_, crlirreg_ );
    }
    if ( !sorting_.inlUpward() )
    {
	inlrg.start_ = -inlrg.start_; inlrg.stop_ = -inlrg.stop_;
	Swap( inlrg.start_, inlrg.stop_ );
    }
    if ( !sorting_.crlUpward() )
    {
	crlrg.start_ = -crlrg.start_; crlrg.stop_ = -crlrg.stop_;
	Swap( crlrg.start_, crlrg.stop_ );
    }

    start_.inl() = inlrg.start_; start_.crl() = crlrg.start_;
    stop_.inl() = inlrg.stop_; stop_.crl() = crlrg.stop_;
}


int PosInfo::Detector::getRawStep( bool inldir, bool retpositive ) const
{
    const bool swpd = crlSorted();
    const bool lndir = swpd ? !inldir : inldir;

    int stp = mUdf(int);
    for ( int iln=(lndir?1:0); iln<lds_.size(); iln++ )
    {
	const LineData& ld = *lds_[iln];
	if ( lndir )
	{
	    const int diff = ld.linenr_ - lds_[iln-1]->linenr_;
	    stp = mIsUdf(stp) ? diff : Math::HCFOf(stp,diff);
	}
	else
	{
	    for ( int iseg=0; iseg<ld.segments_.size(); iseg++ )
	    {
		const int curstep = ld.segments_[iseg].step_;
		if ( curstep && curstep < stp )
		    stp = mIsUdf(stp) ? curstep : Math::HCFOf(stp,curstep);
	    }
	}
    }

    if ( retpositive )
	return stp < 0 ? -stp : stp;

    const bool revln = !(swpd ? sorting_.inlUpward() : sorting_.crlUpward());
    const bool revnr = !(swpd ? sorting_.crlUpward() : sorting_.inlUpward());
    const bool isrev = lndir ? revln : revnr;
    return isrev ? -stp : stp;
}


bool PosInfo::Detector::haveStep( bool inldir ) const
{
    return !mIsUdf( getRawStep(inldir,true) );
}


int PosInfo::Detector::getStep( bool inldir ) const

{
    int stp = getRawStep( inldir, false );
    if ( mIsUdf(stp) ) stp = 1;
    else if ( mIsUdf(-stp) ) stp = -1;
    return stp;
}


PosInfo::CrdBidOffs PosInfo::Detector::workCBO(
			const PosInfo::CrdBidOffs& usrcbo ) const
{
    PosInfo::CrdBidOffs workcbo( usrcbo );
    if ( setup_.is2d_ ) workcbo.binid_.inl() = 1;
    if ( allstd_ ) return workcbo;

    if ( setup_.is2d_ )
	workcbo.binid_.crl() = -workcbo.binid_.crl();
    else
    {
	if ( !sorting_.inlUpward() )
	    workcbo.binid_.inl() = -workcbo.binid_.inl();
	if ( !sorting_.crlUpward() )
	    workcbo.binid_.crl() = -workcbo.binid_.crl();
	if ( !inlSorted() )
	    Swap( workcbo.binid_.inl(), workcbo.binid_.crl() );
    }

    return workcbo;
}


PosInfo::CrdBidOffs PosInfo::Detector::userCBO(
			const PosInfo::CrdBidOffs& internalcbo ) const
{
    if ( allstd_ ) return internalcbo;

    PosInfo::CrdBidOffs usrcbo( internalcbo );

    if ( setup_.is2d_ )
	usrcbo.binid_.crl() = -usrcbo.binid_.crl();
    else
    {
	if ( !inlSorted() )
	    Swap( usrcbo.binid_.inl(), usrcbo.binid_.crl() );
	if ( !sorting_.crlUpward() )
	    usrcbo.binid_.crl() = -usrcbo.binid_.crl();
	if ( !sorting_.inlUpward() )
	    usrcbo.binid_.inl() = -usrcbo.binid_.inl();
    }

    return usrcbo;
}


template <class T>
static BufferString getRangeStr( T start, T stop, int nrdec )
{
    BufferString ret;
    T diff = stop - start;
    if ( mIsZero(diff,0.0001) )
	ret.add( toString(start,0,'f',nrdec) ).add( " [all equal]" );
    else
    {
	if ( diff < 0 )
	    diff = -diff;

	ret.add( toString(start,0,'f',nrdec) ).add(" - ")
	   .add( toString(stop,0,'f',nrdec) )
	   .add( " (d=" ).add( toString(diff,0,'f',nrdec) ).add( ")" );
    }
    return ret;
}


template <class T>
static BufferString getStepRangeStr( T start, T stop, T step )
{
    BufferString ret;
    T diff = stop - start;
    if ( diff < 0 ) diff = -diff;
    if ( diff == 0 )
	{ ret = start; ret += " [all equal]"; }
    else
    {
	ret = start; ret += " - "; ret += stop;
	ret += " [step="; ret += step; ret += "]";
    }
    return ret;
}


void PosInfo::Detector::report( StringPairSet& report ) const
{
    if ( setup_.reqsorting_ )
    {
	BufferString sortdesc( errmsg_.getFullString() );

	if ( sortdesc.isEmpty() )
	    sortdesc = sorting_.description();

	report.add( "Sorting", sortdesc );
    }

    report.add( "Total number of positions", nrpos_ );
    report.add( "Number of unique positions", nruniquepos_ );
    report.add( "X-Coordinate range",
		getRangeStr(mincoord_.x_,maxcoord_.x_,SI().nrXYDecimals()) );
    report.add( "Y-Coordinate range",
		getRangeStr(mincoord_.y_,maxcoord_.y_,SI().nrXYDecimals()) );

    if ( setup_.is2d_ )
    {
	report.add( "Trace numbers",
		 getStepRangeStr(start_.crl(),stop_.crl(),step_.crl()) );
	report.add( setup_.isps_ ? "Distance range between gathers"
			: "Trace distance range", distrg_ );
	report.add( setup_.isps_ ? "Average gather distance"
			: "Average trace distance", avgdist_ );
	report.addYN( "Gaps in trace numbers", crlirreg_ );
    }
    else
    {
	report.add( "In-lines",
		getStepRangeStr(start_.inl(),stop_.inl(),step_.inl()) );
	report.add( "Cross-lines",
		getStepRangeStr(start_.crl(),stop_.crl(),step_.crl()));
	report.addYN( "Gaps in in-lines", inlirreg_ );
	report.addYN( "Gaps in cross-lines", crlirreg_ );
    }

    if ( setup_.isps_ )
    {
	report.add( "Offsets", getRangeStr(offsrg_.start_,offsrg_.stop_,2) );
	report.add( "Azimuths",
		    getRangeStr(azimuthrg_.start_,azimuthrg_.stop_,2) );
	if ( mIsUdf(firstaltnroffs_.binid_.inl()) )
	    report.add( "Number of traces per gather", nroffsperpos_ );
	else
	{
	    report.addYN( "Varying traces/gather", true );
	    const char* varstr = "First different traces/gather at";
	    const CrdBidOffs fao( userCBO(firstaltnroffs_) );
	    if ( setup_.is2d_ )
		report.add( varstr, fao.binid_.crl() );
	    else
		report.add( varstr, fao.binid_.toString() );
	}
    }
    else
    {
	if ( mIsUdf(firstduppos_.binid_.inl()) )
	    report.add( "Duplicate positions", "None" );
	else
	{
	    const char* fdupstr = "First duplicate position at";
	    const CrdBidOffs fdp( userCBO(firstduppos_) );
	    if ( setup_.is2d_ )
		report.add( fdupstr, fdp.binid_.crl() );
	    else
		report.add( fdupstr, fdp.binid_.toString() );
	}
    }
}


void PosInfo::Detector::report( IOPar& iop ) const
{
    if ( setup_.reqsorting_ )
    {
	BufferString sortdesc( errmsg_.getFullString() );

	if ( sortdesc.isEmpty() )
	    sortdesc = sorting_.description();


	 iop.add( "Sorting", sortdesc );
    }

    iop.set( "Total number of positions", nrpos_ );
    iop.set( "Number of unique positions", nruniquepos_ );
    iop.set( "X-Coordinate range", getRangeStr(mincoord_.x_,maxcoord_.x_,
					       SI().nrXYDecimals()) );
    iop.set( "Y-Coordinate range", getRangeStr(mincoord_.y_,maxcoord_.y_,
					      SI().nrXYDecimals()) );
    if ( setup_.is2d_ )
    {
	iop.set( "Trace numbers",
		 getStepRangeStr(start_.crl(),stop_.crl(),step_.crl()) );
	iop.set( setup_.isps_ ? "Distance range between gathers"
			: "Trace distance range", distrg_ );
	iop.set( setup_.isps_ ? "Average gather distance"
			: "Average trace distance", avgdist_ );
	iop.setYN( "Gaps in trace numbers", crlirreg_ );
    }
    else
    {
	iop.set( "In-lines",
		getStepRangeStr(start_.inl(),stop_.inl(),step_.inl()) );
	iop.set( "Cross-lines",
		getStepRangeStr(start_.crl(),stop_.crl(),step_.crl()));
	iop.setYN( "Gaps in in-lines", inlirreg_ );
	iop.setYN( "Gaps in cross-lines", crlirreg_ );
    }
    if ( setup_.isps_ )
    {
	iop.set( "Offsets", getRangeStr(offsrg_.start_,offsrg_.stop_,2) );
	iop.set( "Azimuths", getRangeStr(azimuthrg_.start_,azimuthrg_.stop_,2));
	if ( mIsUdf(firstaltnroffs_.binid_.inl()) )
	    iop.set( "Number of traces per gather", nroffsperpos_ );
	else
	{
	    iop.setYN( "Varying traces/gather", true );
	    const char* varstr = "First different traces/gather at";
	    const CrdBidOffs fao( userCBO(firstaltnroffs_) );
	    if ( setup_.is2d_ )
		iop.set( varstr, fao.binid_.crl() );
	    else
		iop.set( varstr, fao.binid_.toString() );
	}
    }
    else
    {
	if ( mIsUdf(firstduppos_.binid_.inl()) )
	    iop.set( "Duplicate positions", "None" );
	else
	{
	    const char* fdupstr = "First duplicate position at";
	    const CrdBidOffs fdp( userCBO(firstduppos_) );
	    if ( setup_.is2d_ )
		iop.set( fdupstr, fdp.binid_.crl() );
	    else
		iop.set( fdupstr, fdp.binid_.toString() );
	}
    }
}
