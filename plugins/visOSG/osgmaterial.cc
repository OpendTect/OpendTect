/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgmaterial.h"

#include "color.h"
#include "osgnodebundle.h"
#include "typeset.h"
#include "visosg.h"

#include <osg/Array>
#include <osg/BlendFunc>
#include <osg/Geometry>
#include <osg/Material>
#include <osgViewer/CompositeViewer>


#define mGetOsgCol( col, fac, transp ) \
    osg::Vec4( col.r()*fac/255, col.g()*fac/255, col.b()*fac/255, 1.0-transp )


visBase::OSGMaterial::OSGMaterial()
    : Material()
    , OSGNodeState()
    , material_( addAttribute(new osg::Material) )
{
    refOsgPtr( material_ );
    setColorMode( ColorMode::Off );
}


visBase::OSGMaterial::~OSGMaterial()
{
    unRefOsgPtr( material_ );
    unRefOsgPtr( osgcolorarray_ );
}


osg::Material::ColorMode visBase::OSGMaterial::getOsgColorMode( ColorMode mode )
{
    if ( mode == ColorMode::Ambient )
	return osg::Material::AMBIENT;

    if ( mode == ColorMode::Diffuse )
	return osg::Material::DIFFUSE;

    if ( mode == ColorMode::Specular )
	return osg::Material::SPECULAR;

    if ( mode == ColorMode::Emission )
	return osg::Material::EMISSION;

    return osg::Material::OFF;
}


void visBase::OSGMaterial::updateMaterial()
{
    if ( !material_ )
	return;

    material_->setColorMode( getOsgColorMode(colormode_) );
    if ( !osgcolorarray_ )
    {
	const float transparency = getRescaledTransparency();
	const osg::Vec4 diffuse = mGetOsgCol( color_, diffuseintensity_,
					      transparency );
	material_->setAmbient( osg::Material::FRONT_AND_BACK,
		mGetOsgCol(color_,ambience_,transparency) );
	material_->setSpecular( osg::Material::FRONT_AND_BACK,
		mGetOsgCol(color_,specularintensity_,transparency) );
	material_->setEmission( osg::Material::FRONT_AND_BACK,
		mGetOsgCol(color_,emmissiveintensity_,transparency) );
	material_->setShininess( osg::Material::FRONT_AND_BACK, shininess_ );
	material_->setDiffuse( osg::Material::FRONT_AND_BACK, diffuse );
    }

    updateTransparencies();

    osgViewer::CompositeViewer* viewer = OSGNodeBundle::getCommonViewer();
    if ( viewer && viewer->getNumViews() )
	viewer->getView(0)->requestRedraw();
}


void visBase::OSGMaterial::applyAttribute( osg::StateSet* ss,
					   osg::StateAttribute* attr )
{
    OSGNodeState::applyAttribute( ss, attr );
    if ( !ss || attr!=material_ )
	return;

    ss->setDataVariance( osg::Object::DYNAMIC );
    updateTransparency( ss );
}


void visBase::OSGMaterial::updateTransparencies()
{
    for ( auto* ss : statesets_ )
	updateTransparency( ss );
}


void visBase::OSGMaterial::updateTransparency( osg::StateSet* ss ) const
{
    if ( !ss )
	return;

    const bool transparent = getTransparency() > 0.f;
    if ( transparent && ss->getRenderingHint()!=osg::StateSet::TRANSPARENT_BIN )
    {
	osg::ref_ptr<osg::BlendFunc> blendfunc = new osg::BlendFunc;
	blendfunc->setFunction( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	ss->setAttributeAndModes( blendfunc );
	ss->setRenderingHint( osg::StateSet::TRANSPARENT_BIN );
    }

    if ( !transparent && ss->getRenderingHint()!=osg::StateSet::OPAQUE_BIN )
    {
	ss->removeAttribute( osg::StateAttribute::BLENDFUNC );
	ss->setRenderingHint( osg::StateSet::OPAQUE_BIN );
    }
}


void visBase::OSGMaterial::setColorArray( osg::Array* ptr )
{
    unRefOsgPtr( osgcolorarray_ );
    osgcolorarray_ = ptr;
    refOsgPtr( osgcolorarray_ );

    for ( int idx=0; idx<attachedgeoms_.size(); idx++ )
	attachGeometry( attachedgeoms_[idx] );
}


void visBase::OSGMaterial::setFrom( const Material& mat, bool trigger )
{
    mDynamicCastGet(const OSGMaterial*,other,&mat)
    if ( other && other->osgcolorarray_ )
	setColorArray( mGetOsgVec4Arr(
		other->osgcolorarray_->clone(osg::CopyOp::DEEP_COPY_ALL)) );

    setPropertiesFrom( mat, trigger );
}


void visBase::OSGMaterial::setColor( const OD::Color& ncol, int idx, bool trigger )
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    if ( idx < 0 )
    {
	color_ = ncol;
	updateMaterial();
	lckr.unlockNow();
	if ( trigger )
	    change.trigger();
	return;
    }

    if ( !osgcolorarray_ )
	setColorArray( new osg::Vec4Array(idx+1) );

    osg::Vec4Array* colarr = mGetOsgVec4Arr( osgcolorarray_ );
    if ( colarr )
    {
	if ( colarr->size()<=idx )
	    colarr->resizeArray( idx+1 );

	(*colarr)[idx] = osg::Vec4f( ncol.rF(), ncol.gF(), ncol.bF(),
				     1.f-ncol.tF() );
    }

    lckr.unlockNow();
    if ( trigger )
	change.trigger();
}


OD::Color visBase::OSGMaterial::getColor( int idx ) const
{
    Threads::Locker lckr( lock_, Threads::Locker::ReadLock );
    if ( !osgcolorarray_ )
	return color_;

    const osg::Vec4Array* colarr = mGetOsgVec4Arr( osgcolorarray_ );
    if ( !colarr || idx >= colarr->size() )
	return OD::Color( 0, 0, 0 );

    return Conv::to<OD::Color>( (*colarr)[idx] );
}


void visBase::OSGMaterial::removeColor( int idx )
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    osg::Vec4Array* colarr = mGetOsgVec4Arr( osgcolorarray_ );
    if ( !colarr || colarr->size()<=idx )
    {
	pErrMsg( "Removing invalid index or last color." );
	return;
    }

    colarr->erase( colarr->begin()+idx );
}


void visBase::OSGMaterial::setTransparency( float n, int idx, bool update )
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    if ( !osgcolorarray_ )
    {
	color_.setTransparencyF( n );
	updateMaterial();
    }
    else
    {
	osg::Vec4Array* colarr = mGetOsgVec4Arr( osgcolorarray_ );
	if ( !colarr || idx >= colarr->size() )
	    return;

	(*colarr)[idx].a() = 1.f-n;
	colarr->dirty();
	updateTransparencies();
	if ( update )
	{
	    for ( int idy=0; idy<attachedgeoms_.size(); idy++ )
		attachedgeoms_[idy]->dirtyGLObjects();
	}
    }

    lckr.unlockNow();
    change.trigger();
}


void visBase::OSGMaterial::setAllTransparencies( float n )
{
    if ( !osgcolorarray_ )
    {
	setTransparency( n );
	return;
    }

    for ( int idx=0; idx<osgcolorarray_->getNumElements(); idx++ )
	setTransparency( n, idx, true );
}


float visBase::OSGMaterial::getTransparency( int idx ) const
{
    if ( !osgcolorarray_ )
	return color_.tF();

    const osg::Vec4Array* colarr = mGetOsgVec4Arr( osgcolorarray_ );
    return colarr && idx < colarr->size() ? 1.f-(*colarr)[idx].a() : 0.f;
}


const TypeSet<OD::Color> visBase::OSGMaterial::getColors()
{
    Threads::Locker lckr( lock_, Threads::Locker::ReadLock );
    TypeSet<OD::Color> colors;
    if ( osgcolorarray_ )
    {
	osg::Vec4Array* colarr = mGetOsgVec4Arr( osgcolorarray_ );
	const int sz = colarr ? colarr->size() : 0;
	colors.setSize( sz );
	for ( int idx=0; idx<sz; idx++ )
	    colors[idx] = Conv::to<OD::Color>( (*colarr)[idx] );
    }
    else
	colors += color_;

    return colors;
}


int visBase::OSGMaterial::nrOfMaterial() const
{
    Threads::Locker lckr( lock_, Threads::Locker::ReadLock );
    if ( osgcolorarray_ )
	return osgcolorarray_->getNumElements();

    return 1;
}


void visBase::OSGMaterial::clear()
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    if ( osgcolorarray_ )
	mGetOsgVec4Arr( osgcolorarray_ )->clear();
}


void visBase::OSGMaterial::attachGeometry( osg::Geometry* geom )
{
    if ( !geom || !osgcolorarray_ || osgcolorarray_->getNumElements()==0 )
	return;

    if ( attachedgeoms_.indexOf(geom) < 0 )
	attachedgeoms_ += geom;

    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    if ( colorbindtype_ == osg::Geometry::BIND_OVERALL )
    {
	osg::ref_ptr<osg::Vec4Array> colors = new osg::Vec4Array( 1 );
	(*colors)[0] = (*mGetOsgVec4Arr(osgcolorarray_))[0];
	geom->setColorArray( colors.get() );
    }
    else
	geom->setColorArray( osgcolorarray_ );

    geom->setColorBinding( (osg::Geometry::AttributeBinding)colorbindtype_ );
    geom->dirtyBound();
}


void visBase::OSGMaterial::detachGeometry( osg::Geometry* geom )
{
    Threads::Locker lckr( lock_, Threads::Locker::WriteLock );
    const int idx = attachedgeoms_.indexOf( geom );
    if ( idx < 0 )
	return;

    attachedgeoms_[idx]->setColorArray( nullptr );
    attachedgeoms_.removeSingle( idx );
}


void initVisOSGMaterial()
{
    visBase::OSGMaterial::initClass();
}
