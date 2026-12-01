/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiscenecolorbarmgr.h"

#include "notify.h"
#include "uigeninput.h"
#include "uispinbox.h"
#include "visscenecoltab.h"


uiSceneColorbarMgr::uiSceneColorbarMgr( uiParent* p,
					visBase::SceneColTabBase* coltab )
    : uiDialog(p,Setup(tr("Color Bar Settings"),mNoHelpKey))
    , scenecoltab_(coltab)
{
    setCtrlStyle( CloseOnly );

    auto* wfld = new uiLabeledSpinBox( this, uiStrings::sWidth() );
    widthfld_ = wfld->box();

    auto* hfld = new uiLabeledSpinBox( this, uiStrings::sHeight() );
    heightfld_ = hfld->box();
    hfld->attach( rightOf, wfld );

    BufferStringSet positms;
    positms.add( "Left" ).add( "Top" )
	   .add( "Right" ).add( "Bottom" );
    posfld_ = new uiGenInput( this, uiStrings::sPosition(),
			      StringListInpSpec(positms) );
    posfld_->attach( alignedBelow, wfld );
    posfld_->setValue( scenecoltab_->getPos() );

    updateLimits();
    mAttachCB( widthfld_->valueChanging, uiSceneColorbarMgr::sizeChangedCB );
    mAttachCB( heightfld_->valueChanging, uiSceneColorbarMgr::sizeChangedCB );
    mAttachCB( posfld_->valueChanged, uiSceneColorbarMgr::posChangedCB );
}


uiSceneColorbarMgr::~uiSceneColorbarMgr()
{
    detachAllNotifiers();
}


void uiSceneColorbarMgr::updateLimits()
{
    Interval<int> widthrg, heightrg;
    scenecoltab_->getSizeLimits( scenecoltab_->getOrientation(),
				 widthrg, heightrg );
    const Geom::Size2D<int> sz = scenecoltab_->getSize();
    widthfld_->setInterval( widthrg );
    heightfld_->setInterval( heightrg );
    widthfld_->setValue( sz.width() );
    heightfld_->setValue( sz.height() );
}


void uiSceneColorbarMgr::sizeChangedCB( CallBacker* )
{
    scenecoltab_->setSize( widthfld_->getIntValue(),
			   heightfld_->getIntValue() );
}


void uiSceneColorbarMgr::posChangedCB( CallBacker* )
{
    scenecoltab_->setPos(
	    sCast(visBase::SceneColTabBase::Pos,posfld_->getIntValue()) );
    NotifyStopper ns1( widthfld_->valueChanging );
    NotifyStopper ns2( heightfld_->valueChanging );
    updateLimits();
    sizeChangedCB( nullptr );
}
