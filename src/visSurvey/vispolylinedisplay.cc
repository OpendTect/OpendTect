/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vispolylinedisplay.h"

#include "survinfo.h"
#include "vismaterial.h"


namespace visSurvey
{

PolyLineDisplay::PolyLineDisplay( const char* backendkey )
    : visBase::VisualObjectImpl( backendkey, true )
{
    ref();
    polyline_ = visBase::PolyLine::create( backendKey() );
    addChild( polyline_ );
    unRefNoDelete();
}


PolyLineDisplay::~PolyLineDisplay()
{
    removeChild( polyline_ );
}


void PolyLineDisplay::fillPolyLine( const TypeSet<Coord>& coords )
{
    for ( int idx=0; idx<coords.size(); idx++ )
	fillPolyLine( Coord3(coords[idx], SI().sampling(0).zsamp_.start_) );
}


void PolyLineDisplay::fillPolyLine( const Coord3& pos )
{ polyline_->addPoint( pos ); }


void PolyLineDisplay::setDisplayTransformation( const mVisTrans* nt )
{ polyline_->setDisplayTransformation( nt ); }


const mVisTrans* PolyLineDisplay::getDisplayTransformation() const
{ return polyline_->getDisplayTransformation(); }


void PolyLineDisplay::setPixelDensity( float dpi )
{
    VisualObjectImpl::setPixelDensity( dpi );
    if ( polyline_ )
	polyline_->setPixelDensity( dpi );

}


void PolyLineDisplay::setColor( OD::Color col )
{
    getMaterial()->setColor( col );
}


OD::Color PolyLineDisplay::getColor() const
{
    return getMaterial()->getColor();
}

} // namespace visSurvey
