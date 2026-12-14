/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "emhorizon3d.h"
#include "emhorizonascio.h"
#include "emioobjinfo.h"

#include "arrayndalgo.h"
#include "array2dinterpol.h"
#include "arrayndimpl.h"
#include "ascstream.h"
#include "atomic.h"
#include "binidsurface.h"
#include "binidvalset.h"
#include "datapointset.h"
#include "emmanager.h"
#include "emrowcoliterator.h"
#include "emsurfaceauxdata.h"
#include "emsurfacetr.h"
#include "emundo.h"
#include "ioobj.h"
#include "paralleltask.h"
#include "pickset.h"
#include "posprovider.h"
#include "ptrman.h"
#include "survinfo.h"
#include "tabledef.h"
#include "thread.h"
#include "threadwork.h"
#include "uistrings.h"
#include "unitofmeasure.h"
#include "zaxistransform.h"

#include <math.h>

namespace EM {

OD::Color Horizon3D::sDefaultSelectionColor()	{ return OD::Color::Orange(); }
OD::Color Horizon3D::sDefaultLockColor()	{ return OD::Color::Blue(); }


class AuxDataImporter : public ParallelTask
{ mODTextTranslationClass(AuxDataImporter);
public:

AuxDataImporter( Horizon3D& hor, const ObjectSet<BinIDValueSet>& sects,
		 const BufferStringSet& attribnames, const int start,
		 TrcKeySampling hs )
    : ParallelTask("Data Import")
    , horizon_(hor)
    , bvss_(sects)
    , startidx_(start)
    , hs_(hs)
    , nrattribs_(-1)
{
    if ( bvss_.isEmpty() || attribnames.isEmpty() )
	{ msg_ = tr("Internal error: empty input"); return; }

    nrattribs_ = attribnames.size();
    if ( bvss_[0]->isEmpty() )
	{ msg_ = uiStrings::sNoValidData(); return; }

    for ( int iattr=0; iattr<nrattribs_; iattr++ )
    {
	BufferString nm = attribnames.get( iattr );
	if ( nm.isEmpty() )
	    { nm = "Imported attribute "; nm += iattr + 1; }
	attrindexes_ += horizon_.auxdata.addAuxData( nm.buf() );
    }

    if ( nrattribs_ == 1 )
	{ msg_ = tr("Getting %1").arg(attribnames.get( 0 )); }
    else
	msg_ = tr("Getting horizon attribute values");
}


~AuxDataImporter()
{
    delete [] cols_;
}

uiString	uiMessage() const override	{ return msg_; }
uiString	uiNrDoneText() const override
					{ return tr("Positions handled"); }

bool execute() override
{
    if ( nrattribs_ < 0 || !snapshot() )
	return false;

    if ( bids_.isEmpty() )
	return true;

    const int nrthreads = Threads::getNrProcessors();
    const bool oneperthread = nrattribs_ > 1
	&& nrattribs_ * 2 >= nrthreads
	&& nrattribs_ <= nrthreads;
    if ( oneperthread )
    {
	byattribute_ = true;
	return allocCols(nrattribs_) && ParallelTask::execute();
    }

    byattribute_ = false;
    if ( !allocCols(1) )
	return false;

    for ( curattr_=0; curattr_<nrattribs_; curattr_++ )
    {
	if ( !ParallelTask::execute() )
	    return false;
    }

    return true;
}

protected:

od_int64 nrIterations() const override
{
    if ( bids_.isEmpty() )
	return 0;

    return byattribute_ ? nrattribs_ : bids_.size();
}

int minThreadSize() const override
{
    return byattribute_ ? 1 : 1024;
}

bool doWork( od_int64 start, od_int64 stop, int ) override
{
    if ( byattribute_ )
    {
	for ( od_int64 attr=start; attr<=stop; attr++ )
	{
	    if ( !shouldContinue() )
		return false;

	    float* col = cols_ + attr * bids_.size();
	    for ( od_int64 ipos=0; ipos<bids_.size(); ipos++ )
		col[ipos] = vals_[ipos*nrattribs_+attr];

	    addToNrDone( 1 );
	}

	return true;
    }

    float* col = cols_;
    for ( od_int64 ipos=start; ipos<=stop; ipos++ )
	col[ipos] = vals_[ipos*nrattribs_+curattr_];

    addToNrDone( stop - start + 1 );
    return true;
}

bool doFinish( bool success ) override
{
    if ( !success )
	return false;

    if ( byattribute_ )
    {
	for ( int attr=0; attr<nrattribs_; attr++ )
	{
	    if ( !commitAttr(attr, cols_+attr*bids_.size()) )
		return false;
	}

	return true;
    }

    return commitAttr( curattr_, cols_ );
}

bool snapshot()
{
    bids_.setEmpty();
    vals_.setEmpty();
    const Geometry::BinIDSurface* rcgeom =
	    horizon_.geometry().geometryElement();
    if ( !rcgeom || bvss_.isEmpty() || !bvss_[0] )
	return false;

    const StepInterval<int> inlrg = rcgeom->rowRange();
    const StepInterval<int> crlrg = rcgeom->colRange();
    if ( inlrg.step_==0 || crlrg.step_==0 )
	return false;

    // BinIDValueSet is not safe to use from more than one thread.
    const BinIDValueSet& bvs = *bvss_[0];
    BinIDValueSet::SPos pos;
    BinID bid;
    while ( bvs.next(pos) )
    {
	bvs.get( pos, bid );
	if ( !hs_.includes(bid) )
	    continue;

	if ( !inlrg.includes(bid.inl(),false) ||
	     !crlrg.includes(bid.crl(),false) )
	    continue;

	if ( ((bid.inl()-inlrg.start_) % inlrg.step_) != 0 ||
	     ((bid.crl()-crlrg.start_) % crlrg.step_) != 0 )
	    continue;

	const float* src = bvs.getVals( pos );
	if ( !src )
	    continue;

	bids_ += bid;
	for ( int iattr=0; iattr<nrattribs_; iattr++ )
	{
	    const int srcidx = iattr + startidx_;
	    const float val = srcidx < bvs.nrVals() ? src[srcidx]
						    : mUdf(float);
	    vals_ += val;
	}
    }

    return true;
}

bool allocCols( int ncols )
{
    deleteAndNullArrPtr( cols_ );
    if ( ncols<1 || bids_.isEmpty() )
	return false;

    const od_int64 sz = bids_.size() * (od_int64)ncols;
    mTryAlloc( cols_, float[sz] );
    return cols_;
}

bool commitAttr( int attr, const float* col ) const
{
    if ( !col || !attrindexes_.validIdx(attr) )
	return false;

    PosID posid( horizon_.id() );
    for ( od_int64 ipos=0; ipos<bids_.size(); ipos++ )
    {
	const float val = col[ipos];
	if ( mIsUdf(val) )
	    continue;

	posid.setSubID( bids_[ipos].toInt64() );
	horizon_.auxdata.setAuxDataVal( attrindexes_[attr], posid, val );
    }

    return true;
}

    const ObjectSet<BinIDValueSet>&	bvss_;
    Horizon3D&				horizon_;
    const TrcKeySampling		hs_;
    uiString				msg_;
    int					nrattribs_;
    int					startidx_;
    int					curattr_	= 0;
    bool				byattribute_	= false;
    TypeSet<int>			attrindexes_;
    TypeSet<BinID>			bids_;
    TypeSet<float>			vals_;
    float*				cols_		= nullptr;
};


class HorizonImporter : public ParallelTask
{ mODTextTranslationClass(HorizonImporter);
public:

HorizonImporter( Horizon3D& hor, const ObjectSet<BinIDValueSet>& sects,
		 const TrcKeySampling& hs )
    : ParallelTask("Horizon Import")
    , horizon_(hor)
    , bvss_(sects)
    , hs_(hs)
    , nrvals_(-1)
    , msg_(tr("Adding nodes"))
{
    if ( bvss_.isEmpty() )
	return;

    nrvals_ = bvss_[0]->nrVals();
    const RowCol step( hs_.step_.inl(), hs_.step_.crl() );
    horizon_.geometry().setStep( step, step );
    for ( int idx=0; idx<bvss_.size(); idx++ )
    {
	if ( bvss_[idx]->nrVals() != nrvals_ )
	{
	    msg_ = tr("Incompatible sections");
	    nrvals_ = -1;
	    return;
	}
    }

    horizon_.enableGeometryChecks( false );
}

~HorizonImporter()
{
    delete arr_;
    deepErase( lines_ );
}

uiString	uiMessage() const override	{ return msg_; }
uiString	uiNrDoneText() const override
					{ return tr("Positions handled"); }

bool execute() override
{
    if ( nrvals_ < 0 )
	return false;

    if ( hs_.nrInl()<1 || hs_.nrCrl()<1 )
    {
	msg_ = tr("No valid positions");
	return false;
    }

    for ( int sidx=0; sidx<bvss_.size(); sidx++ )
    {
	deleteAndNullPtr( arr_ );
	deepErase( lines_ );
	lineend_.setEmpty();
	if ( !snapshot(*bvss_[sidx]) )
	    return false;

	PtrMan<Array2D<float> > arr =
		new Array2DImpl<float>( hs_.nrInl(), hs_.nrCrl() );
	if ( !arr || !arr->isOK() )
	{
	    msg_ = tr("No valid positions");
	    return false;
	}

	arr->setAll( mUdf(float) );
	arr_ = arr.release();
	if ( !lineend_.isEmpty() && !ParallelTask::execute() )
	    return false;

	Geometry::BinIDSurface* geom =
		horizon_.geometry().geometryElement();
	if ( !geom )
	    return false;

	geom->setArray( hs_.start_, hs_.step_, arr_, true );
	arr_ = nullptr;
    }

    horizon_.enableGeometryChecks( true );
    return true;
}

protected:

struct InlSamples
{
    int			inlidx;
    TypeSet<int>	crlidx;
    TypeSet<float>	z;
};

od_int64 nrIterations() const override
{
    return lineend_.isEmpty() ? 0 : lineend_.last();
}

int minThreadSize() const override
{
    return 1024;
}

bool doWork( od_int64 start, od_int64 stop, int ) override
{
    float* data = arr_->getData();
    const int nrcrl = hs_.nrCrl();
    od_int64 pt = start;
    while ( pt<=stop )
    {
	if ( !shouldContinue() )
	    return false;

	const int line = findLine( pt );
	const od_int64 beg = line ? lineend_[line-1] : 0;
	const od_int64 end = lineend_[line];
	const InlSamples& smp = *lines_[line];
	float* row = data + (od_int64)smp.inlidx * nrcrl;
	const od_int64 from = pt - beg;
	const od_int64 to = mMIN(stop, end-1) - beg;
	for ( od_int64 idx=from; idx<=to; idx++ )
	    row[smp.crlidx[(int)idx]] = smp.z[(int)idx];

	pt = end;
    }

    addToNrDone( stop - start + 1 );
    return true;
}

bool snapshot( const BinIDValueSet& bvs )
{
    // One thread. BinIDValueSet offers no thread-safety guarantee.
    InlSamples* cur = nullptr;
    BinID bid;
    BinIDValueSet::SPos pos;
    od_int64 npts = 0;
    while ( bvs.next(pos) )
    {
	bvs.get( pos, bid );
	if ( !hs_.includes(bid,true) )
	    continue;

	const int inlidx = hs_.inlIdx( bid.inl() );
	const int crlidx = hs_.crlIdx( bid.crl() );
	if ( inlidx<0 || crlidx<0 ||
	     inlidx>=hs_.nrInl() || crlidx>=hs_.nrCrl() )
	    continue;

	if ( !cur || cur->inlidx!=inlidx )
	{
	    if ( cur )
		lineend_ += npts;

	    cur = new InlSamples;
	    cur->inlidx = inlidx;
	    lines_ += cur;
	}

	const float* vals = bvs.getVals( pos );
	cur->crlidx += crlidx;
	cur->z += vals ? vals[0] : mUdf(float);
	npts++;
    }

    if ( cur )
	lineend_ += npts;

    return true;
}

int findLine( od_int64 pt ) const
{
    int lo = 0;
    int hi = lineend_.size() - 1;
    while ( lo < hi )
    {
	const int mid = (lo + hi) / 2;
	if ( lineend_[mid] <= pt )
	    lo = mid + 1;
	else
	    hi = mid;
    }

    return lo;
}

    const ObjectSet<BinIDValueSet>&	bvss_;
    Horizon3D&				horizon_;
    TrcKeySampling			hs_;
    uiString				msg_;
    int					nrvals_;
    Array2D<float>*			arr_		= nullptr;
    ObjectSet<InlSamples>		lines_;
    TypeSet<od_int64>			lineend_;
};


static const char* sParentColor()	{ return "Parent Color"; }

// EM::Horizon3D
Horizon3D::Horizon3D( EMManager& man )
    : Horizon(man)
    , auxdata(*new SurfaceAuxData(*this))
    , geometry_(*this)
    , lockednodes_(nullptr)
    , children_(nullptr)
    , parents_(nullptr)
    , parentcolor_(OD::Color::Yellow())
    , survgeomid_(OD::Geom3D)
    , nodesource_(nullptr)
    , arrayinited_(false)
{
}


Horizon3D::~Horizon3D()
{
    delete &auxdata;
    delete parents_; delete children_; delete lockednodes_;
}


void Horizon3D::removeAll()
{
    Surface::removeAll();
    geometry_.removeAll();
    auxdata.removeAll();
}


void Horizon3D::fillPar( IOPar& par ) const
{
    Surface::fillPar( par );
    Horizon::fillPar( par );
    auxdata.fillPar( par );
}


bool Horizon3D::usePar( const IOPar& par )
{
    return Surface::usePar(par) && auxdata.usePar(par) && Horizon::usePar(par);
}


void Horizon3D::fillDisplayPar( IOPar& par ) const
{
    EMObject::fillDisplayPar( par );
    par.set( sParentColor(), parentcolor_ );
}


bool Horizon3D::useDisplayPar( const IOPar& par )
{
    OD::Color col;
    if ( par.get(sParentColor(),col) )
	setParentColor( col );

    return EMObject::useDisplayPar( par );
}


Horizon3DGeometry& Horizon3D::geometry()
{ return geometry_; }


const Horizon3DGeometry& Horizon3D::geometry() const
{ return geometry_; }


mImplementEMObjFuncs( Horizon3D, EMHorizon3DTranslatorGroup::sGroupName() )


Horizon3D* Horizon3D::createWithConstZ( float z, const TrcKeySampling& hrg )
{
    EMObject* emobj = EMM().createTempObject( typeStr() );
    mDynamicCastGet(Horizon3D*,hor3d,emobj)
    if ( !hor3d )
	return nullptr;

    Array2D<float>* array = new Array2DImpl<float>( hrg.nrInl(), hrg.nrCrl() );
    array->setAll( z );
    if ( !hor3d->setArray2D(array,hrg.start_,hrg.step_) )
    {
	delete array;
	hor3d->ref(); hor3d->unRef();
	return nullptr;
    }

    hor3d->setFullyLoaded( true );
    return hor3d;
}


void Horizon3D::setNodeSourceType( const PosID& posid, NodeSourceType type )
{
    const TrcKey tk = geometry_.getTrcKey( posid );
    setNodeSourceType( tk, type );
}


void Horizon3D::setNodeSourceType( const TrcKey& tk, NodeSourceType type )
{
    if ( !nodesource_ || !trackingsamp_.includes(tk) )
	return;

    nodesource_->getData()[trackingsamp_.globalIdx(tk)] = sCast(char,type);
}


bool Horizon3D::hasNodeSourceType( const PosID& posid ) const
{
    const TrcKey tk = geometry_.getTrcKey( posid );
    return nodesource_ ? nodesource_->getData()[tk.trcNr()] !=
					sCast(char,EMObject::None) : false;
}


bool Horizon3D::isNodeSourceType( const PosID& posid, NodeSourceType type) const
{
    const TrcKey tk = geometry_.getTrcKey( posid );
    return !tk.isUdf() ? isNodeSourceType( tk, type ) : false;
}


bool Horizon3D::isNodeSourceType( const TrcKey& tk, NodeSourceType type ) const
{
    if ( !nodesource_ || !trackingsamp_.includes(tk) )
	return false;

    const od_int64 gidx = trackingsamp_.globalIdx( tk );
    return nodesource_->getData()[gidx] == sCast(char,type);
}


bool Horizon3D::setZ( const TrcKey& tk, float z, bool addtohist )
{
    return setPos( tk.binID().toInt64(), Coord3(0,0,z), addtohist );
}


float Horizon3D::getZ( const TrcKey& tk ) const
{
    return geometry_.geometryElement() ?
	geometry_.geometryElement()->getZ( tk.binID() ) : mUdf(float);
}


bool Horizon3D::setZ( const BinID& bid, float z, bool addtohist )
{
    return setPos( bid.toInt64(), Coord3(0,0,z), addtohist );
}


bool Horizon3D::setZAndNodeSourceType( const TrcKey& tk, float z,
				       bool addtohist, NodeSourceType type )
{
    if ( !arrayinited_ )
    {
	mDynamicCastGet( const Survey::Geometry3D*,geom3d,
	    Survey::GM().getGeometry(tk.geomID()) );
	if ( !geom3d ) return false;

	StepInterval<int> inlrg = geom3d->inlRange();
	StepInterval<int> trcrg = geom3d->crlRange();
	initNodeArraysSize( inlrg, trcrg );
    }

    const Coord3 newpos = Coord3( 0, 0, z );
    if ( isNodeLocked(tk) ) return false;
    const bool retval =
	EMObject::setPos( tk.binID().toInt64(), newpos, addtohist );
    const NodeSourceType tp = newpos.isDefined() ? type : None;
    setNodeSourceType( tk, tp );
    return retval;
}


float Horizon3D::getZ( const BinID& bid ) const
{
    return geometry_.geometryElement() ?
	geometry_.geometryElement()->getZ( bid ) : mUdf(float);
}


bool Horizon3D::hasZ( const TrcKey& tk ) const
{
    return isDefined( tk.position().toInt64() );
}


Coord3 Horizon3D::getCoord( const TrcKey& tk ) const
{
    return getPos( tk.position().toInt64() );
}


void Horizon3D::setAttrib( const TrcKey& tk, int attr, int yn, bool addtohist )
{
    const PosID pid( id(), tk.position() );
    setPosAttrib( pid, attr, yn, addtohist );
}


bool Horizon3D::isAttrib( const TrcKey& tk, int attr ) const
{
    const PosID pid( id(), tk.position() );
    return isPosAttrib( pid, attr );
}


float Horizon3D::getZValue( const Coord& crd, bool allow_udf, int nr ) const
{
    //TODO support the parameters
    const BinID bid = SI().transform( crd );
    float zval = getZ( bid );
    if ( !mIsUdf(zval) || allow_udf )
	return zval;

    const Geometry::BinIDSurface* geom = geometry().geometryElement();
    if ( !geom )
	return zval;

    const Coord3 pos = geom->computePosition( Coord(bid.inl(),bid.crl()) );
    return sCast(float,pos.z_);
}


void Horizon3D::setArray( const BinID& start, const BinID& step,
			  Array2D<float>* arr, bool takeover )
{
    PtrMan<EM::EMObjectIterator> iterator = createIterator();
    if ( !iterator )
	return;

    while( true )
    {
	const EM::PosID posid = iterator->next();
	if ( !posid.isValid() )
	    break;

	if ( !hasNodeSourceType(posid) )
	    setNodeSourceType( posid, EMObject::Gridding );
    }

    geometry().geometryElement()->setArray( start, step, arr, takeover );
}


TrcKeySampling Horizon3D::range() const
{
    TrcKeySampling hs;
    hs.set( geometry().rowRange(), geometry().colRange() );
    return hs;
}


Interval<float> Horizon3D::getZRange() const
{
    const Geometry::BinIDSurface* geom = geometry_.geometryElement();
    if ( geom && !geom->isEmpty() )
	return cCast(Geometry::BinIDSurface*,geom)->zRange();

    return Interval<float>::udf();
}


Array2D<float>* Horizon3D::createArray2D(
		const ZAxisTransform* zaxistransform ) const
{
    const Geometry::BinIDSurface* geom = geometry_.geometryElement();
    if ( !geom || geom->isEmpty() )
	return nullptr;

    const auto* emuom = zUnit();
    const UnitOfMeasure* zatfinpuom = emuom;
    if ( zaxistransform )
	zatfinpuom = UnitOfMeasure::zUnit( zaxistransform->fromZDomainInfo() );

    Array2DImpl<float>* arr = nullptr;
    if ( zaxistransform || !geom->getArray() )
    {
	const StepInterval<int> rowrg = geom->rowRange();
	const StepInterval<int> colrg = geom->colRange();

	arr = new Array2DImpl<float>( rowrg.nrSteps()+1, colrg.nrSteps()+1 );
	if ( arr && arr->isOK() )
	{
	    for ( int row=rowrg.start_; row<=rowrg.stop_; row+=rowrg.step_ )
	    {
		for ( int col=colrg.start_; col<=colrg.stop_; col+=colrg.step_ )
		{
		    const BinID bid( row, col );
		    Coord3 pos = geom->getKnot( bid, false );
		    float zval = mUdf(float);
		    if ( pos.isDefined() )
		    {
			zval = (float) pos.z_;
			convValue( zval, emuom, zatfinpuom );
			const TrcKey tk( bid );
			if ( zaxistransform )
			    zval = zaxistransform->transformTrc( tk, zval );
		    }

		    arr->set( rowrg.getIndex(row),
			   colrg.getIndex(col), zval );
		}
	    }
	}
    }
    else
	arr = new Array2DImpl<float>( *geom->getArray() );

    if ( arr && !arr->isOK() )
    {
	delete arr;
	return nullptr;
    }

    return arr;
}


bool Horizon3D::setArray2D( Array2D<float>* array, const BinID& start,
			    const BinID& step, bool takeover )
{
    removeAll();

    Geometry::BinIDSurface* geom = geometry().geometryElement();
    if ( !geom ) return false;

    geom->setArray( start, step, array, takeover );
    return true;
}


bool Horizon3D::setArray2D( const Array2D<float>& arr,
			    bool onlyfillundefs, const char* undodesc,
			    bool trimundefs )
{
    const Geometry::BinIDSurface* geom = geometry_.geometryElement();
    if ( !geom || geom->isEmpty() )
	return 0;

    const StepInterval<int> rowrg = geom->rowRange();
    const StepInterval<int> colrg = geom->colRange();

    const RowCol startrc( rowrg.start_, colrg.start_ );
    const RowCol stoprc( rowrg.stop_, colrg.stop_ );
    geometry().geometryElement()->expandWithUdf( startrc, stoprc );

    int poscount = 0;
    geometry().geometryElement()->blockCallBacks( true, false );
    const bool didcheck = geometry().enableChecks( false );
    setBurstAlert( true );

    Array2D<float>* oldarr = undodesc ? createArray2D( 0 ) : 0;

    const int arrnrrows = arr.info().getSize( 0 );
    const int arrnrcols = arr.info().getSize( 1 );

    for ( int row=rowrg.start_; row<=rowrg.stop_; row+=rowrg.step_ )
    {
	for ( int col=colrg.start_; col<=colrg.stop_; col+=colrg.step_ )
	{
	    const RowCol rc( row, col );
	    Coord3 pos = getPos( rc.toInt64() );
	    if ( pos.isDefined() && onlyfillundefs )
		continue;

	    const int rowidx = rowrg.nearestIndex(row);
	    const int colidx = colrg.nearestIndex(col);

	    const double val = rowidx>=0 && rowidx<arrnrrows &&
			       colidx>=0 && colidx<arrnrcols
		   ? arr.get(rowrg.getIndex(row),colrg.getIndex(col))
		   : mUdf(float);

	    if ( pos.z_ == val || (mIsUdf(pos.z_) && mIsUdf(val)) )
		continue;

	    pos.z_ = val;
	    setPos( rc.toInt64(), pos, false );

	    if ( ++poscount >= 10000 )
	    {
		geometry().geometryElement()->blockCallBacks( true, true );
		poscount = 0;
	    }
	}
    }

    setBurstAlert(false);
    geometry().geometryElement()->blockCallBacks( false, true );
    geometry().enableChecks( didcheck );
    if ( trimundefs )
	geometry().geometryElement()->trimUndefParts();

    if ( oldarr )
    {
	UndoEvent* undo = new  SetAllHor3DPosUndoEvent( this, oldarr );
	EMM().undo(id()).addEvent( undo, undodesc );
    }

    return true;
}


const IOObjContext& Horizon3D::getIOObjContext() const
{ return EMHorizon3DTranslatorGroup::ioContext(); }


Task* Horizon3D::importer( const ObjectSet<BinIDValueSet>& sections,
				   const TrcKeySampling& hs )
{
    removeAll();
    return new HorizonImporter( *this, sections, hs );
}


Task* Horizon3D::auxDataImporter( const ObjectSet<BinIDValueSet>& sections,
				  const BufferStringSet& attribnms,
				  const int start, const TrcKeySampling& hs )
{
    return new AuxDataImporter( *this, sections, attribnms, start, hs );
}


void Horizon3D::initAllAuxData( float val )
{ auxdata.init( -1, false, val ); }


void Horizon3D::initTrackingAuxData( float val )
{
    BufferStringSet auxdatanames;
    auxdatanames.add( "Amplitude" ).add( "Correlation" )
		.add( "Seed Index" ).add("Tracking Order" );
    for ( int idx=0; idx<auxdatanames.size(); idx++ )
    {
	const char* nm = auxdatanames.get(idx).buf();
	int auxidx = -1;
	if ( !auxdata.hasAuxDataName(nm) )
	    auxidx = auxdata.addAuxData( nm );
	else
	    auxidx = auxdata.auxDataIndex( nm );

	auxdata.setAuxDataType( auxidx, SurfaceAuxData::Tracking );
    }

    auxdata.init( -1, true, val );
}


void Horizon3D::initTrackingArrays()
{
    const bool haspcd = readNodeArrays();
    if ( !haspcd )
    {
	updateTrackingSampling();
	return;
    }

    if ( !arrayinited_ )
	initNodeArraysSize(trackingsamp_.inlRange(),trackingsamp_.trcRange());

}


void Horizon3D::updateTrackingSampling()
{
   const TrcKeySampling curtks = getTrackingSampling();
    const TrcKeySampling tks = getSectionTrckeySampling();

    if ( tks == curtks || tks.isEmpty() )
	return;

    initTrackingAuxData();
    trackingsamp_ = tks;
    initNodeArraysSize( tks.inlRange(), tks.crlRange() );
}


TrcKeySampling Horizon3D::getSectionTrckeySampling() const
{
    TrcKeySampling tks;
    const Geometry::BinIDSurface* geom = geometry_.geometryElement();
    if ( !geom || geom->isEmpty() )
	return tks;

    const TrcKeySampling curtks = getTrackingSampling();
    tks.setLineRange( geom->rowRange() );
    tks.setTrcRange( geom->colRange() );
    tks.include( curtks, true );
    return tks;
}


bool Horizon3D::saveNodeArrays()
{
    if ( !parents_ || !nodesource_ || !lockednodes_ || !children_ )
	return true;

    if ( parents_->info().getTotalSz()!=nodesource_->info().getTotalSz()
	|| parents_->info().getTotalSz() != lockednodes_->info().getTotalSz()
	|| parents_->info().getTotalSz() != children_->info().getTotalSz() )
	return true;

    const od_int64 totalsz = parents_->info().getTotalSz();
    const od_int64* ptdata = parents_->getData();
    const char*	itpnodesdata = nodesource_->getData();
    const char* lckdata = lockednodes_->getData();
    const char* chddata = children_->getData();

    if ( totalsz<1 || !ptdata || !itpnodesdata || !lckdata || !children_ )
	return false;

    IOObjInfo ioobjinfo( multiID() );
    if ( !ioobjinfo.ioObj() ) return false;

    od_ostream strm( getParentChildFileName(*ioobjinfo.ioObj()) );
    if ( !strm.isOK() ) return false;

    ascostream astream( strm );
    astream.putHeader( "Node Array Data" );

    IOPar par;
    trackingsamp_.fillPar( par );
    par.putTo( astream );

    for ( od_int64 idx=0; idx<totalsz; idx++ )
    {
	strm.addBin( ptdata[idx] );
	strm.addBin( itpnodesdata[idx] );
	strm.addBin( lckdata[idx] );
	strm.addBin( chddata[idx] );
    }

    strm.close();

    return true;
}


bool Horizon3D::readNodeArrays()
{
    IOObjInfo ioobjinfo( multiID() );
    if ( !ioobjinfo.ioObj() ) return false;

    od_istream strm( getParentChildFileName(*ioobjinfo.ioObj()) );
    if ( !strm.isOK() ) return false;

    ascistream astream( strm );
    const char* oldheader = "Parent-Child Data";

    if ( astream.fileType() == oldheader )
	return readParentArray(); // old version

    const IOPar par( astream );
    trackingsamp_.usePar( par );

    deleteAndNullPtr( parents_ );
    deleteAndNullPtr( nodesource_ );
    deleteAndNullPtr( lockednodes_ );
    deleteAndNullPtr( children_ );

    initNodeArraysSize( trackingsamp_.inlRange(), trackingsamp_.crlRange() );

    if ( !parents_ || !children_ || !lockednodes_ || !nodesource_ )
	return false;

    char* itpdata = nodesource_->getData();
    char* lckdata = lockednodes_->getData();
    char* chddata = children_->getData();
    od_int64* ptdata = parents_->getData();

    const od_int64 totalsz = parents_->info().getTotalSz();
    for ( od_int64 idx=0; idx<totalsz; idx++ )
    {
	strm.getBin( ptdata[idx] );
	strm.getBin( itpdata[idx] );
	strm.getBin( lckdata[idx] );
	strm.getBin( chddata[idx] );
	if ( lckdata[idx]=='1' )
	    haslockednodes_ = true;
    }

    return true;
}


bool Horizon3D::saveParentArray()
{
    if ( !parents_ ) return true;

    const od_int64 totalsz = parents_->info().getTotalSz();
    const od_int64* data = parents_->getData();
    if ( totalsz<1 || !data ) return false;

    IOObjInfo ioobjinfo( multiID() );
    if ( !ioobjinfo.ioObj() ) return false;

    od_ostream strm( getParentChildFileName(*ioobjinfo.ioObj()) );
    if ( !strm.isOK() ) return false;

    ascostream astream( strm );
    astream.putHeader( "Parent-Child Data" );

    IOPar par;
    trackingsamp_.fillPar( par );
    par.putTo( astream );

    for ( od_int64 idx=0; idx<totalsz; idx++ )
	strm.addBin( data[idx] );

    strm.close();

    return true;
}


void Horizon3D::initNodeArraysSize( const StepInterval<int>& inlrg,
    const StepInterval<int>& crlrg)
{
   setNodeArraySize( inlrg, crlrg, Parents );
   setNodeArraySize( inlrg, crlrg, LockNode );
   setNodeArraySize( inlrg, crlrg, NodeSource );
   setNodeArraySize( inlrg, crlrg, Children );
   arrayinited_ = true;
}


void Horizon3D::setNodeArraySize( const StepInterval<int>& inlrg,
	const StepInterval<int>& crlrg, ArrayType arrtype )
{
    const TrcKeySampling curtks = getTrackingSampling();
    TrcKeySampling tks;
    tks.setLineRange( inlrg );
    tks.setTrcRange( crlrg );
    tks.include( curtks, true );

    if ( arrtype == Parents )
    {
	if ( !parents_ )
	{
	    parents_ =
		new Array2DImpl<od_int64>(inlrg.nrSteps()+1,crlrg.nrSteps()+1);
	    parents_->setAll(-1);
	    return;
	}
	else if ( tks !=curtks )
	{
	    updateNodeSourceArray( tks, arrtype );
	}
	return;
    }

    const Array2D<char>* arr = getNodeSourceArray( arrtype );
    if ( !arr )
	createNodeSourceArray( inlrg, crlrg, arrtype );
    else if ( tks!=curtks )
	updateNodeSourceArray( tks, arrtype );
}


void Horizon3D::updateNodeSourceArray( const TrcKeySampling tks,
    ArrayType arrtype )
{
    const TrcKeySampling curtks = getTrackingSampling();
    if ( arrtype == Parents )
    {
	Array2DImpl<od_int64>* newparent =
	    new Array2DImpl<od_int64>( tks.nrLines(),tks.nrTrcs() );
	newparent->setAll( -1 );

	for ( od_int64 idx=0; idx<curtks.totalNr(); idx++ )
	{
	    const TrcKey curtk = curtks.trcKeyAt( idx );
	    od_int64 parentidx = parents_->getData()[idx];
	    if ( parentidx==-1 ) continue;

	    const TrcKey parenttk = curtks.trcKeyAt( parentidx );
	    parentidx = tks.globalIdx( parenttk );
	    const od_int64 newidx = tks.globalIdx( curtk );
	    newparent->getData()[newidx] = parentidx;
	}

	delete parents_;
	parents_ = newparent;
	return;
    }

    Array2DImpl<char>* newnodes =
	new Array2DImpl<char>( tks.nrLines(),tks.nrTrcs() );
    newnodes->setAll( (char)None );

    Array2D<char>* arr = getNodeSourceArray( arrtype );
    Array2DCopier<char> nodescopier( *arr, curtks, tks, *newnodes );
    if ( nodescopier.execute() )
	setNodeSourceArray( newnodes, arrtype );
}


Array2D<char>* Horizon3D::getNodeSourceArray( ArrayType arrtype ) const
{
    if ( arrtype==Children )
	return children_;
    else if ( arrtype==NodeSource )
	return nodesource_;
    else if ( arrtype==LockNode )
	return lockednodes_;
    else
	return 0;
}


void Horizon3D::setNodeSourceArray( Array2D<char>* newarr, ArrayType arrtype )
{
#define mDeleteAndSetNew(arr) { delete arr; arr = newarr; }

    if ( arrtype==Children )
	mDeleteAndSetNew(children_)
    else if ( arrtype==NodeSource )
	mDeleteAndSetNew(nodesource_)
    else if ( arrtype==LockNode )
	mDeleteAndSetNew(lockednodes_)
}


void Horizon3D::createNodeSourceArray( const StepInterval<int>& inlrg,
    const StepInterval<int>& crlrg, ArrayType arrtype )
{
    Array2D<char>* arr =
	new Array2DImpl<char>(inlrg.nrSteps()+1,crlrg.nrSteps()+1);
    arr->setAll((char)None);

    if ( arrtype== Children )
	children_ =  arr;
    else if ( arrtype== NodeSource )
	nodesource_ = arr;
    else if ( arrtype==LockNode )
	lockednodes_ = arr;
}


bool Horizon3D::readParentArray()
{
    IOObjInfo ioobjinfo( multiID() );
    if ( !ioobjinfo.ioObj() ) return false;

    od_istream strm( getParentChildFileName(*ioobjinfo.ioObj()) );
    if ( !strm.isOK() ) return false;

    ascistream astream( strm );
    const IOPar par( astream );
    trackingsamp_.usePar( par );

    delete parents_;
    parents_ = new Array2DImpl<od_int64>( trackingsamp_.nrInl(),
					  trackingsamp_.nrCrl() );
    od_int64* data = parents_->getData();
    if ( !data )
    { delete parents_; parents_ = 0; return false; }

    const od_int64 totalsz = parents_->info().getTotalSz();
    for ( od_int64 idx=0; idx<totalsz; idx++ )
	strm.getBin( data[idx] );

    return true;
}


TrcKeySampling Horizon3D::getTrackingSampling() const
{ return trackingsamp_; }


void Horizon3D::setParent( const TrcKey& node, const TrcKey& parent )
{
    if ( !parents_ ) return;

    const od_int64 gidx = trackingsamp_.globalIdx( node );
    if ( gidx >= 0 && gidx < parents_->info().getTotalSz() )
	parents_->getData()[gidx] = trackingsamp_.globalIdx( parent );
}


TrcKey Horizon3D::getParent( const TrcKey& node ) const
{
    const od_int64 gidx = trackingsamp_.globalIdx( node );
    const od_int64 parentidx = parents_->getData()[gidx];
    if ( parentidx==-1 )
	return TrcKey::udf();

    return trackingsamp_.trcKeyAt( parentidx );
}


void Horizon3D::getParents( const TrcKey& node, TypeSet<TrcKey>& parents ) const
{
    if ( !parents_ || node.isUdf() ) return;

    od_int64 gidx = trackingsamp_.globalIdx( node );
    if ( gidx<0 || gidx>=parents_->info().getTotalSz() )
	return;

    while ( true )
    {
	gidx = parents_->getData()[gidx];
	if ( gidx==-1 || gidx>=parents_->info().getTotalSz() )
	    break;

	const TrcKey tk = trackingsamp_.trcKeyAt( gidx );
	if ( parents.isPresent(tk) )
	    break;

	parents.add( tk );
    }
}


namespace {

class ChildFinder : public SequentialTask
{
friend class FindTask;
friend class EM::Horizon3D;
protected:
				ChildFinder(const TrcKeySampling&,
					    const Array2D<od_int64>&,
					    Array2D<char>&);
				~ChildFinder();

    void			addTask(od_int64);
    void			taskFinished(CallBacker*);
    int				nextStep() override;

    Threads::WorkManager&	twm_;
    int				queueid_;
    const Array2D<od_int64>&	parents_;
    Array2D<char>&		children_;
    TrcKeySampling		tks_;

    Threads::Atomic<int>	nrtodo_;
    Threads::Atomic<int>	nrdone_;

    Threads::Lock		addlock_;
    Threads::Lock		finishlock_;
};


class FindTask : public Task
{
public:
FindTask( ChildFinder& finder, od_int64 pidx )
    : finder_(finder)
    , pidx_(pidx)
{
}


bool execute() override
{
    TypeSet<od_int64> nbs;
    finder_.tks_.neighbors( pidx_, nbs );
    for ( int idx=0; idx<nbs.size(); idx++ )
    {
	const od_int64 childidx = nbs[idx];
	const od_int64 parent = finder_.parents_.getData()[childidx];
	if ( parent == pidx_ )
	{
	    finder_.children_.getData()[childidx] = '1';
	    finder_.addTask( childidx );
	}
    }

    return true;
}

    od_int64		pidx_;
    ChildFinder&	finder_;
};


ChildFinder::ChildFinder( const TrcKeySampling& tks,
			  const Array2D<od_int64>& parents,
			  Array2D<char>& children )
    : SequentialTask()
    , tks_(tks)
    , parents_(parents)
    , children_(children)
    , twm_(Threads::WorkManager::twm())
{
    queueid_ =
	twm_.addQueue( Threads::WorkManager::MultiThread, "Child Finder" );
    nrdone_ = 0;
    nrtodo_ = 0;
}


ChildFinder::~ChildFinder()
{
    twm_.removeQueue( queueid_, true );
}


void ChildFinder::addTask( od_int64 pidx )
{
    Threads::Locker locker( addlock_ );
    nrtodo_++;
    locker.unlockNow();

    CallBack cb( mCB(this,ChildFinder,taskFinished) );
    Task* task = new FindTask( *this, pidx );
    twm_.addWork( Threads::Work(*task,true), &cb, queueid_,
		  false, false, true );
}


void ChildFinder::taskFinished( CallBacker* )
{
    Threads::Locker locker( finishlock_ );
    nrtodo_--;
    nrdone_++;
}


int ChildFinder::nextStep()
{
    return nrtodo_>0 ? MoreToDo() : Finished();
}

} // namespace


bool Horizon3D::selectChildren( const TrcKey& node )
{
    if ( !children_ ) return false;

    children_->setAll( '0' );
    od_int64 gidx = trackingsamp_.globalIdx( node );
    ChildFinder cf( trackingsamp_, *parents_, *children_ );
    cf.addTask( gidx );
    const bool res = cf.execute();
    if ( res )
    {
	EMObjectCallbackData cbdata;
	cbdata.event = EMObjectCallbackData::SelectionChange;
	change.trigger( cbdata );
    }

    return res;
}


Array2D<char>* Horizon3D::getChildren() const
{ return children_; }

void Horizon3D::resetChildren()
{ if ( children_ ) children_->setAll( '0' ); }


void Horizon3D::deleteChildren()
{
    if ( !children_ ) return;

    const int prevevid = EM::EMM().undo(id()).currentEventID();

    Geometry::Element* ge = geometryElement();
    setBurstAlert( true );
    if ( ge ) ge->blockCallBacks( true, false );
    const od_int64 totalnr = trackingsamp_.totalNr();
    for ( od_int64 idx=0; idx<totalnr; idx++ )
    {
	if ( children_->getData()[idx] == '0' )
	    continue;

	const TrcKey& tk = trackingsamp_.trcKeyAt( idx );
	setZ( tk, mUdf(float), true );
    }
    if ( ge ) ge->blockCallBacks( false, true );
    setBurstAlert( false );

    resetChildren();

    const int evid = EM::EMM().undo(id()).currentEventID();
    if ( prevevid != evid )
	EM::EMM().undo(id()).setUserInteractionEnd( evid );
}


void Horizon3D::setNodeLocked( const TrcKey& node, bool locked )
{
    if ( !lockednodes_ || !trackingsamp_.includes(node) )
	return;

    const od_int64 pos = trackingsamp_.globalIdx( node );
#ifdef __debug__
    if ( !lockednodes_->getData() ||
	 pos < 0 || pos >= trackingsamp_.totalNr() ||
		    pos >= lockednodes_->info().getTotalSz() )
	pErrMsg("Invalid access");
#endif

    lockednodes_->getData()[pos] = locked ? '1' : '0';
}


bool Horizon3D::isNodeLocked( const TrcKey& node ) const
{
    if ( !lockednodes_ || !trackingsamp_.includes(node) )
	return false;

    const od_int64 pos = trackingsamp_.globalIdx( node );
#ifdef __debug__
    if ( !lockednodes_->getData() ||
	 pos < 0 || pos >= trackingsamp_.totalNr() ||
		    pos >= lockednodes_->info().getTotalSz() )
	pErrMsg("Invalid access");
#endif

    return lockednodes_->getData()[pos] == '1';
}


bool Horizon3D::isNodeLocked( const PosID& posid )const
{
    const TrcKey tk = geometry_.getTrcKey( posid );
    return !tk.isUdf() ? isNodeLocked( tk ) : false;
}


void Horizon3D::lockAll()
{
    if ( !lockednodes_ ) return;

    PtrMan<EMObjectIterator> it = createIterator();
    if ( !it ) return;

    while ( true )
    {
	const PosID pid = it->next();
	if ( !pid.isValid() )
	    break;

	const Coord3 crd = getPos( pid );
	if ( !crd.isDefined() ) continue;

	const TrcKey tk( BinID::fromInt64( pid.subID() ) );
	setNodeLocked( tk, true );
    }

    haslockednodes_ = true;
    EMObjectCallbackData cbdata;
    cbdata.event = EMObjectCallbackData::LockChange;
    change.trigger( cbdata );
}


void Horizon3D::unlockAll()
{
    if ( !lockednodes_ ) return;

    lockednodes_->setAll( '0' );

    haslockednodes_ = false;
    EMObjectCallbackData cbdata;
    cbdata.event = EMObjectCallbackData::LockChange;
    change.trigger( cbdata );
}


const Array2D<char>* Horizon3D::getLockedNodes() const
{ return lockednodes_; }


void Horizon3D::setParentColor( const OD::Color& col )
{
    parentcolor_ = col;
    EMObjectCallbackData cbdata;
    cbdata.event = EMObjectCallbackData::PrefColorChange;
    change.trigger( cbdata );
}


const OD::Color& Horizon3D::getParentColor() const
{
    return parentcolor_;
}


bool Horizon3D::setPos( const PosID& pid,const Coord3& crd,bool addtoundo )
{
    return setPos( pid.subID(), crd, addtoundo );
}


bool Horizon3D::setPos( const SubID& subid,
			const Coord3& crd, bool addtoundo )
{
    const BinID bid = BinID::fromInt64( subid );
    const TrcKey tk = TrcKey( bid );
    if ( isNodeLocked(tk) )
	return false;

    if ( !arrayinited_ )
    {
	mDynamicCastGet( const Survey::Geometry3D*,geom3d,
	    Survey::GM().getGeometry(tk.geomID()) );
	if ( !geom3d ) return false;

	StepInterval<int> inlrg = geom3d->inlRange();
	StepInterval<int> trcrg = geom3d->crlRange();
	initNodeArraysSize( inlrg, trcrg );
    }

    return EMObject::setPos( subid, crd, addtoundo );
}


void Horizon3D::apply( const Pos::Filter& pf )
{
    Surface::apply( pf );
    auxdata.applyPosFilter( pf, -1 );
}


// Horizon3DGeometry
Horizon3DGeometry::Horizon3DGeometry( Surface& surf )
    : HorizonGeometry( surf )
    , step_( SI().inlStep(), SI().crlStep() )
    , loadedstep_( SI().inlStep(), SI().crlStep() )
    , checksupport_( true )
{}


Horizon3DGeometry::~Horizon3DGeometry()
{}


const Geometry::BinIDSurface* Horizon3DGeometry::geometryElement() const
{
    return sCast(const Geometry::BinIDSurface*,
		 SurfaceGeometry::geometryElement());
}


Geometry::BinIDSurface* Horizon3DGeometry::geometryElement()
{
    return sCast(Geometry::BinIDSurface*,SurfaceGeometry::geometryElement());
}


RowCol Horizon3DGeometry::loadedStep() const
{
    return loadedstep_;
}


RowCol Horizon3DGeometry::step() const
{
    return step_;
}


void Horizon3DGeometry::setStep( const RowCol& ns, const RowCol& loadedstep )
{
    if ( ns.row() && ns.col() )
    {
	step_.row() = abs( ns.row() ); step_.col() = abs( ns.col() );
    }

    if ( loadedstep.row() && loadedstep.col() )
    {
	loadedstep_.row() = abs( loadedstep.row() );
	loadedstep_.col() = abs( loadedstep.col() );
    }
}


bool Horizon3DGeometry::isFullResolution() const
{
    return loadedstep_ == step_;
}


bool Horizon3DGeometry::enableChecks( bool yn )
{
    const bool res = checksupport_;
    for ( int idx=0; idx<sections_.size(); idx++ )
	((Geometry::BinIDSurface*)sections_[idx])->checkSupport(yn);

    checksupport_ = yn;

    return res;
}


bool Horizon3DGeometry::isChecksEnabled() const
{
    return checksupport_;
}


PosID Horizon3DGeometry::getPosID( const TrcKey& trckey ) const
{
    mDynamicCastGet(const EM::Horizon*, hor, &surface_ );

    if ( trckey.geomSystem() != hor->getSurveyID() )
	return PosID::udf();

    return PosID( surface_.id(), trckey.position() );
}


TrcKey Horizon3DGeometry::getTrcKey( const PosID& pid ) const
{
    mDynamicCastGet(const EM::Horizon*, hor, &surface_ );

    const RowCol rc = pid.getRowCol();
    return TrcKey( hor->getSurveyID(), rc );
}


bool Horizon3DGeometry::isNodeOK( const PosID& pid ) const
{
    const Geometry::BinIDSurface* surf = geometryElement();
    return surf ? surf->hasSupport( pid.getRowCol() ) : false;
}


bool Horizon3DGeometry::isAtEdge( const PosID& pid ) const
{
    if ( !surface_.isDefined( pid ) )
	return false;

    return !surface_.isDefined(getNeighbor(pid,RowCol(0,1))) ||
	   !surface_.isDefined(getNeighbor(pid,RowCol(1,0))) ||
	   !surface_.isDefined(getNeighbor(pid,RowCol(0,-1))) ||
	   !surface_.isDefined(getNeighbor(pid,RowCol(-1,0)));
}


PosID Horizon3DGeometry::getNeighbor( const PosID& posid,
				      const RowCol& dir ) const
{
    RowCol diff(0,0);
    if ( dir.row()>0 ) diff.row() = step_.row();
    else if ( dir.row()<0 ) diff.row() = -step_.row();

    if ( dir.col()>0 ) diff.col() = step_.col();
    else if ( dir.col()<0 ) diff.col() = -step_.col();

    TypeSet<PosID> aliases;
    getLinkedPos( posid, aliases );
    aliases += posid;

    const int nraliases = aliases.size();
    for ( int idx=0; idx<nraliases; idx++ )
    {
	const RowCol ownrc = aliases[idx].getRowCol();
	const RowCol neigborrc = ownrc+diff;
	if ( surface_.isDefined(neigborrc.toInt64()) )
	{
	    return PosID( surface_.id(), neigborrc );
	}
    }

    const RowCol ownrc = posid.getRowCol();
    const RowCol neigborrc = ownrc+diff;
    return PosID( surface_.id(), neigborrc );
}


int Horizon3DGeometry::getConnectedPos( const PosID& posid,
					TypeSet<PosID>* res ) const
{
    int rescount = 0;
    const TypeSet<RowCol>& dirs = RowCol::clockWiseSequence();
    for ( int idx=dirs.size()-1; idx>=0; idx-- )
    {
	const PosID neighbor = getNeighbor( posid, dirs[idx] );
	if ( surface_.isDefined( neighbor ) )
	{
	    rescount++;
	    if ( res ) (*res) += neighbor;
	}
    }

    return rescount;
}


Geometry::BinIDSurface* Horizon3DGeometry::createGeometryElement() const
{
    Geometry::BinIDSurface* res = new Geometry::BinIDSurface( loadedstep_ );
    res->checkSupport( checksupport_ );
    return res;
}


void Horizon3DGeometry::getDataPointSet( DataPointSet& dps, float shift ) const
{
    BinIDValueSet& bidvalset = dps.bivSet();
    bidvalset.setNrVals( 1 );
    const int nrknots = geometryElement()->nrKnots();
    for ( int idx=0; idx<nrknots; idx++ )
    {
	const RowCol bid = geometryElement()->getKnotRowCol( idx );
	Coord3 coord = geometryElement()->getKnot( bid, false );
	bidvalset.add( bid, (float) coord.z_ + shift );
    }
    dps.dataChanged();
}


bool Horizon3DGeometry::getBoundingPolygon( Pick::Set& set ) const
{
    set.setEmpty();
    const Geometry::BinIDSurface* surf = geometryElement();
    if ( !surf ) return false;

    StepInterval<int> rowrg = rowRange();
    StepInterval<int> colrg = colRange( rowrg.start_ );
    SubID subid; PosID posid;
    bool nodefound = false;
    for ( int row=rowrg.start_; row<=rowrg.stop_; row+=rowrg.step_ )
    {
	for ( int col=colrg.start_; col<=colrg.stop_; col+=colrg.step_ )
	{
	    subid = RowCol( row, col ).toInt64();
	    posid = PosID( surface_.id(), subid );
	    if ( isNodeOK(posid) && isAtEdge(posid) )
	    {
		nodefound = true;
		break;
	    }
	}

	if ( nodefound ) break;
    }

    if ( !nodefound )
	return false;

    const PosID firstposid = posid;
    while ( true )
    {
	Coord3 pos = surf->getKnot( posid.getRowCol(), false );
	set.add( Pick::Location(pos) );

	nodefound = false;
	const TypeSet<RowCol>& dirs = RowCol::clockWiseSequence();
	if ( dirs.size() != 8 )
	    return false;

	for ( int idx=0; idx<dirs.size(); idx++ )
	{
	    PosID curposid, leftposid, rightposid;
	    curposid = leftposid = rightposid = posid;
	    RowCol rcol = curposid.getRowCol();
	    RowCol currcol = rcol + dirs[idx];
	    int leftidx = idx ? idx - 1 : 7;
	    int rightidx = idx < 7 ? idx + 1 : 0;
	    RowCol leftrcol = rcol + dirs[leftidx];
	    RowCol rightrcol = rcol + dirs[rightidx];
	    curposid.setSubID( currcol.toInt64() );
	    leftposid.setSubID( leftrcol.toInt64() );
	    rightposid.setSubID( rightrcol.toInt64() );
	    if ( !isAtEdge(curposid) )
		continue;

	    if ( !surface_.isDefined(leftposid) || !isNodeOK(leftposid) )
		continue;

	    if ( !surface_.isDefined(rightposid) || !isNodeOK(rightposid) )
	    {
		posid = curposid;
		nodefound = true;
		break;
	    }
	}

	if ( posid == firstposid || !nodefound || set.size() > 100000 )
	    break;
    }

    if ( set.isPolygon() )
    {
	if ( set.disp3d().polyDisp() )
	    set.disp3d().polyDisp()->connect_ = Pick::Set::Connection::Close;

	if ( set.disp2d().polyDisp() )
	    set.disp2d().polyDisp()->connect_ = Pick::Set::Connection::Close;
    }

    return set.size() ? true : false;
}


void Horizon3DGeometry::fillBinIDValueSet( BinIDValueSet& bivs,
					   Pos::Provider3D* prov ) const
{
    PtrMan<EMObjectIterator> it = createIterator();
    if ( !it ) return;

    while ( true )
    {
	const PosID pid = it->next();
	if ( !pid.isValid() )
	    break;

	const Coord3 crd = surface_.getPos( pid );
	if ( crd.isDefined() )
	{
	    BinID bid = BinID::fromInt64( pid.subID() );
	    const bool isinside = prov ? prov->includes( bid ) : true;
	    if ( isinside )
		bivs.add( bid, (float) crd.z_ );
	}
    }
}


EMObjectIterator* Horizon3DGeometry::createIterator(
			const TrcKeyZSampling* tkzs ) const
{
    if ( !tkzs )
	return new RowColIterator( surface_, tkzs );

    const StepInterval<int> rowrg = tkzs->hsamp_.inlRange();
    const StepInterval<int> colrg = tkzs->hsamp_.crlRange();
    return new RowColIterator( surface_, rowrg, colrg );
}


const Geometry::BinIDSurface*
		    Horizon3DGeometry::sectionGeometry( const SectionID& ) const
{
    return geometryElement();
}


Geometry::BinIDSurface* Horizon3DGeometry::sectionGeometry( const SectionID& )
{
    return geometryElement();
}


bool Horizon3DGeometry::removeSection( const SectionID&, bool hist )
{
    return false;
}


EM::SectionID Horizon3DGeometry::cloneSection( const SectionID& )
{
    return SectionID::udf();
}


// Horizon3DAscIO
Horizon3DAscIO::Horizon3DAscIO( const Table::FormatDesc& fd,
				const char* filenm )
    : Table::AscIO(fd)
    , ownedstrm_(filenm)
    , strm_(&ownedstrm_)
{}


Horizon3DAscIO::Horizon3DAscIO( const Table::FormatDesc& fd, od_istream& strm )
    : Table::AscIO(fd)
    , strm_(&strm)
{}


Horizon3DAscIO::~Horizon3DAscIO()
{}


const char* Horizon3DAscIO::sKeyFormatStr()
{ return "Horizon3D"; }

const char* Horizon3DAscIO::sKeyAttribFormatStr()
{ return "Horizon3DAttributes"; }


Table::FormatDesc* Horizon3DAscIO::getDesc()
{
    Table::FormatDesc* fd = new Table::FormatDesc( "Horizon3D" );
    fd->headerinfos_ += new Table::TargetInfo( "Undefined Value",
			StringInpSpec(sKey::FloatUdf()), Table::Required );
    BufferStringSet attrnms;
    createDescBody( fd, attrnms );
    return fd;
}


void Horizon3DAscIO::createDescBody( Table::FormatDesc* fd,
				     const BufferStringSet& attrnms )
{
    fd->bodyinfos_ += Table::TargetInfo::mkHorPosition( true );

    for ( int idx=0; idx<attrnms.size(); idx++ )
    {
	const BufferString& fldname = attrnms.get( idx );
	Table::TargetInfo* ti;
	if ( fldname == sKey::ZValue() )
	    ti = Table::TargetInfo::mkZPosition( true );
	else
	{
	    ti = new Table::TargetInfo( fldname.buf(), FloatInpSpec(),
					Table::Required );
	    if ( fldname == sKey::Time() )
		ti->setPropertyType( Mnemonic::Time );
	    else if ( fldname == sKey::Depth() )
		ti->setPropertyType( Mnemonic::Dist );

	}

	fd->bodyinfos_ += ti;
    }
}


void Horizon3DAscIO::updateDesc( Table::FormatDesc& fd,
				 const BufferStringSet& attrnms )
{
    fd.bodyinfos_.erase();
    createDescBody( &fd, attrnms );
}


#define mErrRet(s) { if ( s ) errmsg_ = s; return 0; }

bool Horizon3DAscIO::isXY() const
{
    return formOf( false, 0 ) == 0;
}


const UnitOfMeasure* Horizon3DAscIO::getSelZUnit() const
{
    const UnitOfMeasure* selunit = fd_.bodyinfos_.validIdx(1) ?
	fd_.bodyinfos_[1]->selection_.unit_ : nullptr;
    if ( !selunit )
	selunit = UnitOfMeasure::surveyDefTimeUnit();

    return selunit;
}


bool Horizon3DAscIO::readHeader()
{
    if ( !strm_ || !getHdrVals(*strm_) )
	return false;

    udfval_ = getFValue( 0 );
    finishedreadingheader_ = true;
    return true;
}


void Horizon3DAscIO::prepareForBody( float udfval )
{
    const Table::TargetInfo* sepinfo = fd_.headerinfos_.isEmpty()
				? nullptr : fd_.headerinfos_.first();
    if ( sepinfo && sepinfo->name()=="Field separator" )
    {
	const BufferString val = sepinfo->selection_.getVal( 0 );
	iscsv_ = val.startsWith( "Com" );
    }

    udfval_ = udfval;
    finishedreadingheader_ = true;
    hdrread_ = true;
}


int Horizon3DAscIO::getNextLine( Coord& pos, TypeSet<float>& data )
{
    data.erase();
    if ( !strm_ )
	return -1;

    if ( !finishedreadingheader_ )
    {
	if ( !getHdrVals(*strm_) )
	    return -1;

	udfval_ = getFValue( 0 );
	finishedreadingheader_ = true;
    }

    const int ret = getNextBodyVals( *strm_ );
    const int nrattribs = fd_.bodyinfos_.size() - 1;
    if ( ret <= 0 || nrattribs < 1 )
	return ret;

    pos = getPos( 0, 1, udfval_ );
    for ( int idx=0; idx<nrattribs; idx++ )
	data += getFValue( idx+2, udfval_ );

    return ret;
}

} // namespace EM
