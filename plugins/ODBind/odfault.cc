/*+
________________________________________________________________________________

 Copyright:  (C) 2022 dGB Beheer B.V.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <https://www.gnu.org/licenses/>.
________________________________________________________________________________

-*/

#include "coord.h"
#include "emioobjinfo.h"
#include "emfaultstickset.h"
#include "emmanager.h"
#include "emobject.h"
#include "emsurfacetr.h"
#include "faultstickset.h"
#include "ioman.h"
#include "ioobj.h"
#include "math2.h"
#include "odjson.h"
#include "survinfo.h"
#include "zdomain.h"

#include "odsurvey.h"
#include "odfault.h"

// #ifdef __win__
//     template class __declspec(dllimport) ValueSeries<float>;
// #endif

const char* odFault3D::translatorGrp()
{
    return EMFault3DTranslatorGroup::sGroupName();
}


const char* odFaultStickSet::translatorGrp()
{
    return EMFaultStickSetTranslatorGroup::sGroupName();
}


odFaultObject::odFaultObject( const odSurvey& thesurvey, const char* name,
			const char* tgname )
    : odSurveyObject(thesurvey, name, tgname)
{}


odFaultObject::odFaultObject( const odSurvey& thesurvey, const char* name,
			const char* tgname, bool overwrite )
    : odSurveyObject(thesurvey, name, tgname, overwrite)
{}


odFaultObject::~odFaultObject()
{}


void odFaultObject::getFeature( OD::JSON::Object& jsobj, bool towgs ) const
{
    errmsg_.setEmpty();
    jsobj.set( "type", "Feature" );
    auto* info = new OD::JSON::Object;
    getInfo( *info );
    jsobj.set( "properties", info );
    auto* geom = new OD::JSON::Object;
    geom->set( "type", "MultiLineString" );
    auto* coords = new OD::JSON::Array( false );
    getPoints( *coords, towgs );
    geom->set( "coordinates", coords );
    jsobj.set( "geometry", geom );
}


void odFaultObject::getPoints( OD::JSON::Array& jsarr, bool towgs ) const
{
    errmsg_.setEmpty();
    survey_.activate();
    ConstRefMan<EM::EMObject> emobj;
    const auto* fss = stickset( emobj );
    if ( !fss )
    {
	errmsg_ = "Bad stick set";
	return;
    }

    for ( int idx=0; idx<fss->nrSticks(); idx++ )
    {
	TypeSet<Coord> coords;
	const Geometry::FaultStick* stick = fss->getStick( idx );
	if ( !stick )
	    continue;

	const TypeSet<LocationBase>& locs = stick->locs_;
	for ( const auto& loc : locs )
	    coords += loc.pos();

	auto* jscoords = new OD::JSON::Array( false );
	survey_.makeCoordsList( *jscoords, coords, towgs );
	jsarr.add( jscoords );
    }
}


int odFaultObject::getNrSticks() const
{
    errmsg_.setEmpty();
    survey_.activate();
    ConstRefMan<EM::EMObject> emobj;
    const auto* fss = stickset( emobj );
    if ( !fss )
    {
	errmsg_ = "Bad stick set";
	return -1;
    }

    return fss->nrSticks();
}


void odFaultObject::getStick( int idx, hAllocator allocator ) const
{
    errmsg_.setEmpty();
    survey_.activate();
    ConstRefMan<EM::EMObject> emobj;
    const auto* fss = stickset( emobj );
    if ( !fss )
    {
	errmsg_ = "Bad stick set";
	return;
    }

    if ( idx<0 || idx>=fss->nrSticks() )
    {
	errmsg_ = "Bad stick index";
	return;
    }

    const int ndim_xy = 1;
    mAllocLargeVarLenArr( int, dims_xy, ndim_xy )
    if ( !mIsVarLenArrOK(dims_xy) )
	return;

    const Geometry::FaultStick* stick = fss->getStick( idx );
    if ( !stick )
	return;

    const ZDomain::Info& zdom = emobj->zDomain();
    const float zfac = zdom.isTime() ? (float) zdom.userFactor() : 1.f;

    dims_xy[0] = stick->size();
    double* xdata =
	static_cast<double*>(allocator(ndim_xy, dims_xy.ptr(), 'd'));
    double* ydata =
	static_cast<double*>(allocator(ndim_xy, dims_xy.ptr(), 'd'));
    double* zdata =
	static_cast<double*>(allocator(ndim_xy, dims_xy.ptr(), 'd'));
    const TypeSet<LocationBase>& locs = stick->locs_;
    for ( const auto& loc : locs )
    {
	const Coord3& crd = loc.pos();
        *xdata++ = crd.x_;
        *ydata++ = crd.y_;
        *zdata++ = crd.z_ * zfac;
    }
}


const Geometry::FaultStickSet* odFaultObject::stickset(
				ConstRefMan<EM::EMObject>& emobj ) const
{
    ConstPtrMan<IOObj> ioobj( ioobj_ptr() );
    if ( !ioobj )
	return nullptr;

    // The manager keeps no reference: the caller holds the object while it
    // reads the returned sticks
    emobj = EM::EMM().loadIfNotFullyLoaded( ioobj->key() );
    if ( !emobj )
	return nullptr;

    mDynamicCastGet(const Geometry::FaultStickSet*,fss,
		    emobj->geometryElement())
    return fss;
}


odFault3D::odFault3D( const odSurvey& thesurvey, const char* name )
    : odFaultObject(thesurvey, name, translatorGrp())
{
    ConstPtrMan<IOObj> ioobj( ioobj_ptr() );
    if ( !ioobj )
	return;

    const EM::IOObjInfo eminfo( ioobj.ptr() );
    if ( !eminfo.isOK() )
    {
	if ( errmsg_.isEmpty() )
	    errmsg_ = "Error opening Fault3D: ";

	errmsg_.add( "invalid eminfo." );
    }
}


odFault3D::odFault3D( const odSurvey& thesurvey, const char* name,
			  const StepInterval<int>& inl_rg,
			  const StepInterval<int>& crl_rg, bool overwrite )
    : odFaultObject(thesurvey, name, translatorGrp(), overwrite)
{
}


odFault3D::~odFault3D()
{
}


void odFault3D::getInfo( OD::JSON::Object& jsobj ) const
{
    errmsg_.setEmpty();
    jsobj.setEmpty();
    ConstPtrMan<IOObj> ioobj( ioobj_ptr() );
    jsobj.set( "name", getName().buf() );
    if ( ioobj )
    {
	const EM::IOObjInfo eminfo( ioobj.ptr() );
	jsobj.set( "stick_count", eminfo.nrSticks() );
	jsobj.set( "inl_range", eminfo.getInlRange() );
	jsobj.set( "crl_range", eminfo.getCrlRange() );
	Interval<float> zrg = eminfo.getZRange();
	if ( zrg.isUdf() )
	    jsobj.set( "z_range", "[]" );
	else
	{
	    zrg.start_ *= SI().showZ2UserFactor();
	    zrg.stop_ *= SI().showZ2UserFactor();
	    jsobj.set( "z_range", zrg );
	}
    }
}


odFaultStickSet::odFaultStickSet( const odSurvey& thesurvey, const char* name )
    : odFaultObject(thesurvey, name, translatorGrp())
{
    ConstPtrMan<IOObj> ioobj( ioobj_ptr() );
    if ( !ioobj )
	return;

    const EM::IOObjInfo eminfo( ioobj.ptr() );
    if ( !eminfo.isOK() )
    {
	if ( errmsg_.isEmpty() )
	    errmsg_ = "Error opening fault stickset: ";

	errmsg_.add( "invalid eminfo." );
    }
}


odFaultStickSet::odFaultStickSet( const odSurvey& thesurvey, const char* name,
				  const double* x, const double* y,
				  const double* z, const int* sizes,
				  int nrsticks, bool overwrite )
    : odFaultObject(thesurvey, name, translatorGrp(), overwrite)
{
    if ( !errmsg_.isEmpty() )
	return;

    if ( !x || !y || !z || !sizes || nrsticks < 1 )
    {
	errmsg_ = "odFaultStickSet::odFaultStickSet - "
		  "a fault stick set needs at least one stick.";
	return;
    }

    int knotidx = 0;
    for ( int sticknr=0; sticknr<nrsticks; sticknr++ )
    {
	if ( sizes[sticknr] < 1 )
	{
	    errmsg_ = "odFaultStickSet::odFaultStickSet - "
		      "a fault stick needs at least one point.";
	    return;
	}

	for ( int idx=0; idx<sizes[sticknr]; idx++, knotidx++ )
	{
	    if ( !Math::IsNormalNumber(x[knotidx]) ||
		 !Math::IsNormalNumber(y[knotidx]) ||
		 !Math::IsNormalNumber(z[knotidx]) )
	    {
		errmsg_ = "odFaultStickSet::odFaultStickSet - "
			  "undefined value in the fault sticks.";
		return;
	    }
	}
    }

    ConstPtrMan<IOObj> ioobj( ioobj_ptr() );
    if ( !ioobj )
	return;

    RefMan<EM::EMObject> emobj =
		EM::EMM().createTempObject( EM::FaultStickSet::typeStr() );
    mDynamicCastGet(EM::FaultStickSet*,fss,emobj.ptr())
    if ( !fss )
    {
	errmsg_ = "odFaultStickSet::odFaultStickSet - invalid stickset object.";
	return;
    }

    fss->setMultiID( ioobj->key() );
    // Z is given in user units
    const ZDomain::Info& zdom = fss->zDomain();
    const float zfac = zdom.isTime() ? (float) zdom.userFactor() : 1.f;
    // As the fault stick set import does (uiBulkFaultImport)
    knotidx = 0;
    for ( int sticknr=0; sticknr<nrsticks; sticknr++ )
    {
	Geometry::FaultStick stick( sticknr );
	for ( int idx=0; idx<sizes[sticknr]; idx++, knotidx++ )
	    stick.locs_ += Coord3( x[knotidx], y[knotidx], z[knotidx]/zfac );

	fss->geometry().insertStick( sticknr, 0, stick.locs_[0].pos(),
				     stick.getNormal(), false );
	for ( int idx=1; idx<stick.size(); idx++ )
	{
	    const RowCol rc( sticknr, idx );
	    fss->geometry().insertKnot( rc.toInt64(), stick.locs_[idx].pos(),
					false );
	}
    }

    PtrMan<Task> saver = fss->saver();
    if ( !saver || !saver->execute() )
    {
	errmsg_ = "odFaultStickSet::odFaultStickSet - error during save: ";
	errmsg_.add( fss->errMsg().getString() );
	return;
    }

    // Everything is written: the new stick set can be read
    readonly_ = true;
}


odFaultStickSet::~odFaultStickSet()
{
}


void odFaultStickSet::getInfo( OD::JSON::Object& jsobj ) const
{
    errmsg_.setEmpty();
    jsobj.setEmpty();
    jsobj.set( "name", getName().buf() );
    ConstPtrMan<IOObj> ioobj( ioobj_ptr() );
    if ( ioobj )
    {
	const EM::IOObjInfo eminfo( ioobj.ptr() );
	jsobj.set( "stick_count", eminfo.nrSticks() );
	Interval<float> zrg = eminfo.getZRange();
	if ( zrg.isUdf() )
	    jsobj.set( "z_range", "[]" );
	else
	{
	    zrg.start_ *= SI().showZ2UserFactor();
	    zrg.stop_ *= SI().showZ2UserFactor();
	    jsobj.set( "z_range", zrg );
	}
    }
}


// Fault3D bindings
//------------------------------------------------------------------------------
mDefineBaseBindings(Fault3D, fault3d)
mDefineRemoveBindings(Fault3D, fault3d)

void fault3d_getstick( hFault3D self, int idx, hAllocator allocator )
{
    const auto* p = static_cast<odFault3D*>(self);
    if	( !p || !p->canRead() )
	return;

    p->getStick( idx, allocator );
}


int fault3d_stickcount( hFault3D self )
{
    const auto* p = static_cast<odFault3D*>(self);
    if	( !p || !p->canRead() )
	return -1;

    return p->getNrSticks();
}


// FaultStickSet bindings
//------------------------------------------------------------------------------
mDefineBaseBindings(FaultStickSet, faultstickset)
mDefineRemoveBindings(FaultStickSet, faultstickset)

hFaultStickSet faultstickset_newout( hSurvey survey, const char* name,
				     const double* x, const double* y,
				     const double* z, const int* sizes,
				     int nrsticks, bool overwrite )
{
    auto* p = static_cast<odSurvey*>(survey);
    if ( !p || !name )
	return nullptr;

    return new odFaultStickSet( *p, name, x, y, z, sizes, nrsticks,
				overwrite );
}


void faultstickset_getstick( hFaultStickSet self, int idx,
			     hAllocator allocator )
{
    const auto* p = static_cast<odFaultStickSet*>(self);
    if	( !p || !p->canRead() )
	return;

    p->getStick( idx, allocator );
}


int faultstickset_stickcount( hFaultStickSet self )
{
    const auto* p = static_cast<odFaultStickSet*>(self);
    if	( !p || !p->canRead() )
	return -1;

    return p->getNrSticks();
}
