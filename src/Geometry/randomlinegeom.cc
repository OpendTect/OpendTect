/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "randomlinegeom.h"

#include "interpol1d.h"
#include "ioman.h"
#include "iopar.h"
#include "randomlinetr.h"
#include "survgeom3d.h"
#include "survinfo.h"
#include "trckeyzsampling.h"
#include "trigonometry.h"

namespace Geometry
{

RandomLine::RandomLine( const char* nm )
    : SharedObject(nm)
    , nameChanged(this)
    , nodeChanged(this)
    , zrangeChanged(this)
{
    assign( zrange_, SI().zRange(true) );

    mDefineStaticLocalObject( Threads::Atomic<od_uint16>, oid, (0) );
    id_.set( oid++ );

    RLM().add( this );
}


RandomLine::~RandomLine()
{
    RLM().remove( this );
    id_.set( RandomLineID::udf().asInt() );
}


int RandomLine::nrNodes() const
{
    return nodes_.size();
}


bool RandomLine::isEmpty() const
{
    return nodes_.isEmpty();
}


void RandomLine::setMultiID( const MultiID& mid )
{
    mid_ = mid;
    if ( !mid_.isUdf() )
	setName( IOM().nameOf(mid) );
}


int RandomLine::addNode( const BinID& bid )
{
    return addNode( SI().transform(bid) );
}


void RandomLine::insertNode( int idx, const BinID& bid )
{
    insertNode( idx, SI().transform(bid) );
}


void RandomLine::setName( const char* nm )
{
    NamedObject::setName( nm );
    nameChanged.trigger();
}


void RandomLine::setNodePosition( int idx, const BinID& bid, bool moving )
{
    setNodePosition( idx, SI().transform(bid), moving );
}


void RandomLine::setNodePositions( const TypeSet<BinID>& bids )
{
    while ( nrNodes() > bids.size() )
	removeNode( 0 );

    for ( int idx=0; idx<bids.size(); idx++ )
    {
	if ( idx<nrNodes() )
	    setNodePosition( idx, bids[idx], true );
	else
	    addNode( bids[idx] );
    }

    ChangeData cd( ChangeData::Moved, -1 );
    nodeChanged.trigger( cd );
}


void RandomLine::removeNode( int idx )
{
    nodes_.removeSingle( idx );
    ChangeData cd( ChangeData::Removed, idx );
    nodeChanged.trigger( cd );
}


void RandomLine::removeNode( const BinID& bid )
{
    const int idx = nodeIndex( bid );
    if ( nodes_.validIdx(idx) )
	removeNode( idx );
}


int RandomLine::nodeIndex( const BinID& bid ) const
{
    for ( int idx=0; idx<nodes_.size(); idx++ )
	if ( bid == nodePosition(idx) )
	    return idx;

    return -1;
}


BinID RandomLine::nodePosition( int idx ) const
{
    return SI().transform( nodes_[idx] );
}


void RandomLine::allNodePositions( TypeSet<BinID>& bids ) const
{
    bids.setEmpty();
    for ( auto& crd : nodes_ )
	bids += SI().transform( crd );
}


void RandomLine::allNodePositions( TypeSet<TrcKey>& tks ) const
{
    tks.setEmpty();
    for ( auto& crd : nodes_ )
	tks += TrcKey( SI().transform(crd) );
}


int RandomLine::addNode( const Coord& crd )
{
    nodes_ += crd;
    const int nodeidx = nodes_.size()-1;
    ChangeData cd( ChangeData::Added, nodeidx );
    nodeChanged.trigger( cd );
    return nodeidx;
}


void RandomLine::insertNode( int idx, const Coord& crd )
{
    nodes_.insert( idx, crd );
    ChangeData cd( ChangeData::Inserted, idx );
    nodeChanged.trigger( cd );
}


void RandomLine::setNodePosition( int idx, const Coord& crd, bool moving )
{
    if ( !nodes_.validIdx(idx) )
	return;

    nodes_[idx] = crd;
    ChangeData cd( moving ? ChangeData::Moving : ChangeData::Moved, idx );
    nodeChanged.trigger( cd );
}


void RandomLine::setNodePositions( const TypeSet<Coord>& crds )
{
    nodes_ = crds;
    ChangeData cd( ChangeData::Moved, -1 );
    nodeChanged.trigger( cd );
}


const Coord& RandomLine::nodeCoord( int idx ) const
{
    return nodes_[idx];
}


int RandomLine::nearestNode( const Coord& crd, double& dist ) const
{
    int nidx = -1;
    dist = mUdf(double);
    for ( int idx=0; idx<nodes_.size(); idx++ )
    {
	double curdist = nodes_[idx].sqHorDistTo( crd );
	if ( curdist < dist )
	{
	    dist = curdist;
	    nidx = idx;
	}
    }

    if ( !mIsUdf(dist) )
	dist = Math::Sqrt( dist );
    return nidx;
}


void RandomLine::allNodePositions( TypeSet<Coord>& crds ) const
{
    crds = nodes_;
}


void RandomLine::setZRange( const Interval<float>& zrg )
{
    zrange_ = zrg;
    zrangeChanged.trigger();
}


void RandomLine::limitTo( const TrcKeyZSampling& cs )
{
    if ( !is3D(cs.hsamp_.geomsystem_) )
	pErrMsg( "Limiting go range in different survey");

    if ( nrNodes() != 2 )
	return;

    zrange_.limitTo( cs.zsamp_ );
    const TrcKeySampling& hs = cs.hsamp_;
    const bool startin = hs.includes( nodePosition(0) );
    const bool stopin = hs.includes( nodePosition(1) );
    if ( startin && stopin )
	return;

    ConstRefMan<Survey::Geometry3D> geom =
				&Survey::Geometry3D::instance();

    Coord svert[4];
    svert[0] = geom->transform( hs.start_ );
    svert[1] = geom->transform( BinID(hs.start_.inl(),hs.stop_.crl()) );
    svert[2] = geom->transform( hs.stop_ );
    svert[3] = geom->transform( BinID(hs.stop_.inl(),hs.start_.crl()) );

    Line2 line( nodes_[0], nodes_[1] );
    TypeSet<Coord> points;
    for ( int idx=0; idx<4; idx++ )
    {
	Line2 bound( svert[idx], idx < 3 ? svert[idx+1] : svert[0] );
	Coord pt = line.intersection( bound );
        if ( !mIsUdf(pt.x_) && !mIsUdf(pt.y_) )
	    points += pt;
    }

    if ( !points.size() )
	nodes_.erase();
    else if ( points.size() == 1 )
	nodes_[startin ? 1 : 0] = points[0];
    else if ( nodes_[0].distTo(points[0]) < nodes_[0].distTo(points[1]) )
    {
	nodes_[0] = points[0];
	nodes_[1] = points[1];
    }
    else
    {
	nodes_[0] = points[1];
	nodes_[1] = points[0];
    }
}


Coord RandomLine::getNormal( const TrcKeySet& knots, const TrcKey& trcpos )
{
    const Coord poscrd = SI().transform( trcpos.position() );
    double minsqdist = mUdf(double);
    Coord linestart, linestop;
    for ( int idx=0; idx<knots.size()-1; idx++ )
    {
	const TrcKey& firstk = knots[idx];
	const TrcKey& secondtk = knots[idx+1];
	const BinID& firstbid = firstk.position();
	const BinID& secondbid = secondtk.position();
	Interval<int> inlrg( firstbid.inl(), secondbid.inl() );
	Interval<int> crlrg( firstbid.crl(), secondbid.crl() );
	if ( !inlrg.includes(trcpos.lineNr(),true) ||
	     !crlrg.includes(trcpos.trcNr(),true) )
	    continue;

	const Coord firstcrd = SI().transform( firstbid );
	const Coord secondcrd = SI().transform( secondbid );
	Line2 linesegment( firstcrd, secondcrd );
	const Coord closestcrd = linesegment.closestPoint( poscrd );
	const double sqdist = closestcrd.sqDistTo( poscrd );
	if ( minsqdist > sqdist )
	{
	    linestart = firstcrd;
	    linestop = secondcrd;
	    minsqdist = sqdist;
	}
    }

    const Coord dir = linestart - linestop;
    return Coord( dir.y_, -dir.x_ );
}


int RandomLine::getNearestPathPosIdx( const TrcKeySet& knots,
				      const TrcKeySet& path,
				      const TrcKey& trcpos )
{
    int posidx = path.indexOf( trcpos );
    if ( posidx>=0 )
	return posidx;

    const Coord poscrd = SI().transform( trcpos.position() );
    double minsqdist = mUdf(double);
    BinID linestart, linestop;
    int linestartidx, linestopidx;
    linestartidx = linestopidx = -1;
    TrcKey intsecpos;
    Line2 closestlineseg;
    for ( int idx=0; idx<knots.size()-1; idx++ )
    {
	const TrcKey& firsttk = knots[idx];
	const TrcKey& secondtk = knots[idx+1];
	const BinID& firstbid = firsttk.position();
	const BinID& secondbid = secondtk.position();
	Interval<int> inlrg( firstbid.inl(), secondbid.inl() );
	Interval<int> crlrg( firstbid.crl(), secondbid.crl() );
	if ( !inlrg.includes(trcpos.lineNr(),true) ||
	     !crlrg.includes(trcpos.trcNr(),true) )
	    continue;

	const Coord firstcrd = SI().transform( firstbid );
	const Coord secondcrd = SI().transform( secondbid );
	Line2 linesegment( firstcrd, secondcrd );
	const Coord closestcrd = linesegment.closestPoint( poscrd );
	const double sqdist = closestcrd.sqDistTo( poscrd );
	if ( minsqdist > sqdist )
	{
	    linestart = firstbid;
	    linestop = secondbid;
	    linestartidx = path.indexOf( firsttk );
	    linestopidx = path.indexOf( secondtk );
	    minsqdist = sqdist;
	    intsecpos = TrcKey( SI().transform(closestcrd) );
	    closestlineseg = linesegment;
	}
    }

    if ( linestopidx<0 )
	return -1;

    posidx = path.indexOf( intsecpos );
    if ( posidx>=0 )
	return posidx;

    const BinID& intsecbid = intsecpos.position();
    const float disttointsec = Math::Sqrt((float)linestart.sqDistTo(intsecbid));
    const float disttostop = Math::Sqrt( (float)linestart.sqDistTo(linestop) );
    const int nearestpathidx =
	linestartidx + mNINT32( (linestopidx-linestartidx) *
				(disttointsec/disttostop) );
    StepInterval<int> linesegrg( nearestpathidx-10, nearestpathidx+10, 1 );
    Interval<int> limitrg( 0, path.size() );
    linesegrg.limitTo( limitrg );
    minsqdist = mUdf(double);
    int nearestposidx = -1;
    for ( int ipath=linesegrg.start_; ipath<=linesegrg.stop_; ipath++ )
    {
	const BinID rdlpos = path[ipath].position();
	const double sqdist = sCast(double,rdlpos.sqDistTo( intsecbid ));
	if ( minsqdist > sqdist )
	{
	    minsqdist = sqdist;
	    nearestposidx = ipath;
	}
    }

    return nearestposidx;
}


void RandomLine::getPathBids( const TypeSet<BinID>& knots, TypeSet<BinID>& bids,
			      bool allowduplicate, TypeSet<int>* segments )
{
    TrcKeySet tkknots;
    for ( const auto& knot : knots )
	tkknots += TrcKey( knot );

    TrcKeySet tks;
    const DuplicateMode dupmode = allowduplicate ? AllDups : NoConsecutiveDups;
    getPathBids( tkknots, tks, dupmode, segments );
    for ( const auto& tk : tks )
	bids += tk.position();
}


void RandomLine::getPathBids( const TypeSet<BinID>& knots,
			      OD::GeomSystem gs,
			      TypeSet<BinID>& bids, bool allowduplicate,
			      TypeSet<int>* segments )
{
    TrcKeySet tkknots;
    for ( const auto& knot : knots )
	tkknots += TrcKey( gs, (const Pos::IdxPair&)knot );

    TrcKeySet tks;
    const DuplicateMode dupmode = allowduplicate ? AllDups : NoConsecutiveDups;
    getPathBids( tkknots, tks, dupmode, segments );
    for ( const auto& tk : tks )
	bids += tk.position();
}


void RandomLine::getPathBids( const TypeSet<BinID>& knots, OD::GeomSystem gs,
			      TypeSet<BinID>& bids, DuplicateMode duplicatemode,
			      TypeSet<int>* segments )
{
    TrcKeySet tkknots;
    for ( const auto& knot : knots )
	tkknots += TrcKey( gs, (const Pos::IdxPair&)knot );

    TrcKeySet tks;
    getPathBids( tkknots, tks, duplicatemode, segments );
    for ( const auto& tk : tks )
	bids += tk.position();
}


void RandomLine::getPathBids( const TrcKeySet& knots, TrcKeySet& tkpath,
			    DuplicateMode duplicatemode, TypeSet<int>* segments)
{
    if ( knots.isEmpty() )
	return;

    const TrcKey& firsttk = knots.first();
    const Survey::Geometry3D* geom3d = firsttk.geometry().as3D();
    if ( !geom3d )
	return;

    const TrcKeySampling& tks = geom3d->sampling().hsamp_;
    TypeSet<BinID> bids;
    for ( int idx=1; idx<knots.size(); idx++ )
    {
	BinID start = knots[idx-1].position();
	BinID stop = knots[idx].position();
	if ( start == stop )
	    continue;

	const int nrinl = int(abs(stop.inl()-start.inl()) / tks.step_.inl() +1);
	const int nrcrl = int(abs(stop.crl()-start.crl()) / tks.step_.crl() +1);
	bool inlwise = nrinl > nrcrl;
	int nrlines = inlwise ? nrinl : nrcrl;
	const char fastdim = inlwise ? 0 : 1;
	const char slowdim = inlwise ? 1 : 0;

	bool reverse = stop[fastdim] - start[fastdim] < 0;
	int step = geom3d->sampling().hsamp_.step_[fastdim];
	StepInterval<int> slowdimrg = inlwise ? tks.trcRange()
					      : tks.lineRange();
	if ( reverse )
	    step *= -1;

	for ( int idi=0; idi<nrlines; idi++ )
	{
	    BinID bid;
	    int bidx = start[fastdim] + idi*step;
	    float val = Interpolate::linear1D( (float)start[fastdim],
					      (float)start[slowdim],
					      (float)stop[fastdim],
					      (float)stop[slowdim],
					      (float)bidx );
	    int bidy = slowdimrg.snap( val );
	    BinID nextbid = inlwise ? BinID(bidx,bidy) : BinID(bidy,bidx);

	    bool doadd = duplicatemode==AllDups;
	    if ( duplicatemode == NoDups )
		doadd = !bids.isPresent( nextbid );
	    else if ( duplicatemode == NoConsecutiveDups )
		doadd = bids.isEmpty() || nextbid!=bids.last();

	    if ( doadd )
	    {
		bids += nextbid;
		if ( segments )
		    (*segments) += idx-1;
	    }
	}
    }

    for ( const auto& bid : bids )
	tkpath += TrcKey( bid );
}





RandomLineSet::RandomLineSet()
    : pars_(*new IOPar)
{
}


RandomLineSet::RandomLineSet( const RandomLine& baserandln, double dist,
			      bool parallel )
    : pars_(*new IOPar)
{
    if ( baserandln.nrNodes() != 2 )
	return;

    const TrcKey starttk( baserandln.nodePosition(0) );
    const TrcKey stoptk( baserandln.nodePosition(1) );
    const Coord startpt = starttk.getCoord();
    const Coord stoppt = stoptk.getCoord();
    Line2 rline( startpt, stoppt );
    rline.start_ = Coord::udf();
    rline.stop_ = Coord::udf();			// removing limits.
    if ( parallel )
	createParallelLines( rline, dist );
    else
    {
	const Coord centrpt = ( startpt + stoppt ) / 2;
	Line2 rlineperp( 0, 0 );
	rline.getPerpendicularLine( rlineperp, centrpt );
	createParallelLines( rlineperp, dist );
    }
}


RandomLineSet::~RandomLineSet()
{
    deepUnRef(lines_);
    delete &pars_;
}


void RandomLineSet::setEmpty()
{
    deepUnRef( lines_ );
    pars_.setEmpty();
}


RandomLine* RandomLineSet::getRandomLine( int idx )
{ return lines_.validIdx(idx) ? lines_[idx] : 0; }


const RandomLine* RandomLineSet::getRandomLine( int idx ) const
{ return lines_.validIdx(idx) ? lines_[idx] : 0; }


void RandomLineSet::removeLine( int idx )
{ lines_.removeSingle(idx)->unRef(); }


void RandomLineSet::addLine( RandomLine& rl )
{
    rl.lset_ = this;
    lines_ += &rl;
    rl.ref();
}


void RandomLineSet::insertLine( RandomLine& rl, int idx )
{
    rl.lset_ = this;
    lines_.insertAt( &rl, idx );
    rl.ref();
}


void RandomLineSet::createParallelLines( const Line2& baseline,
					 double dist )
{
    const Survey::Geometry3D& geom = Survey::Geometry3D::instance();
    const TrcKeySampling hs( geom.sampling().hsamp_ );
    Coord svert[4];
    svert[0] = geom.transform( hs.start_ );
    svert[1] = geom.transform( BinID(hs.start_.inl(),hs.stop_.crl()) );
    svert[2] = geom.transform( hs.stop_ );
    svert[3] = geom.transform( BinID(hs.stop_.inl(),hs.start_.crl()) );

    Line2 sbound[4];			// Survey boundaries
    for ( int idx=0; idx<4; idx++ )
	sbound[idx] = Line2( svert[idx], idx < 3 ? svert[idx+1] : svert[0] );

    bool posfinished = false, negfinished = false;
    for ( int idx=0; idx<100; idx++ )
    {
	if ( posfinished && negfinished )
	    break;

	Line2 posline( 0, 0 );
	Line2 negline( 0, 0 );
	if ( !idx )
	    posline = baseline;
	else
	{
	    if ( !posfinished )
		baseline.getParallelLine( posline, dist*idx );
	    if ( !negfinished )
		baseline.getParallelLine( negline, -dist*idx );
	}

	TypeSet<Coord> endsposline;
	TypeSet<Coord> endsnegline;
	for ( int bdx=0; bdx<4; bdx++ )
	{
	    if ( !posfinished )
	    {
		const Coord pos = posline.intersection( sbound[bdx] );
                if ( !mIsUdf(pos.x_) && !mIsUdf(pos.y_) )
		    endsposline += pos;
	    }

	    if ( idx && !negfinished )
	    {
		const Coord pos = negline.intersection( sbound[bdx] );
                if ( !mIsUdf(pos.x_) && !mIsUdf(pos.y_) )
		    endsnegline += pos;
	    }
	}

	if ( endsposline.size() < 2 )
	    posfinished = true;
	else
	{
	    auto* rln = new RandomLine;
	    rln->addNode( geom.transform(endsposline[0]) );
	    rln->addNode( geom.transform(endsposline[1]) );
	    addLine( *rln );
	}

	if ( !idx )
	    continue;

	if ( endsnegline.size() < 2 )
	    negfinished = true;
	else
	{
	    auto* rln = new RandomLine;
	    rln->addNode( geom.transform(endsnegline[0]) );
	    rln->addNode( geom.transform(endsnegline[1]) );
	    insertLine( *rln, 0 );
	}
    }
}

void RandomLineSet::limitTo( const TrcKeyZSampling& cs )
{
    for ( int idx=0; idx<lines_.size(); idx++ )
    {
	lines_[idx]->limitTo( cs );
	if ( !lines_[idx]->nrNodes() )
	    removeLine( idx-- );
    }
}


void RandomLineSet::getGeometry( const MultiID& rdlsid, TypeSet<BinID>& knots,
				 StepInterval<float>* zrg )
{
    TrcKeySet tkpath;
    getGeometry( rdlsid, tkpath, zrg );
    for ( const auto& tk : tkpath )
	knots += tk.position();
}


void RandomLineSet::getGeometry( const MultiID& rdlsid, TrcKeySet& knots,
				 StepInterval<float>* zrg )
{
    Geometry::RandomLineSet rls;
    uiString errmsg;
    const PtrMan<IOObj> rdmline = IOM().get( rdlsid );
    RandomLineSetTranslator::retrieve( rls, rdmline.ptr(), errmsg );
    if ( !errmsg.isEmpty() || rls.isEmpty() )
	return;

    if ( zrg )
    {
	const float step = zrg->step_;
	zrg->setUdf();
	zrg->step_ = step;
    }


    TrcKeySet rdmlsknots;
    for ( int lidx=0; lidx<rls.size(); lidx++ )
    {
	TrcKeySet rdmlknots;
	rls.lines()[lidx]->allNodePositions( rdmlknots );
	knots.append( rdmlknots );
	if ( zrg )
	    zrg->include( rls.lines()[lidx]->zRange(), false );
    }
}


// RandomLineManager
RandomLineManager& RLM()
{
    mDefineStaticLocalObject( PtrMan<RandomLineManager>, mgr,
			      (new RandomLineManager) );
    return *mgr;
}


RandomLineManager::RandomLineManager()
    : added(this)
    , removed(this)
{}


RandomLineManager::~RandomLineManager()
{}


int RandomLineManager::indexOf( const MultiID& mid ) const
{
    for ( int idx=0; idx<lines_.size(); idx++ )
	if ( lines_[idx]->getMultiID() == mid )
	    return idx;

    return -1;
}


RandomLine* RandomLineManager::get( const MultiID& mid )
{
    if ( mid.isUdf() )
	return nullptr;

    const int rlidx = indexOf( mid );
    RandomLine* rl = lines_.validIdx(rlidx) ? lines_[rlidx] : nullptr;
    if ( rl )
	return rl;

    PtrMan<IOObj> ioobj = IOM().get( mid );
    if ( !ioobj )
	return nullptr;

    PtrMan<RandomLineSet> rdlset = new RandomLineSet;
    uiString msg;
    const bool res =
	RandomLineSetTranslator::retrieve( *rdlset, ioobj.ptr(), msg );
    if ( !res || rdlset->isEmpty() )
	return nullptr;

    rl = rdlset->getRandomLine( 0 );
    rl->ref();
    rl->setMultiID( mid );
    add( rl );

    rdlset = nullptr;
    rl->unRefNoDelete();
    return rl;
}


RandomLine* RandomLineManager::get( const RandomLineID& id )
{
    for ( auto* line : lines_ )
	if ( line->ID() == id )
	    return line;

    return nullptr;
}


const RandomLine* RandomLineManager::get( const RandomLineID& id ) const
{ return getNonConst(*this).get( id ); }


bool RandomLineManager::isLoaded( const MultiID& mid ) const
{
    const int rlidx = indexOf( mid );
    return lines_.validIdx( rlidx );
}


bool RandomLineManager::isLoaded( const RandomLineID& id ) const
{ return (bool)get( id ); }


RandomLineID RandomLineManager::add( RandomLine* rl )
{
    if ( !rl )
	return RandomLineID::udf();

    const bool res = lines_.addIfNew( rl );
    if ( res )
	added.trigger( rl->ID() );

    return rl->ID();
}


void RandomLineManager::remove( RandomLine* rl )
{
    if ( !rl )
	return;

    const int rlidx = lines_.indexOf( rl );
    if ( rlidx<0 )
	return;

    removed.trigger( rl->ID() );
    lines_.removeSingle( rlidx );
}

} // namespace Geometry
