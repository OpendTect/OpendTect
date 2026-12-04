/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osgdataobject.h"
#include "visobject.h"
#include "iopar.h"
#include "keystrs.h"
#include "visevent.h"
#include "vismaterial.h"
#include "vistransform.h"
#include <osg/Group>
#include <osg/BlendFunc>

namespace visBase
{
// VisualObjectImpl

VisualObjectImpl::VisualObjectImpl( const char* backendkey, bool issel )
    : VisualObject( backendkey, issel )
{
    osgroot_ = new osg::Group;
    OSGDataObject::setNode( *this, osgroot_ );
}


void VisualObjectImpl::setMaterial( Material* mt )
{
    osg::StateSet* ss = osgroot_ ? osgroot_->getOrCreateStateSet() : nullptr;
    if ( material_ )
    {
	removeNodeState( material_.ptr() );
	mDetachCB( material_->change, VisualObjectImpl::materialChangeCB );
    }

    material_ = mt;

    if ( material_ )
    {
	mAttachCB( material_->change, VisualObjectImpl::materialChangeCB );
	if ( ss )
	    ss->setDataVariance( osg::Object::DYNAMIC );

	addNodeState( material_.ptr() );
    }
}


void VisualObjectImpl::materialChangeCB( CallBacker* )
{
    if ( !osgroot_ )
	return;

    osg::StateSet* ss = osgroot_->getOrCreateStateSet();

    const bool transparent = getMaterial()->getTransparency() > 0.0;

    if ( transparent && ss->getRenderingHint()!=osg::StateSet::TRANSPARENT_BIN )
    {
	osg::ref_ptr<osg::BlendFunc> blendFunc = new osg::BlendFunc;
	blendFunc->setFunction( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	ss->setAttributeAndModes( blendFunc );
	ss->setRenderingHint( osg::StateSet::TRANSPARENT_BIN );
    }

    if ( !transparent && ss->getRenderingHint()!=osg::StateSet::OPAQUE_BIN )
    {
	ss->removeAttribute( osg::StateAttribute::BLENDFUNC );
	ss->setRenderingHint( osg::StateSet::OPAQUE_BIN );
    }
}


Material* VisualObjectImpl::getMaterial()
{
    if ( !material_ )
    {
	RefMan<Material> newmt = Material::create( backendKey() );
	setMaterial( newmt.ptr() );
    }

    return material_.ptr();
}



void VisualObjectImpl::setGroupNode( osg::Group* grpnode )
{
    if ( !grpnode || !osgroot_ || osgroot_==grpnode )
	return;

    osg::ref_ptr<osg::Group> newgroup = grpnode;

    for ( int idx=0; idx<osgroot_->getNumChildren(); idx++ )
	grpnode->addChild( osgroot_->getChild(idx) );

    if ( osgroot_->getStateSet() )
    grpnode->setStateSet( osgroot_->getStateSet() );

    OSGDataObject::setNode(*this,  grpnode );
    osgroot_ = grpnode;
}


void VisualObjectImpl::setGroupNode( DataObject* dobj )
{
    if ( !dobj )
	return;

    osg::Node* node = OSGDataObject::node(*dobj);
    mDynamicCastGet(osg::Group*,grp,node)
    setGroupNode( grp );
}


int VisualObjectImpl::addChild( osg::Node* nn )
{
    if ( !nn || !osgroot_ )
	return -1;

    const int res = osgroot_->addChild( nn );
    requestSingleRedraw();
    return res;
}


void VisualObjectImpl::insertChild( int pos, osg::Node* nn )
{
    if ( !osgroot_ || !nn )
	return;

    osgroot_->insertChild( pos, nn );
    requestSingleRedraw();
}


void VisualObjectImpl::removeChild( osg::Node* nn )
{
    if ( !osgroot_ || !nn )
	return;

    osgroot_->removeChild( nn );
    requestSingleRedraw();
}


int VisualObjectImpl::childIndex( const osg::Node* nn ) const
{
    if ( !osgroot_ || !nn )
	return -1;

    const int idx = osgroot_->getChildIndex(nn);
    if ( idx==osgroot_->getNumChildren() )
	return -1;
    return idx;
}


bool VisualObjectImpl::usePar( const IOPar& iopar )
{
    if ( material_ )
    {
	PtrMan<IOPar> matpar = iopar.subselect( sKeyMaterial() );
	if ( matpar )
	    material_->usePar( *matpar );
    }

    bool isonsw;
    if ( iopar.getYN(sKeyIsOn(),isonsw) )
	turnOn( isonsw );

    const BufferString nm = iopar.find( sKey::Name() );

    if ( !nm.isEmpty() )
	setName( nm );

    return true;
}


void VisualObjectImpl::fillPar( IOPar& iopar ) const
{
    if ( material_ )
    {
	IOPar materialpar;
	material_->fillPar( materialpar );
	iopar.mergeComp( materialpar, sKeyMaterial() );

    }

    iopar.setYN( sKeyIsOn(), isOn() );

  /*  const StringView nm = name();
    if ( !nm.isEmpty() )
	iopar.set( sKey::Name(),nm );*/

}


} // namespace visBase
