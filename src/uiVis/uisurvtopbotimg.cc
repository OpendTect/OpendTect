/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uisurvtopbotimg.h"

#include "uiimagesel.h"
#include "uilabel.h"
#include "uiseparator.h"
#include "uislider.h"

#include "od_helpids.h"
#include "survinfo.h"
#include "visbackend.h"
#include "settingsaccess.h"


class uiSurvTopBotImageGrp : public uiGroup
{ mODTextTranslationClass(uiSurvTopBotImageGrp)
public:

uiSurvTopBotImageGrp( uiSurvTopBotImageDlg* p, bool istop,
		      const visBase::TopBotImage* img, const ZSampling& zrng )
    : uiGroup(p,istop ? "Top img grp" : "Bot img grp")
    , istop_(istop)
    , dlg_(p)
    , zrng_(zrng)
{
    uiImageSel::Setup su( istop_ ? tr("Top image") : tr("Bottom image" ) );
    su.filldef(false).optional( true );
    imagefld_ = new uiImageSel( this, true, su );
    imagefld_->setChecked( img ? img->isOn() : false );
    mAttachCB( imagefld_->selectionDone, uiSurvTopBotImageGrp::newImageCB );
    mAttachCB( imagefld_->optionalChecked, uiSurvTopBotImageGrp::onOffCB );

    uiSlider::Setup slsu( tr("Vertical position (Z)") );
    slsu.sldrsize(150).withedit( true );
    zposfld_ = new uiSlider( this, slsu, "Z slider" );
    zposfld_->setScale( zrng_.step_, zrng_.start_ );
    zposfld_->setInterval( zrng_ );
    zposfld_->attach( alignedBelow, imagefld_ );
    zposfld_->setValue( istop_ ? zrng_.start_ : zrng_.stop_ );
    mAttachCB( zposfld_->valueChanged, uiSurvTopBotImageGrp::coordChg );

    slsu.lbl_ = uiStrings::sTransparency();
    transpfld_ = new uiSlider( this, slsu, "Transparency slider" );
    transpfld_->attach( alignedBelow, zposfld_ );
    transpfld_->setMinValue( 0 );
    transpfld_->setMaxValue( 100 );
    transpfld_->setStep( 1 );
    transpfld_->setNrDecimalsEditFld( 0 );
    mAttachCB( transpfld_->valueChanged, uiSurvTopBotImageGrp::transpChg );
    mAttachCB( postFinalize(), uiSurvTopBotImageGrp::finalizedCB );
}


~uiSurvTopBotImageGrp()
{
    detachAllNotifiers();
}


void finalizedCB( CallBacker* )
{
    fillCurrent();
}

void fillCurrent()
{
    RefMan<visBase::TopBotImage> img = dlg_->getImage( istop_ );
    if ( !img )
	return;

    imagefld_->setChecked( img->isOn() );
    imagefld_->setInput( img->getImageID() );
    transpfld_->setValue( img->getTransparency()*100 );
    zposfld_->setValue( sCast(float,img->topLeft().z_) );
}

void newImageCB( CallBacker* )
{
    RefMan<visSurvey::Scene> scene = dlg_->getScene();
    if ( !scene )
	return;

    if ( !scene->getTopBotImage(istop_) )
	scene->createTopBotImage( istop_ );

    dlg_->newImage( istop_, imagefld_->key() );
}

void onOffCB( CallBacker* )
{
    const bool ison = imagefld_->isChecked();
    if ( ison && !dlg_->getImage(istop_) )
    {
	RefMan<visSurvey::Scene> scene = dlg_->getScene();
	if ( scene )
	{
	    scene->createTopBotImage( istop_ );
	    RefMan<visBase::TopBotImage> img = scene->getTopBotImage( istop_ );
	    if ( img )
	    {
		const Coord mincrd = SI().minCoord(true);
		const Coord maxcrd = SI().maxCoord(true);
		const double zval = zposfld_->getFValue();
		const Coord3 tlcrd( mincrd.x_, maxcrd.y_, zval );
		const Coord3 brcrd( maxcrd.x_, mincrd.y_, zval );
		img->setPos( tlcrd, brcrd );
	    }
	}
    }

    dlg_->setOn( istop_, ison );
    transpfld_->display( ison );
    zposfld_->display( ison );
}

void coordChg( CallBacker* )
{
    dlg_->setZ( istop_, zposfld_->getFValue() );
}

void transpChg( CallBacker* )
{
    dlg_->setTransparency( istop_,
			   float(transpfld_->getIntValue()/100.) );
}

    const bool		istop_;

    uiSurvTopBotImageDlg* dlg_;

    uiImageSel*		imagefld_;
    uiSlider*		transpfld_;
    uiSlider*		zposfld_;
    const ZSampling&	zrng_;
};


uiSurvTopBotImageDlg::uiSurvTopBotImageDlg( uiParent* p,
					    visSurvey::Scene& scene )
    : uiDialog(p,Setup(tr("Set Top/Bottom Images"),
		       mODHelpKey(mSurvTopBotImageDlgHelpID)))
    , scene_(&scene)
{
    setCtrlStyle( CloseOnly );

    uiLabel* lbl = nullptr;
    if ( visBase::isOSGBackend(scene.backendKey()) &&
	 !SettingsAccess().doesUserWantShading(false) )
    {
	uiString msg =
		tr("Warning: OpenGL Shading for surface rendering is turned "
		   "off.\nPlease turn on shading in the Look and Feel Settings "
		   "to display these images.\n");
	lbl = new uiLabel( this, msg );
	lbl->attach( leftBorder );
    }

    topfld_ = new uiSurvTopBotImageGrp( this, true, getImage(true).ptr(),
					scene.getTrcKeyZSampling().zsamp_ );
    if ( lbl )
	topfld_->attach( ensureBelow, lbl );

    auto* sep = new uiSeparator( this, "Hor sep" );
    sep->attach( stretchedBelow, topfld_ );

    botfld_ = new uiSurvTopBotImageGrp( this, false, getImage(false).ptr(),
					scene.getTrcKeyZSampling().zsamp_ );
    botfld_->attach( alignedBelow, topfld_ );
    botfld_->attach( ensureBelow, sep );
}


uiSurvTopBotImageDlg::~uiSurvTopBotImageDlg()
{
}


RefMan<visSurvey::Scene> uiSurvTopBotImageDlg::getScene() const	// Composition
{
    RefMan<visBase::Scene> basescene = scene_.get();
    return dCast( visSurvey::Scene*, basescene.ptr() );
}


RefMan<visBase::TopBotImage> uiSurvTopBotImageDlg::getImage( bool istop )
{
    RefMan<visSurvey::Scene> scene = getScene();
    return scene ? scene->getTopBotImage( istop ) : nullptr;
}


void uiSurvTopBotImageDlg::newImage( bool istop, const MultiID& mid )
{
    RefMan<visBase::TopBotImage> image = getImage( istop );
    if ( image )
	image->setImageID( mid );
}


void uiSurvTopBotImageDlg::setOn( bool istop, bool ison )
{
    RefMan<visBase::TopBotImage> image = getImage( istop );
    if ( image )
	image->turnOn( ison );
}


void uiSurvTopBotImageDlg::setZ( bool istop, float zval )
{
    RefMan<visBase::TopBotImage> image = getImage( istop );
    if ( !image )
	return;

    Coord3 tl = image->topLeft();
    Coord3 tr = image->topRight();
    Coord3 br = image->bottomRight();
    Coord3 bl = image->bottomLeft();
    tl.z_ = tr.z_ = br.z_ = bl.z_ = zval;
    image->setPos( tl, tr, br, bl );
}


void uiSurvTopBotImageDlg::setTransparency( bool istop, float val )
{
    RefMan<visBase::TopBotImage> image = getImage( istop );
    if ( image )
	image->setTransparency( val );
}
