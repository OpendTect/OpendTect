/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiscenecolorbarmgr.h"

#include "notify.h"
#include "ui3dviewerbase.h"
#include "uigeninput.h"
#include "uispinbox.h"


uiSceneColorbarMgr::uiSceneColorbarMgr( uiParent* p, ui3DViewerBase& viewer )
    : uiDialog(p,Setup(tr("Color Bar Settings"),mNoHelpKey))
    , viewer_(viewer)
{
    setCtrlStyle( CloseOnly );

    auto* wfld = new uiLabeledSpinBox( this, uiStrings::sWidth() );
    widthfld_ = wfld->box();

    auto* hfld = new uiLabeledSpinBox( this, uiStrings::sHeight() );
    heightfld_ = hfld->box();
    hfld->attach( rightOf, wfld );

    posfld_ = new uiGenInput( this, uiStrings::sPosition(),
			      StringListInpSpec(OD::ColorBarPosDef()) );
    posfld_->attach( alignedBelow, wfld );
    posfld_->setValue( int(viewer_.getColorBarPos()) );

    updateLimits();
    mAttachCB( widthfld_->valueChanging, uiSceneColorbarMgr::sizeChangedCB );
    mAttachCB( heightfld_->valueChanging, uiSceneColorbarMgr::sizeChangedCB );
    mAttachCB( posfld_->valueChanged, uiSceneColorbarMgr::posChangedCB );
}


uiSceneColorbarMgr::~uiSceneColorbarMgr()
{
    detachAllNotifiers();
}


bool uiSceneColorbarMgr::isHorizontal() const
{
    const OD::ColorBarPos pos = viewer_.getColorBarPos();
    return pos==OD::ColorBarPos::Top || pos==OD::ColorBarPos::Bottom;
}


void uiSceneColorbarMgr::updateLimits()
{
    Interval<int> widthrg, heightrg;
    viewer_.getColorBarSizeLimits( isHorizontal(), widthrg, heightrg );
    const Geom::Size2D<int> sz = viewer_.getColorBarSize();
    widthfld_->setInterval( widthrg );
    heightfld_->setInterval( heightrg );
    widthfld_->setValue( sz.width() );
    heightfld_->setValue( sz.height() );
}


void uiSceneColorbarMgr::sizeChangedCB( CallBacker* )
{
    viewer_.setColorBarSize( widthfld_->getIntValue(),
			     heightfld_->getIntValue() );
}


void uiSceneColorbarMgr::posChangedCB( CallBacker* )
{
    viewer_.setColorBarPos( sCast(OD::ColorBarPos,posfld_->getIntValue()) );
    NotifyStopper ns1( widthfld_->valueChanging );
    NotifyStopper ns2( heightfld_->valueChanging );
    updateLimits();
    sizeChangedCB( nullptr );
}
