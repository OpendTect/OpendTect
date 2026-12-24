/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uidirectionalplotbase.h"

#include "angles.h"
#include "dataclipper.h"


uiDirectionalPlotBase::uiDirectionalPlotBase( CallBacker* cber,
					      const Setup& su )
    : sectorPicked(cber)
    , setup_(su)
{}


uiDirectionalPlotBase::~uiDirectionalPlotBase()
{}


void uiDirectionalPlotBase::setData( const Stats::DirectionalData& dird )
{
    data_ = dird;
    highlightidxs_.erase();
    cursector_ = selsector_ = -1;
    gatherInfo();
    dataChanged();
}


void uiDirectionalPlotBase::setNrEquicircles( int nrcircles )
{
    nrequicircles_ = nrcircles;
    nrEquicirclesChanged();
}


void uiDirectionalPlotBase::setHighlighted( const TypeSet<int>& dataidxs )
{
    highlightidxs_ = dataidxs;
    highlightChanged();
}


void uiDirectionalPlotBase::getMousePosInfo( int& count, float& ang,
					     float& pos )
{
    count = 0;
    ang = pos = mUdf(float);
    float relr, azimuth;
    if ( !getMousePolarPos(relr,azimuth) || relr > 1.f )
	return;

    const int sector = data_.sector( azimuth, Angle::UsrDeg );
    if ( !data_.validIdx(sector) )
	return;

    const int nrparts = data_.nrParts( sector );
    if ( nrparts < 1 )
	return;

    const int part = mMIN( mMAX(sCast(int,nrparts*relr),0), nrparts-1 );
    count = data_.getPartData( sector, part ).count_;
    ang = azimuth;
    if ( nrparts > 1 )
	pos = data_.setup_.usrposrg_.start_ +
	      data_.setup_.usrposrg_.width() * relr;
}


void uiDirectionalPlotBase::gatherInfo()
{
    isempty_ = true;
    TypeSet<float> vals;
    for ( int isect=0; isect<data_.size(); isect++ )
    {
	const int nrparts = data_.nrParts(isect);
	if ( nrparts > 0 )
	{
	    if ( isempty_ )
	    {
		isempty_ = false;
		const Stats::SectorPartData& spd = data_.getPartData(isect,0);
		posrg_.start_ = posrg_.stop_ = spd.pos_;
		maxcount_ = spd.count_;
	    }

	    const Stats::SectorData& sd = *data_[isect];
	    int curcount = 0;
	    for ( int ipart=0; ipart<sd.size(); ipart++ )
	    {
		const Stats::SectorPartData& spd = sd[ipart];
		if ( spd.count_ )
		{
		    vals += spd.val_;
		    posrg_.include( spd.pos_ );
		    curcount += spd.count_;
		}
	    }

	    if ( curcount > maxcount_ )
		maxcount_ = curcount;
	}
    }

    DataClipSampler dcs( vals.size() );
    dcs.add( vals.arr(), vals.size() );
    valrg_ = dcs.getRange( setup_.clipratio_ );
}
