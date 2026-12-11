/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vispolygonselection.h"

#include "errmsg.h"
#include "polygon.h"
#include "stringview.h"
#include "visdata.h"
#include "visdataman.h"
#include "visdrawstyle.h"


mImplFactory( visBase::PolygonSelection, visBase::PolygonSelection::factory )


RefMan<visBase::PolygonSelection> visBase::PolygonSelection::create(
						const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<PolygonSelection>( dCast(PolygonSelection*,created) );
}


visBase::DataObject* visBase::PolygonSelection::createInternal(
						const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<PolygonSelection> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::PolygonSelection::getStaticClassName()
{
    return "visBase::PolygonSelection";
}


const char* visBase::PolygonSelection::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::PolygonSelection::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::PolygonSelection::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


namespace visBase
{

Notifier<PolygonSelection>& PolygonSelection::polygonFinished()
{
    static PtrMan<Notifier<PolygonSelection> > thenotif_;
    if ( !thenotif_ )
	thenotif_ = new Notifier<PolygonSelection>( nullptr );

    return *thenotif_.ptr();
}


PolygonSelection::PolygonSelection( const char* backendkey )
    : VisualObjectImpl(backendkey,false)
{
    ref();
    drawstyle_ = DrawStyle::create( backendKey() );
    mAttachCB( PolygonSelection::polygonFinished(),
	       PolygonSelection::polygonChangeCB );
    unRefNoDelete();
}


PolygonSelection::~PolygonSelection()
{
    detachAllNotifiers();
    delete polygon_;
}


PolygonSelection* PolygonSelection::copy() const
{
    if ( !hasPolygon() )
	return nullptr;

    RefMan<PolygonSelection> polsel = create( backendKey() );
    if ( !polsel )
	return nullptr;

    polsel->setUTMCoordinateTransform( utm2disptransform_.ptr() );
    polsel->copyShapeFrom( *this );
    polsel.setNoDelete( true );
    return polsel.ptr();
}


void PolygonSelection::setMasterCamera( Camera* camera )
{ setPrimaryCamera( camera ); }


void PolygonSelection::setLineStyle( const OD::LineStyle& lst )
{
    drawstyle_->setLineStyle( lst );
}


const OD::LineStyle& PolygonSelection::getLineStyle() const
{
    return drawstyle_->lineStyle();
}


bool PolygonSelection::rayPickThrough( const Coord3& worldpos,
				       TypeSet<int>& pickedobjids,
				       int depthidx ) const
{
    pickedobjids.erase();
    pErrMsg( "Not implemented");
    return true;
}


void PolygonSelection::polygonChangeCB( CallBacker* )
{
    polygonlock_.writeLock();
    deleteAndNullPtr( polygon_ );
    polygonlock_.writeUnLock();
}


void PolygonSelection::setUTMCoordinateTransform( const mVisTrans* nt )
{
    utm2disptransform_ = nt;
}


void PolygonSelection::setSelectionType( SelectionType st )
{
    seltype_ = st;
    applySelectionType( st );
}


PolygonSelection::SelectionType PolygonSelection::getSelectionType() const
{
    return seltype_;
}


void PolygonSelection::clear()
{
    clearShape();
}


bool PolygonSelection::hasPolygon() const
{
    return nrShapePoints() > 2;
}


bool PolygonSelection::singleSelection() const
{
    return nrShapePoints()==1;
}


bool PolygonSelection::isSelfIntersecting() const
{
    if ( !hasPolygon() )
	return false;

    if ( !polygon_ )
    {
	polygon_ = new ODPolygon<double>;
	TypeSet<Coord> coords;
	getShapePoints( coords );
	for ( int idx=0; idx<coords.size(); idx++ )
	    polygon_->add( coords[idx] );
    }

    return polygon_->isSelfIntersecting();
}


bool PolygonSelection::isInside( const Coord3& crd, bool displayspace ) const
{
    if ( seltype_ == Off )
	return false;

    if ( !hasPolygon() )
	return false;

    Coord3 checkcoord3d = crd;
    if ( !displayspace && utm2disptransform_ )
	utm2disptransform_->transform( checkcoord3d );

    const Coord checkcoord2d = projectToScreen( checkcoord3d );
    if ( !checkcoord2d.isDefined() )
	return false;

    polygonlock_.readLock();
    if ( !polygon_ )
    {
	polygonlock_.convReadToWriteLock();
	if ( !polygon_ )
	{
	    polygon_ = new ODPolygon<double>;
	    TypeSet<Coord> polycoords;
	    getShapePoints( polycoords );
	    for ( int idx=0; idx<polycoords.size(); idx++ )
		polygon_->add( polycoords[idx] );
	}

	polygonlock_.convWriteToReadLock();
    }

    const bool res = polygon_->isInside( checkcoord2d, true, 1e-3 );
    polygonlock_.readUnLock();

    return res;
}


char PolygonSelection::includesRange( const Coord3& start, const Coord3& stop,
				      bool displayspace ) const
{
    if ( seltype_ == Off )
	return 0;

    if ( !hasPolygon() )
	return 0;

    Coord3 coords[8];
    coords[0] = Coord3( start.x_, start.y_, start.z_ );
    coords[1] = Coord3( start.x_, start.y_, stop.z_ );
    coords[2] = Coord3( start.x_, stop.y_, start.z_ );
    coords[3] = Coord3( start.x_, stop.y_, stop.z_ );
    coords[4] = Coord3( stop.x_, start.y_, start.z_ );
    coords[5] = Coord3( stop.x_, start.y_, stop.z_ );
    coords[6] = Coord3( stop.x_, stop.y_, start.z_ );
    coords[7] = Coord3( stop.x_, stop.y_, stop.z_ );

    if ( !displayspace && utm2disptransform_ )
    {
	for ( int idx=0; idx<8; idx++ )
	    utm2disptransform_->transform( coords[idx] );
    }

    ODPolygon<double> screenpts;

    int nrundefs = 0;
    for ( int idx=0; idx<8; idx++ )
    {
	const Coord vertex = projectToScreen( coords[idx] );
	if ( vertex.isDefined() )
	    screenpts.add( vertex );
	else
	    nrundefs++;
    }

    if ( nrundefs )
	return nrundefs==8 ? 3 : 4;

    polygonlock_.readLock();
    if ( !polygon_ )
    {
	if ( polygonlock_.convReadToWriteLock() || !polygon_ )
	{
	    polygon_ = new ODPolygon<double>;
	    TypeSet<Coord> sopolygon;
	    getShapePoints( sopolygon );
	    for ( int idx=0; idx<sopolygon.size(); idx++ )
		polygon_->add( sopolygon[idx] );
	}

	polygonlock_.convWriteToReadLock();
    }

    screenpts.convexHull();
    const char res = sCast(char,polygon_->isInside( screenpts ));

    polygonlock_.readUnLock();

    return res;
}


void PolygonSelection::setPrimaryCamera( Camera* maincam )
{
    primarycamera_ = maincam;
    if ( !applyPrimaryCamera( primarycamera_.ptr() ) )
	{ pErrMsg( "Need access to camera view and scene data" ); }
}


void PolygonSelection::setHUDCamera( Camera* hudcam )
{
    applyHUDCamera( hudcam );
}


// PolygonCoord3Selector

PolygonCoord3Selector::PolygonCoord3Selector( const PolygonSelection& vs )
    : vissel_(&vs)
{
}


PolygonCoord3Selector::~PolygonCoord3Selector()
{
}


Selector<Coord3>* PolygonCoord3Selector::clone() const
{
    return new PolygonCoord3Selector( *vissel_.ptr() );
}


const char* PolygonCoord3Selector::selectorType() const
{ return "PolygonCoord3Selector"; }


bool PolygonCoord3Selector::isOK() const
{ return hasPolygon(); }


bool PolygonCoord3Selector::hasPolygon() const
{ return vissel_->hasPolygon(); }


bool PolygonCoord3Selector::includes( const Coord3& c ) const
{ return vissel_->isInside( c, false ); }


char PolygonCoord3Selector::includesRange( const Coord3& start,
					  const Coord3& stop ) const
{
    const char res = vissel_->includesRange( start, stop, false );
    if ( res==3 )
	return 0;

    if ( res==4 )
	return 1;

    return res;
}


bool PolygonCoord3Selector::isEq( const Selector<Coord3>& comp ) const
{
    mDynamicCastGet( const PolygonCoord3Selector*, b, &comp );
    if ( !b ) return false;

    return b->vissel_.ptr() == vissel_.ptr();
}


} // namespace visBase
