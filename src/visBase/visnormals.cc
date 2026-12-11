/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visnormals.h"

#include "paralleltask.h"
#include "stringview.h"
#include "thread.h"
#include "trigonometry.h"
#include "visdataman.h"


mImplFactory( visBase::Normals, visBase::Normals::factory )

RefMan<visBase::Normals> visBase::Normals::create( const char* backendkey )
{
    return RefMan<Normals>(
		dynamic_cast<Normals*>(createInternal(backendkey)) );
}


visBase::DataObject* visBase::Normals::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Normals> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Normals::getStaticClassName()
{
    return "visBase::Normals";
}


const char* visBase::Normals::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Normals::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Normals::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


namespace visBase
{

class DoTransformation: public ParallelTask
{
public:
		DoTransformation(Normals*,const od_int64 size,
				 const mVisTrans* oldtrans,
				 const mVisTrans* newtrans);

    od_int64	totalNr() const override { return totalnrcoords_; }

protected:
    bool	doWork(od_int64 start,od_int64 stop,int) override;
    od_int64	nrIterations() const override { return totalnrcoords_; }

private:
    Normals*			normals_;
    Threads::Atomic<od_int64>	totalnrcoords_;
    const mVisTrans*		oldtrans_;
    const mVisTrans*		newtrans_;

};


DoTransformation::DoTransformation( Normals* p, const od_int64 size,
			const mVisTrans* oldtrans, const mVisTrans* newtrans )
    : normals_(p)
    , totalnrcoords_(size)
    , oldtrans_(oldtrans)
    , newtrans_(newtrans)
{
}


bool DoTransformation::doWork( od_int64 start, od_int64 stop, int )
{
    for ( int idx=int(start); idx<=int(stop); idx++ )
    {
	Coord3 normal = normals_->getArrayNormal( idx );
	if ( !normal.isDefined() )
	    continue;

	Transformation::transformBackNormal( oldtrans_, normal );
	Transformation::transformNormal( newtrans_, normal );
	normals_->setArrayNormal( idx, normal.normalize() );
    }

    return true;
}


Normals::Normals( const char* backendkey )
    : DataObject(backendkey)
{
}


Normals::~Normals()
{
}


int Normals::arraySize() const
{
    return 0;
}


void Normals::resizeArray( int )
{
}


void Normals::clearArray()
{
}


void Normals::pushArray( const Coord3& )
{
}


void Normals::setArrayNormal( int, const Coord3& )
{
}


Coord3 Normals::getArrayNormal( int ) const
{
    return Coord3::udf();
}


void Normals::popArray()
{
}


int Normals::nextID( int previd ) const
{
    Threads::MutexLocker lock( mutex_ );

    const int sz = nrNormals();

    int res = previd+1;
    while ( res<sz )
    {
	if ( unusednormals_.indexOf(res)==-1 )
	    return res;

	res++;
    }

    return -1;
}


void Normals::setNormal( int idx, const Coord3& n )
{
    Coord3 transformed( n );
    Transformation::transformNormal( transformation_.ptr(), transformed );
    if ( transformation_ )
	transformed = transformed.normalize();

    Threads::MutexLocker lock( mutex_ );
    for ( int idy=arraySize(); idy<=idx; idy++ )
    {
	if ( idy<idx )
	    unusednormals_ += idy;

	pushArray( Coord3::udf() );
    }

    setArrayNormal( idx, transformed );
    const int unusedidx = unusednormals_.indexOf( idx );
    if ( unusedidx>=0 )
	unusednormals_.removeSingle( unusedidx );
}


int Normals::nrNormals() const
{
    return arraySize();
}


void Normals::clear()
{
    Threads::MutexLocker lock( mutex_ );
    clearArray();
    unusednormals_.erase();
}


void Normals::inverse()
{
    Threads::MutexLocker lock( mutex_ );
    for ( int idx=arraySize()-1; idx>=0; idx-- )
    {
	const Coord3 normal = getArrayNormal( idx );
	if ( normal.isDefined() )
	    setArrayNormal( idx, normal * -1. );
    }
}


void Normals::setAll( const Coord3* coords, int nmsz )
{
    Threads::MutexLocker lock( mutex_ );
    if ( nmsz!=arraySize() )
	resizeArray( nmsz );

    unusednormals_.erase();

    for ( int idx=0; idx<nmsz; idx++ )
	setArrayNormal( idx, coords[idx] );
}


void Normals::setAll( const Coord3& coord, int nmsz )
{
    Threads::MutexLocker lock( mutex_ );
    if ( nmsz!=arraySize() )
	resizeArray( nmsz );

    unusednormals_.erase();

    for ( int idx=0; idx<nmsz; idx++ )
	setArrayNormal( idx, coord );
}


void Normals::setAll( const float* vals, int coord3sz )
{
    Threads::MutexLocker lock( mutex_ );
    if ( coord3sz!=arraySize() )
	resizeArray( coord3sz );

    unusednormals_.erase();

    for ( int idx=0; idx<coord3sz; idx++ )
	setArrayNormal( idx, Coord3(vals[idx*3],vals[idx*3+1],vals[idx*3+2]) );
}


int Normals::addNormal( const Coord3& n )
{
    Coord3 transformed( n );
    Transformation::transformNormal( transformation_.ptr(), transformed );

    Threads::MutexLocker lock( mutex_ );
    pushArray( transformed );
    return arraySize()-1;
}


void Normals::addNormalValue( int idx, const Coord3& n )
{
    Coord3 transformed( n );
    Transformation::transformNormal( transformation_.ptr(), transformed );

    Threads::MutexLocker lock( mutex_ );
    if ( idx>=arraySize() )
    {
	pushArray( transformed );
	return;
    }

    const Coord3 cur = getArrayNormal( idx );
    if ( mIsUdf(cur.x_) )
	setArrayNormal( idx, transformed );
    else
	setArrayNormal( idx, cur+transformed );
}


void Normals::removeNormal( int idx )
{
    Threads::MutexLocker lock( mutex_ );
    const int nrnormals = arraySize();
    if ( idx<0 || idx>=nrnormals )
    {
	pErrMsg("Invalid index");
	return;
    }

    if ( idx==nrnormals-1 )
    {
	popArray();
	const int unusedidx = unusednormals_.indexOf( idx );
	if ( unusedidx>=0 )
	    unusednormals_.removeSingle( unusedidx );
    }
    else
    {
	if ( unusednormals_.indexOf(idx)<0 )
	    unusednormals_ += idx;
	setArrayNormal( idx, Coord3::udf() );
    }
}


Coord3 Normals::getNormal( int idx ) const
{
    Threads::MutexLocker lock( mutex_ );
    if ( idx>=arraySize() )
	return Coord3::udf();

    Coord3 res = getArrayNormal( idx );
    if ( mIsUdf(res) )
	return Coord3::udf();

    Transformation::transformBackNormal( transformation_.ptr(), res );
    return res;
}


void Normals::setDisplayTransformation( const mVisTrans* nt )
{
    if ( nt==transformation_.ptr() )
	return;

    DoTransformation dotf( this, nrNormals(), transformation_.ptr(), nt );
    TaskRunner taskrunner;
    TaskRunner::execute( &taskrunner, dotf );

    transformation_ = nt;
}


NormalListAdapter::NormalListAdapter( Normals& n )
    : normals_(&n)
{
}


NormalListAdapter::~NormalListAdapter()
{
}


void NormalListAdapter::remove( const TypeSet<int>& idxs )
{
    for ( int idx=idxs.size()-1; idx>=0; idx-- )
    {
	if ( idxs[idx]<normals_->nrNormals() )
	    normals_->removeNormal( idxs[idx] );
    }
}

} // namespace visBase
