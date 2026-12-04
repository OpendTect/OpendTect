/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "viscoord.h"

#include "paralleltask.h"
#include "stringview.h"
#include "visdataman.h"


mImplFactory( visBase::Coordinates, visBase::Coordinates::factory )

RefMan<visBase::Coordinates> visBase::Coordinates::create(
						const char* backendkey )
{
    return RefMan<Coordinates>(
		dynamic_cast<Coordinates*>(createInternal(backendkey)) );
}


visBase::DataObject* visBase::Coordinates::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Coordinates> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Coordinates::getStaticClassName()
{
    return "visBase::Coordinates";
}


const char* visBase::Coordinates::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Coordinates::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Coordinates::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


namespace visBase
{

class SetOrGetCoordinates: public ParallelTask
{
public:
		SetOrGetCoordinates(Coordinates*,const od_int64 size,
			const Coord3* inpositions =nullptr,
			TypeSet<Coord3>* outpositions =nullptr,int startidx=0,
			bool scenespace =false);

    od_int64	totalNr() const override { return totalnrcoords_; }
    void	setWithSingleCoord( const Coord3 coord )
		{ singlecoord_ = coord; setwithsinglecoord_ = true; }

protected:
    bool	doWork(od_int64 start,od_int64 stop,int) override;
    od_int64	nrIterations() const override { return totalnrcoords_; }

private:
    Coordinates*		coordinates_;
    TypeSet<Coord3>*		outpositions_;
    const Coord3*		inpositions_;
    Threads::Atomic<od_int64>	totalnrcoords_;
    Coord3			singlecoord_;
    bool			setwithsinglecoord_;
    const int			startidx_;
    bool			scenespace_;
};


SetOrGetCoordinates::SetOrGetCoordinates( Coordinates* p, const od_int64 size,
					  const Coord3* inpositions,
					  TypeSet<Coord3>* outpositions,
					  int startidx,
					  bool scenespace )
    : coordinates_( p )
    , totalnrcoords_( size )
    , inpositions_( inpositions )
    , outpositions_( outpositions )
    , setwithsinglecoord_( false )
    , singlecoord_( Coord3( 0,0,0 ) )
    , startidx_( startidx )
    , scenespace_( scenespace )
{
    if ( outpositions ) outpositions->setSize( size, Coord3::udf() );
    if ( (startidx_+size)>=p->size() )
	p->resizeArray( startidx_+size );
}


bool SetOrGetCoordinates::doWork(od_int64 start,od_int64 stop,int)
{
    if ( !inpositions_ && !outpositions_ )
	return false;

    for ( int idx=sCast(int,start); idx<=sCast(int,stop); idx++ )
    {
	if ( inpositions_ )
	{
	    const Coord3& pos = setwithsinglecoord_ ?
				singlecoord_ : inpositions_[idx];

	    coordinates_->setPosWithoutLock( startidx_+idx,
					     pos, scenespace_ );
	}
	else
	{
	     (*outpositions_)[idx] = coordinates_->getPos( startidx_+ idx );
	}
    }
    return true;
}


Coordinates::Coordinates( const char* backendkey )
    : DataObject( backendkey )
    , change(this)
{
}


Coordinates::~Coordinates()
{
}


void Coordinates::copyFrom( const Coordinates& nc )
{
    Threads::MutexLocker lock( mutex_ );
    Threads::MutexLocker nclock( nc.mutex_ );

    copyArrayFrom( nc );
    unusedcoords_ = nc.unusedcoords_;
}


int Coordinates::arraySize() const
{
    return 0;
}


void Coordinates::resizeArray( int )
{
}


void Coordinates::clearArray()
{
}


void Coordinates::pushArray( const Coord3& )
{
}


void Coordinates::insertArray( int, const Coord3& )
{
}


void Coordinates::setArrayPos( int, const Coord3& )
{
}


Coord3 Coordinates::getArrayPos( int ) const
{
    return Coord3::udf();
}


bool Coordinates::isArrayPosDefined( int ) const
{
    return false;
}


void Coordinates::eraseArray( int )
{
}


void Coordinates::dirtyArray() const
{
}


void Coordinates::copyArrayFrom( const Coordinates& )
{
}


void Coordinates::setArrayAllZ( const float*, int, float, float, bool )
{
}


void Coordinates::setDisplayTransformation( const mVisTrans* nt )
{
    if ( nt==transformation_.ptr() )
	return;

    TypeSet<Coord3> worldpos;
    worldpos.setSize( arraySize() );
    getPositions(worldpos);

    transformation_ = nt;

    setPositions(worldpos);

    change.trigger();
}


const mVisTrans*  Coordinates::getDisplayTransformation() const
{
    return transformation_.ptr();
}


int Coordinates::size(bool includedeleted) const
{
    return arraySize() -(includedeleted ? 0 : unusedcoords_.size());
}


void Coordinates::setEmpty()
{
    Threads::MutexLocker lock( mutex_ );

    unusedcoords_.erase();
    clearArray();

    change.trigger();

}


int Coordinates::nextID( int previd ) const
{
    Threads::MutexLocker lock( mutex_ );

    const int sz = arraySize();

    int res = previd+1;
    while ( res<sz )
    {
	if ( !unusedcoords_.isPresent(res) )
	    return res;
	else
	    res++;
    }

    return -1;
}


int Coordinates::addPos( const Coord3& pos )
{
    Threads::MutexLocker lock( mutex_ );
    const int nrunused = unusedcoords_.size();
    if ( nrunused )
    {
	int res = unusedcoords_.pop();
	setPosWithoutLock( res, pos, false );
	return res;
    }

    Coord3 postoset = pos;
    if ( postoset.isDefined() )
	Transformation::transform( transformation_.ptr(), postoset );

    pushArray( postoset );

    change.trigger();
    return arraySize()-1;
}


void Coordinates::insertPos( int idx, const Coord3& pos )
{
    Threads::MutexLocker lock( mutex_ );

    if ( unusedcoords_.isPresent(idx) || arraySize()<idx )
	return;

    Coord3 postoset = pos;
    if ( postoset.isDefined() && transformation_ )
	transformation_->transform(postoset);

    insertArray( idx, postoset );

    for ( int idy = unusedcoords_.size()-1; idy>=0; idy-- )
    {
	if ( unusedcoords_[idy]>=idx )
	    unusedcoords_[idy]++;
    }

    dirtyArray();

}


Coord3 Coordinates::getPos( int idx, bool scenespace ) const
{
    if ( idx >= arraySize() )
	return Coord3::udf();

    Coord3 res = getArrayPos( idx );
    if ( res.isDefined() )
    {
	if ( transformation_ && !scenespace )
	    transformation_->transformBack( res );
    }

    return res;
}


bool Coordinates::isDefined( int idx ) const
{
    Threads::MutexLocker lock( mutex_ );
    if ( idx<0 || idx>=arraySize() ||
	 unusedcoords_.isPresent( idx ) )
	return false;

    return isArrayPosDefined( idx );
}


void Coordinates::setPos( int idx, const Coord3& pos )
{
    Threads::MutexLocker lock( mutex_ );
    setPosWithoutLock(idx,pos,false);
    change.trigger();
}


void Coordinates::setPosWithoutLock( int idx, const Coord3& pos,
				     bool scenespace )
{
    if ( unusedcoords_.isPresent(idx) )
	return;

    for ( int idy=arraySize(); idy<idx; idy++ )
	unusedcoords_ += idy;

    Coord3 postoset = pos;
    if ( !scenespace && postoset.isDefined() && transformation_ )
	transformation_->transform( postoset );

    setArrayPos( idx, postoset );

    const int unusedidx = unusedcoords_.indexOf(idx);
    if ( unusedidx!=-1 )
	unusedcoords_.removeSingle( unusedidx );

}


void Coordinates::removePos( int idx, bool keepidxafter )
{
    Threads::MutexLocker lock( mutex_ );
    const int nrcoords = arraySize();
    if ( idx>=nrcoords || idx<0 )
    {
	pErrMsg("Invalid index");
	return;
    }

    if ( idx==nrcoords-1 )
    {
	resizeArray( idx );

	unusedcoords_ -= idx;
    }
    else if ( keepidxafter )
	unusedcoords_ += idx;
    else
    {
	if ( idx<arraySize() )
	{
	    eraseArray( idx );

	    for ( int idy=unusedcoords_.size()-1; idy>=0; idy-- )
	    {
		if ( unusedcoords_[idy]>idx )
		    unusedcoords_[idy]--;
	    }
	}
    }

    change.trigger();
}


void Coordinates::removeAfter( int idx )
{
    Threads::MutexLocker lock( mutex_ );
    if ( idx<-1 || idx>=arraySize()-1 )
	return;

    resizeArray( idx+1 );

    for ( int idy=0; idy<unusedcoords_.size(); idy++ )
    {
	if ( unusedcoords_[idy]>idx )
	    unusedcoords_.removeSingle(idy--);
    }

    dirty();

    change.trigger();

}


void Coordinates::setAllZ( const float* vals, int sz, bool dotransf )
{
    Threads::MutexLocker lock( mutex_ );
    const float scale = transformation_ ? transformation_->getScale().z_ : 1.f;
    const float trans = transformation_ ? transformation_->getTranslation().z_
					: 0.f;
    setArrayAllZ( vals, sz, scale, trans, dotransf && transformation_ );
}


void Coordinates::getPositions(TypeSet<Coord3>& res) const
{
    Threads::MutexLocker lock(mutex_);

    SetOrGetCoordinates getcoordinates( const_cast<Coordinates*>(this),
	arraySize(), 0, &res );

    getcoordinates.execute();
}


void Coordinates::setPositions( const TypeSet<Coord3>& pos)
{
    setPositions( pos.arr(), pos.size(), 0 );
}


void Coordinates::setPositions( const Coord3* pos, int sz, int start,
				bool scenespace )
{
    if ( sz==0 ) return;

    Threads::MutexLocker lock( mutex_ );

    SetOrGetCoordinates setcoordinates( this, sz, pos, 0, start, scenespace );
    setcoordinates.execute();

    change.trigger();
}


void Coordinates::setAllPositions( const Coord3& pos, int sz, int start )
{
    Threads::MutexLocker lock( mutex_ );
    SetOrGetCoordinates setcoordinates( this,sz,0 );
    setcoordinates.setWithSingleCoord( pos );

    setcoordinates.execute();

    change.trigger();
}


void Coordinates::dirty() const
{
    dirtyArray();
}


// CoordListAdapter

CoordListAdapter::CoordListAdapter( Coordinates& c )
    : coords_(&c)
{
}


CoordListAdapter::~CoordListAdapter()
{
}


int CoordListAdapter::nextID( int previd ) const
{ return coords_->nextID( previd ); }


int CoordListAdapter::add( const Coord3& p )
{ return coords_->addPos( p ); }


void CoordListAdapter::addValue( int idx, const Coord3& p )
{
    pErrMsg("Not implemented");
}


Coord3 CoordListAdapter::get( int idx ) const
{ return coords_->getPos( idx, false ); }


bool CoordListAdapter::isDefined( int idx ) const
{ return coords_->isDefined( idx ); }


void CoordListAdapter::set( int idx, const Coord3& p )
{ coords_->setPos( idx, p ); }


void CoordListAdapter::remove( int idx )
{
    coords_->removePos( idx, true );
}

void CoordListAdapter::remove(const TypeSet<int>& idxs)
{
    for ( int idx = idxs.size()-1; idx>=0; idx-- )
	coords_->removePos( idxs[idx], true );
}

} // namespace visBase
