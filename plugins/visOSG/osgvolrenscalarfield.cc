/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgvolrenscalarfield.h"
#include "osgmaterial.h"
#include "osgnodebundle.h"
#include "visosg.h"
#include "arraynd.h"
#include "draw.h"
#include "envvars.h"
#include "genc.h"
#include "iopar.h"
#include "od_ostream.h"
#include "valseriesimpl.h"
#include "visdataman.h"
#include "ostream"
#include <stdint.h>
#include <osgVolume/Volume>
#include <osgVolume/VolumeTile>
#include <osg/TransferFunction>
#include <osg/CullFace>
#include <osgGeo/VolumeTechniques>

namespace visBase
{
#define mNrColors 256
#define mTransparencyBendPower (100.0/255.0)
#define mCheckAttribStore( attr ) \
    if ( attr<0 || attr>3 ) \
	return; \
    while ( !attribs_.validIdx(attr) ) \
	attribs_ += new AttribData(); \

static bool volumeShadingSupported();

// May be parallelized if necessary
#define mStepwiseDataIteration( operation ) \
    while ( (nrbytes--) > 0 ) \
	{ operation; destptr += deststep; srcptr += srcstep; }

static void copyDataStepwise( od_int64 nrbytes,
			      unsigned char* srcptr, int srcstep,
			      unsigned char* destptr, int deststep,
			      bool mutual=false )
{
    if ( mutual )
	mStepwiseDataIteration( Swap(*destptr,*srcptr) )
    else
	mStepwiseDataIteration( *destptr=*srcptr )
}


static void addDataStepwise( od_int64 nrbytes,
			     unsigned char* srcptr, int srcstep,
			     unsigned char* destptr, int deststep )
{
    mStepwiseDataIteration( *destptr+=*srcptr )
}


void OSGVolumeRenderScalarField::registerShadingQuery()
{
    shadingquery_ = volumeShadingSupported;
}


OSGVolumeRenderScalarField::OSGVolumeRenderScalarField()
    : VolumeRenderScalarField(sKeyOSGBackend())
    , osgvoltile_( new osgVolume::VolumeTile() )
    , osgvolume_( new osgVolume::Volume() )
    , osgvolroot_( new osg::Switch() )
    , osgimagelayer_( new osgVolume::ImageLayer() )
    , osgvoldata_( new osg::Image() )
    , osgtransfunc_( new osg::TransferFunction1D() )
    , osgtransprop_( new osgVolume::TransparencyProperty(1.0) )
{
    OSGNodeBundle::setNode( *this, osgvolroot_ );
    refOsgPtr( osgvolroot_ );
    refOsgPtr( osgvoltile_ );
    refOsgPtr( osgvolume_ );
    refOsgPtr( osgimagelayer_ );
    refOsgPtr( osgvoldata_ );
    refOsgPtr( osgtransfunc_ );

    osgimagelayer_->setImage( osgvoldata_ );
    osgvolume_->addChild( osgvoltile_ );
    osgvoltile_->setLayer( osgimagelayer_ );
    osgvolroot_->addChild( osgvolume_ );

    auto* alpha = new osgVolume::AlphaFuncProperty( 0.0 );
    auto* sampledensity = new osgVolume::SampleDensityProperty( 0.005 );
    auto* movingsampledensity =
			new osgVolume::SampleDensityWhenMovingProperty( 0.005 );
//    auto* isosurface = new osgVolume::IsoSurfaceProperty( 0.99 );

    osgtransfunc_->allocate( mNrColors );
    osg::ref_ptr<osgVolume::TransferFunctionProperty> transferfunction =
		    new osgVolume::TransferFunctionProperty( osgtransfunc_ );

    auto* compprop = new osgVolume::CompositeProperty;
    compprop->addProperty( alpha );
    compprop->addProperty( sampledensity );
    compprop->addProperty( movingsampledensity );
    compprop->addProperty( osgtransprop_ );

    compprop->addProperty( transferfunction );
//    compprop->addProperty( isosurface );
//    compprop->addProperty( new osgVolume::LightingProperty );
    osgimagelayer_->addProperty( compprop );

    enableTextureInterpolation( true );
    allowShading( useshading_ );
}


OSGVolumeRenderScalarField::~OSGVolumeRenderScalarField()
{
    deepErase( attribs_ );

    unRefOsgPtr( osgvolroot_ );
    unRefOsgPtr( osgvoltile_ );
    unRefOsgPtr( osgvolume_ );
    unRefOsgPtr( osgimagelayer_ );
    unRefOsgPtr( osgvoldata_ );
    unRefOsgPtr( osgtransfunc_ );
}


bool OSGVolumeRenderScalarField::textureInterpolationEnabled() const
{
    return osgimagelayer_->getMagFilter()==osg::Texture::LINEAR;
}


void OSGVolumeRenderScalarField::enableTextureInterpolation( bool yn )
{
/*  Mipmap is said not to do a good job, and that shows unless colormap
    is non-transparent and sample density is set very high.
    osgimagelayer_->setMinFilter( yn ? osg::Texture::LINEAR_MIPMAP_LINEAR :
				       osg::Texture::NEAREST_MIPMAP_NEAREST );
*/
    osgimagelayer_->setMinFilter( yn ? osg::Texture::LINEAR :
				       osg::Texture::NEAREST );
    osgimagelayer_->setMagFilter( yn ? osg::Texture::LINEAR :
				       osg::Texture::NEAREST );
    osgvoltile_->setDirty( true );
}


/* Modified code from OpenSceneGraph/examples/osgvolume/osgvolume.cpp */

static osg::Matrix getLocatorMatrix( const Coord3& trans, const Coord3& rotvec,
				     double rotangle, const Coord3& scale )
{
    osg::Matrix mat = osg::Matrix::scale( Conv::to<osg::Vec3d>(scale) );
    mat *= osg::Matrix::rotate(
			osg::Quat(rotangle,Conv::to<osg::Vec3d>(rotvec)) );
    mat *= osg::Matrix::translate( Conv::to<osg::Vec3d>(trans) );

    return mat;
}


void OSGVolumeRenderScalarField::setTexVolumeTransform( const Coord3& trans,
				    const Coord3& rotvec, double rotangle,
				    const Coord3& scale )
{
    osg::Matrix mat = getLocatorMatrix( trans, rotvec, rotangle, scale );
    if ( !isRightHandSystem() )
    {
	mat.preMult( osg::Matrix::scale(-1.0, 1.0, 1.0) );
	mat.preMult( osg::Matrix::translate(-1.0, 0.0, 0.0) );
    }

    osgimagelayer_->setLocator( new osgVolume::Locator(mat) );
}


void OSGVolumeRenderScalarField::setROIVolumeTransform( const Coord3& trans,
				    const Coord3& rotvec, double rotangle,
				    const Coord3& scale )
{
    osg::Matrix mat = getLocatorMatrix( trans, rotvec, rotangle, scale );
    osgvoltile_->setLocator( new osgVolume::Locator(mat) );
    osgvoltile_->setDirty( true );
}


static bool volumeShadingSupported()
{
    return osgGeo::RayTracedTechnique::isShadingSupported();
}


void OSGVolumeRenderScalarField::allowShading( bool yn )
{
    if ( osgvoldata_->data() )	// ignore calls after initialization
	return;

    if ( yn && !volumeShadingSupported() )
	yn = false;

    if ( useshading_==yn && osgvoltile_->getVolumeTechnique() )
	return;

    if ( yn )
    {
	raytt_ = new osgGeo::RayTracedTechnique( true );
	updateFragShaderType();
	osgvoltile_->setVolumeTechnique( raytt_ );
    }
    else
    {
	osgvoltile_->setVolumeTechnique( new osgGeo::FixedFunctionTechnique );
	raytt_ = 0;
    }

    useshading_ = yn;
    updateVolumeSlicing();
    updateTransparencyRescaling();
}


void OSGVolumeRenderScalarField::updateFragShaderType()
{
    const osg::Vec4 rgbabordercolor( 0.0, 0.0, 0.0, 1.0 );

    if ( raytt_ )
    {
	if ( isrgba_ )
	{
	    raytt_->setFragShaderType( osgGeo::RayTracedTechnique::RGBA );
	    raytt_->setBorderColor( rgbabordercolor );
	}
	else
	{
	    raytt_->setFragShaderType( osgGeo::RayTracedTechnique::ColTab );
	    raytt_->setColTabValueChannel( 0 );
	    raytt_->setColTabUndefChannel( 3 );
	    raytt_->setColTabUndefValue( 1.0 );
	    raytt_->invertColTabUndefChannel( true );
	    raytt_->setBorderColor( osg::Vec4d(1.0,1.0,1.0,0.0) );
	}
    }
    else
    {
	mDynamicCastGet( osgGeo::FixedFunctionTechnique*, fft,
			 osgvoltile_->getVolumeTechnique() );
	if ( fft && isrgba_ )
	    fft->setBorderColor( rgbabordercolor );
    }
}


void OSGVolumeRenderScalarField::updateVolumeSlicing()
{
    mDynamicCastGet( osgGeo::FixedFunctionTechnique*, fft,
		     osgvoltile_->getVolumeTechnique() );
    if ( !fft )
	return;

    const TrcKeyZSampling matkzs = getMultiAttribTrcKeyZSampling();

    int maxlen = 1;
    for ( int idx=0; idx<attribs_.size(); idx++ )
    {
	maxlen = mMAX( matkzs.nrLines(),
		       mMAX( matkzs.nrTrcs(),
			     mMAX( matkzs.nrZ(), maxlen ) ) );
    }

    fft->setNumSlices( 8*maxlen );     // Empirical
}


bool OSGVolumeRenderScalarField::turnOn( bool yn )
{
    const bool wason = isOn();
    osgvolroot_->setValue( 0, yn );
    return wason;
}


bool OSGVolumeRenderScalarField::isOn() const
{
    return osgvolroot_->getValue(0);
}


void OSGVolumeRenderScalarField::makeColorTables( int attr )
{
    mCheckAttribStore( attr );

    const ColTab::Sequence* sequence =
	getChannels2RGBA() ? getChannels2RGBA()->getSequence(attr) : nullptr;

    if ( !sequence || isrgba_ )
	return;

    osg::TransferFunction1D::ColorMap colmap;
    for ( int idx=0; idx<mNrColors-1; idx++ )
    {
	const float idxfrac = sCast(float,idx) / (mNrColors-2);
	const OD::Color col = sequence->color( idxfrac );
	colmap[ sCast(float,idx)/(mNrColors-1) ] = Conv::to<osg::Vec4>( col );
    }

    colmap[1.0] = Conv::to<osg::Vec4>( sequence->undefColor() );
    osgtransfunc_->assign( colmap );
    if ( raytt_ )
	raytt_->setColTabUndefColor( colmap[1.0] );

    if ( !useshading_ )
	makeIndices( attr, false, 0 );
}


void OSGVolumeRenderScalarField::setDefaultRGBAValue( int channel )
{
    if ( channel>=0 && channel<=3 && osgvoldata_->data() )
    {
	unsigned char channeldefault = mRounded( unsigned char,
	    255.0 * osgGeo::RayTracedTechnique::getChannelDefaults()[channel] );

	copyDataStepwise( osgvoldata_->getTotalSizeInBytes()/4,
			  &channeldefault, 0, osgvoldata_->data()+channel, 4 );

	osgvoldata_->dirty();
    }
}


void OSGVolumeRenderScalarField::makeIndices( int attr, bool doset,
					      TaskRunner* tr )
{
    mCheckAttribStore( attr );

    if ( !attribs_[attr]->resizecache_ )
	return;

    const TrcKeyZSampling matkzs = getMultiAttribTrcKeyZSampling();
    const od_int64 totalsz = matkzs.totalNr();

    const bool resize = matkzs.nrZ()!=osgvoldata_->s() ||
			matkzs.nrTrcs()!=osgvoldata_->t() ||
			matkzs.nrLines()!=osgvoldata_->r();

    const bool attribenabled = getChannels2RGBA() &&
			       getChannels2RGBA()->isEnabled(attr);

    const bool usevolcache = isrgba_ && (useshading_ || attribenabled);
    const bool hasundefchannel = !isrgba_ && useshading_;
    const int newstep = usevolcache ? 4 : hasundefchannel ? 2 : 1;

    const bool glbacked = attribs_[attr]->indexcache_ &&
			  osgvoldata_->data() &&
			  attribs_[attr]->indexcache_ >= osgvoldata_->data() &&
			  attribs_[attr]->indexcache_ <
				osgvoldata_->data() +
				osgvoldata_->getTotalSizeInBytes();

    // Task runners pump the GUI event loop, which can upload the live
    // Texture3D while we still (re)build voxel indices. Never write into or
    // free that image until the new buffer is complete.
    const bool neednewcache = !attribs_[attr]->indexcache_ || resize ||
			      attribs_[attr]->indexcachestep_ != newstep ||
			      (tr && glbacked);

    unsigned char* dest = attribs_[attr]->indexcache_;
    bool destowned = false;
    if ( neednewcache )
    {
	mTryAlloc( dest, unsigned char[totalsz*newstep] );
	if ( !dest )
	    return;

	destowned = true;
    }

    const bool wason = tr ? turnOn( false ) : isOn();

    // Reverse the index order, because osgVolume turns out to perform well
    // for one sense of the coordinate system only, and OD uses the other. A
    // transform in visSurvey::VolumeDisplay does the geometrical mirroring.
    const int idxstep = -newstep;
    unsigned char* idxptr = dest - (totalsz-1)*idxstep;
    unsigned char* udfptr = hasundefchannel ? idxptr+1 : nullptr;
    ColTab::MapperTask<unsigned char> indexer( attribs_[attr]->mapper_,
		    totalsz, mNrColors-1, *attribs_[attr]->resizecache_,
		    idxptr, idxstep, udfptr, idxstep );

    if ( tr ? !tr->execute(indexer) : !indexer.execute() )
    {
	if ( destowned )
	    delete [] dest;
	if ( tr )
	    turnOn( wason );
	return;
    }

    int max = 0;
    const unsigned int* histogram = indexer.getHistogram();
    for ( int idx=mNrColors-2; idx>=0; idx-- )
    {
	if ( histogram[idx]>max )
	    max = histogram[idx];
    }

    if ( max )
    {
	attribs_[attr]->histogram_.setSize( mNrColors-1, 0 );
	for ( int idx=mNrColors-2; idx>=0; idx-- )
	    attribs_[attr]->histogram_[idx] = (float) histogram[idx] / max;
    }

    unsigned char one = 1;
    if ( isrgba_ && attr!=3 )
    {
	// wrap indices by 1 to move RGBA undef color to default Vec4(0,0,0,1)
	addDataStepwise( totalsz, &one, 0, dest, newstep );
    }

    unsigned char* oldowned = nullptr;
    if ( destowned )
    {
	if ( attribs_[attr]->ownsindexcache_ )
	    oldowned = attribs_[attr]->indexcache_;

	attribs_[attr]->indexcache_ = dest;
	attribs_[attr]->indexcachestep_ = newstep;
	attribs_[attr]->ownsindexcache_ = true;
    }

    if ( !useshading_ && !isrgba_ )
    {
	osgvoldata_->allocateImage( matkzs.nrZ(), matkzs.nrTrcs(),
				    matkzs.nrLines(),
				    GL_RGBA, GL_UNSIGNED_BYTE );
	unsigned char coltab[1024];
	for ( int idx=0; idx<=255; idx++ )
	{
	    const OD::Color col = Conv::to<::OD::Color>(
			    osgtransfunc_->getColor( sCast(float,idx)/255 ) );
	    coltab[4*idx+0] = col.r();
	    coltab[4*idx+1] = col.g();
	    coltab[4*idx+2] = col.b();
	    coltab[4*idx+3] = 255-col.t();
	}

	unsigned char* ptr = osgvoldata_->data();
	for ( od_int64 idx=0; idx<totalsz; idx++ )
	{
	    OD::memCopy( ptr, coltab+4*attribs_[attr]->indexcache_[idx], 4 );
	    ptr += 4;
	}

	mDynamicCastGet( osgGeo::FixedFunctionTechnique*, fft,
			 osgvoltile_->getVolumeTechnique() );
	if ( fft )
	    fft->setBorderColor( osgtransfunc_->getColor(1.0) );
    }
    else if ( usevolcache )
    {
	if ( resize || !osgvoldata_->data() )
	{
	    osgvoldata_->allocateImage( matkzs.nrZ(), matkzs.nrTrcs(),
					matkzs.nrLines(),
					GL_RGBA, GL_UNSIGNED_BYTE );
	    if ( !useshading_ )
	    {
		for ( int channel=0; channel<4; channel++ )
		    setDefaultRGBAValue( channel );
	    }
	}

	const int offset = raytt_ ? raytt_->getSourceChannel(attr) : attr;
	if ( attribs_[attr]->ownsindexcache_ )
	{
	    copyDataStepwise( totalsz, attribs_[attr]->indexcache_,
			      attribs_[attr]->indexcachestep_,
			      osgvoldata_->data()+offset, 4 );
	    delete [] oldowned;
	    oldowned = attribs_[attr]->indexcache_;

	    attribs_[attr]->indexcache_ = osgvoldata_->data()+offset;
	    attribs_[attr]->indexcachestep_ = 4;
	    attribs_[attr]->ownsindexcache_ = false;
	}

	if ( !attribenabled )
	    setDefaultRGBAValue( attr );

	osgvoldata_->dirty();
    }
    else if ( resize || destowned ||
	      attribs_[attr]->indexcache_!=osgvoldata_->data() )
    {
	osgvoldata_->setImage( matkzs.nrZ(), matkzs.nrTrcs(),
			       matkzs.nrLines(), GL_LUMINANCE_ALPHA,
			       GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE,
			       attribs_[attr]->indexcache_,
			       osg::Image::NO_DELETE, 1 );
    }
    else
	osgvoldata_->dirty();

    delete [] oldowned;
    osgvoltile_->setDirty( true );
    if ( tr )
	turnOn( wason );
}


void OSGVolumeRenderScalarField::enableAttrib( int attr, bool yn )
{
    mCheckAttribStore( attr );

    if ( raytt_ )
    {
	raytt_->enableDestChannel( attr, yn );
    }
    else if ( isrgba_ && osgvoldata_->data() && attribs_[attr]->indexcache_ &&
	      yn!=attribs_[attr]->isInVolumeCache() )
    {
	const od_int64 totalsz = getMultiAttribTrcKeyZSampling().totalNr();
	const int deststep = yn ? 4 : 1;
	unsigned char* destptr = yn ? osgvoldata_->data()+attr
				    : new unsigned char[totalsz];

	copyDataStepwise( totalsz, attribs_[attr]->indexcache_,
			  attribs_[attr]->indexcachestep_, destptr, deststep );
	if ( yn )
	    attribs_[attr]->clearIndexCache();
	else
	    setDefaultRGBAValue( attr );

	attribs_[attr]->indexcache_ = destptr;
	attribs_[attr]->indexcachestep_ = deststep;
	attribs_[attr]->ownsindexcache_ = !yn;

	osgvoldata_->dirty();
    }

    requestSingleRedraw();
}


void OSGVolumeRenderScalarField::swapAttribs( int attr0, int attr1 )
{
    if ( attr0 == attr1 )
	return;

    mCheckAttribStore( attr0 );
    mCheckAttribStore( attr1 );
    attribs_.swap( attr0, attr1 );

    if ( raytt_ )
    {
	const int sourcechannel0 = raytt_->getSourceChannel( attr0 );
	const int sourcechannel1 = raytt_->getSourceChannel( attr1 );
	raytt_->setSourceChannel( attr0, sourcechannel1 );
	raytt_->setSourceChannel( attr1, sourcechannel0 );
	return;
    }

    if ( attribs_[attr0]->isInVolumeCache() )
	Swap( attr0, attr1 );
    else if ( !attribs_[attr1]->isInVolumeCache() )
	return;

    const bool swapvoldata = attribs_[attr0]->isInVolumeCache();

    copyDataStepwise( osgvoldata_->getTotalSizeInBytes()/4,
		      osgvoldata_->data()+attr0, 4,
		      osgvoldata_->data()+attr1, 4, swapvoldata );

    attribs_[attr1]->indexcache_ = osgvoldata_->data() + attr1;

    if ( swapvoldata )
	attribs_[attr0]->indexcache_ = osgvoldata_->data() + attr0;
    else
	setDefaultRGBAValue( attr0 );

    osgvoldata_->dirty();
}


void OSGVolumeRenderScalarField::setAttribTransparency( int attr,
						     unsigned char trans )
{
    const float rescaledtrans = pow( sCast(float,trans)/255.0,
				     mTransparencyBendPower );
    osgtransprop_->setValue( 1.0 - rescaledtrans );
    requestSingleRedraw();

    /* As long as only single layer textures are supported, setting OSG's
    transparency property will do. The FixedFunctionTechnique ignores this
    property. However, its material properties transparency already provides
    the same cloud-like effect as a result of its multi-plane implementation.
    That material properties transparency provides a much "thinner" effect
    for the projective implementation of the RayTracingTechnique. */
}


void OSGVolumeRenderScalarField::setMaterial( Material* newmat )
{
    if ( material_.ptr() == newmat )
	return;

    auto* oldmat = dCast(OSGMaterial*,material_.ptr());
    if ( oldmat )
	oldmat->detachStateSet( osgvolume_->getOrCreateStateSet() );

    if ( !newmat )
	return;

    material_ = newmat;
    auto* osgmat = dCast(OSGMaterial*,material_.ptr());
    if ( osgmat )
	osgmat->attachStateSet( osgvolume_->getOrCreateStateSet() );

    osg::StateAttribute* attr = osgvolume_->getStateSet()->getAttribute(
					    osg::StateAttribute::MATERIAL );

    osgvolume_->getStateSet()->setAttribute( attr,
					    osg::StateAttribute::OVERRIDE );
    updateTransparencyRescaling();
}


} // namespace visBase
