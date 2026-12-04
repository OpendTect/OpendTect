/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vispolygonselection.h"
#include "polygon.h"
#include <math.h>

namespace visBase
{
Notifier<PolygonSelection>& PolygonSelection::polygonFinished()
{
    static PtrMan<Notifier<PolygonSelection> > thenotif_;
    if ( !thenotif_ )
	thenotif_ = new Notifier<PolygonSelection>( nullptr );

    return *thenotif_.ptr();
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
