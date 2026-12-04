/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visannot.h"
#include "axislayout.h"
#include "iopar.h"
#include "ranges.h"
#include "samplingdata.h"
#include "survinfo.h"
#include "threadwork.h"
#include "uistring.h"
#include "vistext.h"
#include "visdatagroup.h"
#include "vismaterial.h"

namespace visBase
{
const char* Annotation::textprefixstr()	    { return "Text "; }
const char* Annotation::cornerprefixstr()   { return "Corner "; }
const char* Annotation::showtextstr()	    { return "Show Text"; }
const char* Annotation::showscalestr()	    { return "Show Scale"; }

static const int dim0psindexes[] = { 2, 5, 3, 4 };
static const int dim0coordindexes[] = { 0, 4, 7, 3 };

static const int dim1psindexes[] = { 0, 5, 1, 4 };
static const int dim1coordindexes[] = { 0, 4, 5, 1 };

static const int dim2psindexes[] = { 0, 3, 1, 2 };
static const int dim2coordindexes[] = { 0, 3, 2, 1 };

static const int* psindexarr[] = {dim0psindexes,dim1psindexes,dim2psindexes};
static const int* coordindexarr[] =
    { dim0coordindexes, dim1coordindexes, dim2coordindexes };



static TrcKeyZSampling getNiceScale( const TrcKeyZSampling& tkzs )
{
    TrcKeyZSampling scale = tkzs;

    const AxisLayout<int> inlal( (Interval<int>)tkzs.hsamp_.inlRange() );
    scale.hsamp_.start_.inl() = inlal.sd_.start_;
    scale.hsamp_.step_.inl() = inlal.sd_.step_;

    const AxisLayout<int> crlal( (Interval<int>)tkzs.hsamp_.crlRange() );
    scale.hsamp_.start_.crl() = crlal.sd_.start_;
    scale.hsamp_.step_.crl() = crlal.sd_.step_;

    const AxisLayout<float> zal( (Interval<float>)tkzs.zsamp_ );
    scale.zsamp_.start_ = zal.sd_.start_; scale.zsamp_.step_ = zal.sd_.step_;

    return scale;
}


void Annotation::setScene( Scene* newscene )
{
    RefMan<DataObject> dataobj = scene_.get();
    RefMan<Scene> scene = dynamic_cast<Scene*>( dataobj.ptr() );
    if ( scene )
	mDetachCB( scene->contextIsUp, Annotation::firstTraversal );

    scene = newscene;
    scene_ = scene.ptr();
    if ( scene )
	mAttachCB( scene->contextIsUp, Annotation::firstTraversal );
}




void Annotation::updateAutoScale()
{
    if ( !autoscale_ )
	return;

    TrcKeyZSampling scalecs = tkzs_;
    scalecs.zsamp_.scale( sCast(float,scalefactor_[2]) );
    scale_ = getNiceScale( scalecs );
}


void Annotation::setFont( const FontData& fd )
{
    axisnames_->setFontData( fd );
    axisannot_->setFontData( fd );
}


void Annotation::setScale( const TrcKeyZSampling& tkzs,
			   const double* scalefacs, int nrvals,
			   bool makescalenice )
{
    scale_ = makescalenice ? getNiceScale(tkzs) : tkzs;
    autoscale_ = makescalenice;
    if ( scalefacs && *scalefacs && nrvals==3 )
	OD::memCopy( scalefactor_, scalefacs, sizeof(double)*nrvals );

    updateTextPos();
    updateGridLines();
}


const TrcKeyZSampling& Annotation::getScale( bool getdefault ) const
{
    return getdefault ? tkzsdefaultscale_
		      : scale_.isEmpty() ? tkzsdefaultscale_ : scale_;
}


void Annotation::setPixelDensity( float dpi )
{
    VisualObjectImpl::setPixelDensity( dpi );

    axisnames_->setPixelDensity( dpi );
    axisannot_->setPixelDensity( dpi );
}


void Annotation::setText( int dim, const uiString& string )
{
    axisnames_->text(dim)->setText( string );
}


static SamplingData<float> getAxisSD( const TrcKeyZSampling& tkzs, int dim,
				      int* stopidx=0 )
{
    SamplingData<float> sd;
    float stop;

    if ( dim==0 )
    {
	sd.set( AxisLayout<int>(tkzs.hsamp_.inlRange()).sd_ );
	stop = tkzs.hsamp_.inlRange().stop_;
    }
    else if ( dim==1 )
    {
	sd.set( AxisLayout<int>(tkzs.hsamp_.crlRange()).sd_ );
	stop = tkzs.hsamp_.crlRange().stop_;
    }
    else
    {
	sd.set( AxisLayout<float>(tkzs.zsamp_).sd_ );
	stop = tkzs.zsamp_.stop_;
    }

    const float eps = 1e-6;
    if ( stopidx )
	*stopidx = (int) sd.getfIndex( stop + eps*sd.step_ );

    return sd;
}


void Annotation::updateTextColor( CallBacker* )
{
    for ( int idx=0; idx<axisannot_->nrTexts(); idx++ )
	axisannot_->text(idx)->setColor( getMaterial()->getColor() );

    for ( int idx=0; idx<axisnames_->nrTexts(); idx++ )
	axisnames_->text(idx)->setColor( getMaterial()->getColor() );
}


bool Annotation::usePar( const IOPar& par )
{
    BufferString key;
    for ( int idx=0; idx<8; idx++ )
    {
	key = cornerprefixstr();
	key += idx;

	double x, y, z;
	if ( !par.get( key, x, y, z ) )
	    return false;

	setCorner( idx, x, y, z );
    }

    for ( int idx=0; idx<3; idx++ )
    {
	key = textprefixstr();
	key += idx;

	if ( par.hasKey(key) )
	    return -1;

	const BufferString text = par.find( key );
	setText( idx, toUiString(text) );
    }

    bool yn = true;
    par.getYN( showtextstr(), yn );
    showText( yn );

    yn = true;
    par.getYN( showscalestr(), yn );
    showScale( yn );

    return true;
}

} // namespace visBase
