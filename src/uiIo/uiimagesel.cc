/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiimagesel.h"

#include "commondefs.h"
#include "filepath.h"
#include "imagedeftr.h"
#include "ioman.h"
#include "ioobj.h"
#include "keystrs.h"
#include "oddirs.h"
#include "survinfo.h"

#include "uibutton.h"
#include "uigeninput.h"
#include "uifileinput.h"
#include "uimenu.h"
#include "uimsg.h"
#include "uipixmap.h"

#include "hiddenparam.h"


//uiImageSel

uiImageSel::uiImageSel( uiParent* p, bool forread, const Setup& su )
    : uiIOObjSel(p,mRWIOObjContext(ImageDef,forread),su)
{
    if ( su.seltxt_.isEmpty() )
	setLabelText( forread ? uiStrings::phrInput( uiStrings::sImage() )
			      : uiStrings::phrOutput( uiStrings::sImage() ) );

    if ( !forread )
	return;

    uiPushButton* importeditbut = nullptr;
    if ( su.withimport_ && su.withedit_ )
    {
	auto* mnu = new uiMenu;
	mnu->insertAction( new uiAction(uiStrings::sImport(),
		    mCB(this,uiImageSel,doImportCB),"import") );
	mnu->insertAction( new uiAction(uiStrings::sEdit(),
		    mCB(this,uiImageSel,doEditCB),"edit") );
	auto* but =
		new uiPushButtonWithMenu( this, tr("Import/Edit"), false, mnu );
	importeditbut = but;
    }
    else if ( su.withimport_ )
    {
	importeditbut = new uiPushButton( this, uiStrings::sImport(), false );
	mAttachCB( importeditbut->activated, uiImageSel::doImportCB );
    }
    else if ( su.withedit_ )
    {
	importeditbut = new uiPushButton( this, uiStrings::sEdit(), false );
	mAttachCB( importeditbut->activated, uiImageSel::doEditCB );
    }

    if ( importeditbut )
    {
	importeditbut->attach( rightOf, this->selbut_ );
	importeditbut->setMinimumWidthInChar( importeditbut->name().size()+3 );
    }
}


uiImageSel::~uiImageSel()
{
    detachAllNotifiers();
}


void uiImageSel::doImportCB( CallBacker* )
{
    uiImportImageDlg dlg( this );
    mAttachCB( dlg.importDone, uiImageSel::importDoneCB );
    dlg.go();
}


void uiImageSel::importDoneCB( CallBacker* cb )
{
    if ( !cb || !cb->isCapsule() )
	return;

    mCBCapsuleUnpack(const MultiID&,dbky,cb);
    setInput( dbky );
    selectionDone.trigger();
    if ( optbox_ )
    {
	setChecked( !dbky.isUdf() );
	optionalChecked.trigger();
    }
}


void uiImageSel::doEditCB( CallBacker* )
{
    const IOObj* curioobj = ioobj( true );
    if ( !curioobj )
    {
	uiMSG().error( tr("Please select or import an image first") );
	return;
    }

    uiEditImageDlg dlg( this, *curioobj );
    mAttachCB( dlg.editDone, uiImageSel::editDoneCB );
    dlg.go();
}


void uiImageSel::editDoneCB( CallBacker* )
{
    selectionDone.trigger();
}


// uiImageSel::Setup

uiImageSel::Setup::Setup( const uiString& seltxt )
    : uiIOObjSel::Setup(seltxt)
    , withimport_(true)
    , withedit_(true)
{}


uiImageSel::Setup::~Setup()
{
}


// uiImageCoordGrp extras (HiddenParam - cannot add members on 8.0)

class uiImageCoordGrpExtra : public CallBacker
{ mODTextTranslationClass(uiImageCoordGrpExtra)
public:

uiImageCoordGrpExtra( uiGroup* p, uiGenInput* tlcrdfld, uiGenInput* brcrdfld )
    : tlcrdfld_(tlcrdfld)
    , brcrdfld_(brcrdfld)
{
    modefld_ = new uiGenInput( p, tr("Corner setup"),
		BoolInpSpec(true,tr("North-up"),tr("Four corners")) );
    mAttachCB( modefld_->valueChanged, uiImageCoordGrpExtra::modeChgCB );

    tlcrdfld_->attach( alignedBelow, modefld_ );
    brcrdfld_->attach( alignedBelow, tlcrdfld_ );

    rtlcrdfld_ = new uiGenInput( p, tr("NorthWest (TopLeft) coordinate"),
			    PositionInpSpec(Coord()) );
    rtlcrdfld_->setElemSzPol( uiObject::MedVar );
    rtlcrdfld_->attach( alignedBelow, modefld_ );

    rtrcrdfld_ = new uiGenInput( p, tr("NorthEast (TopRight) coordinate"),
			     PositionInpSpec(Coord()) );
    rtrcrdfld_->setElemSzPol( uiObject::MedVar );
    rtrcrdfld_->attach( alignedBelow, rtlcrdfld_ );

    rbrcrdfld_ = new uiGenInput( p, tr("SouthEast (BottomRight) coordinate"),
			    PositionInpSpec(Coord()) );
    rbrcrdfld_->setElemSzPol( uiObject::MedVar );
    rbrcrdfld_->attach( alignedBelow, rtrcrdfld_ );

    rblcrdfld_ = new uiGenInput( p, tr("SouthWest (BottomLeft) coordinate"),
			     PositionInpSpec(Coord()) );
    rblcrdfld_->setElemSzPol( uiObject::MedVar );
    rblcrdfld_->attach( alignedBelow, rbrcrdfld_ );

    setNrDecimals();
    mAttachCB( p->postFinalize(), uiImageCoordGrpExtra::initGrpCB );
}


~uiImageCoordGrpExtra()
{
    detachAllNotifiers();
}


void setNrDecimals()
{
    const int nrdec = SI().nrXYDecimals();
    tlcrdfld_->setNrDecimals( nrdec, 0 );
    tlcrdfld_->setNrDecimals( nrdec, 1 );
    brcrdfld_->setNrDecimals( nrdec, 0 );
    brcrdfld_->setNrDecimals( nrdec, 1 );
    rtlcrdfld_->setNrDecimals( nrdec, 0 );
    rtlcrdfld_->setNrDecimals( nrdec, 1 );
    rtrcrdfld_->setNrDecimals( nrdec, 0 );
    rtrcrdfld_->setNrDecimals( nrdec, 1 );
    rbrcrdfld_->setNrDecimals( nrdec, 0 );
    rbrcrdfld_->setNrDecimals( nrdec, 1 );
    rblcrdfld_->setNrDecimals( nrdec, 0 );
    rblcrdfld_->setNrDecimals( nrdec, 1 );
}


void initGrpCB( CallBacker* )
{
    modeChgCB( nullptr );
}


bool isNorthUpMode() const
{
    return modefld_->getBoolValue();
}


void setNorthUpMode( bool yn )
{
    NotifyStopper ns( modefld_->valueChanged );
    modefld_->setValue( yn );
    modeChgCB( nullptr );
}


void modeChgCB( CallBacker* )
{
    const bool northup = isNorthUpMode();
    tlcrdfld_->display( northup );
    brcrdfld_->display( northup );
    rtlcrdfld_->display( !northup );
    rtrcrdfld_->display( !northup );
    rbrcrdfld_->display( !northup );
    rblcrdfld_->display( !northup );
}


void setCoords( const Coord& tl, const Coord& br )
{
    NotifyStopper ns( modefld_->valueChanged );
    setNorthUpMode( true );
    tlcrdfld_->setValue( tl );
    brcrdfld_->setValue( br );
    setNrDecimals();
    modeChgCB( nullptr );
}


void setCoords( const Coord& tl, const Coord& trcrd,
		const Coord& br, const Coord& bl )
{
    NotifyStopper ns( modefld_->valueChanged );
    setNorthUpMode( false );
    rtlcrdfld_->setValue( tl );
    rtrcrdfld_->setValue( trcrd );
    rbrcrdfld_->setValue( br );
    rblcrdfld_->setValue( bl );
    setNrDecimals();
    modeChgCB( nullptr );
}


void getCoords( Coord& tl, Coord& br ) const
{
    tl = tlcrdfld_->getCoord();
    br = brcrdfld_->getCoord();
}


void getCoords( Coord& tl, Coord& trcrd, Coord& br, Coord& bl ) const
{
    tl = rtlcrdfld_->getCoord();
    br = rbrcrdfld_->getCoord();
    trcrd = rtrcrdfld_->getCoord();
    bl = rblcrdfld_->getCoord();
}


uiGenInput*	modefld_;
uiGenInput*	tlcrdfld_;
uiGenInput*	brcrdfld_;
uiGenInput*	rtlcrdfld_;
uiGenInput*	rtrcrdfld_;
uiGenInput*	rbrcrdfld_;
uiGenInput*	rblcrdfld_;

};


static HiddenParam<uiImageCoordGrp,uiImageCoordGrpExtra*>
			uiimagecoordgrp_hp_imgcoord_( nullptr );
static HiddenParam<uiImportImageDlg,uiImageCoordGrp*>
			uiimportimage_hp_importcoord_( nullptr );


static uiImageCoordGrpExtra* getCoordExtra( const uiImageCoordGrp* grp )
{
    return uiimagecoordgrp_hp_imgcoord_.getParam(
			const_cast<uiImageCoordGrp*>(grp) );
}


// uiImportImageDlg

uiImportImageDlg::uiImportImageDlg( uiParent* p )
    : uiDialog(p,Setup(tr("Import Image"),mTODOHelpKey))
    , importDone(this)
{
    setOkCancelText( uiStrings::sImport(), uiStrings::sClose() );

    BufferString filefilter;
    getImageFileFilter( filefilter, true, false );
    uiFileInput::Setup su( uiFileDialog::Img );
    su.filter( filefilter ).defseldir( GetDataDir() );
    inputfld_ = new uiFileInput( this, tr("Input image file"), su );
    mAttachCB( inputfld_->valueChanged, uiImportImageDlg::fileSelectedCB );

    const Coord mincrd = SI().minCoord(true);
    const Coord maxcrd = SI().maxCoord(true);
    // Keep original members for ABI; real UI lives in uiImageCoordGrp.
    tlcrdfld_ = new uiGenInput( this, tr("NorthWest (TopLeft) coordinate"),
                                PositionInpSpec(Coord(mincrd.x_,maxcrd.y_)) );
    tlcrdfld_->display( false );
    brcrdfld_ = new uiGenInput( this, tr("SouthEast (BottomRight) coordinate"),
                                PositionInpSpec(Coord(maxcrd.x_,mincrd.y_)) );
    brcrdfld_->display( false );

    auto* coordgrp = new uiImageCoordGrp( this );
    coordgrp->attach( alignedBelow, inputfld_ );
    uiimportimage_hp_importcoord_.setParam( this, coordgrp );

    uiImageCoordGrpExtra* extra = getCoordExtra( coordgrp );
    // North-up defaults: NW / SE of the work-area bounding box
    extra->setCoords( Coord(mincrd.x_,maxcrd.y_),
		      Coord(maxcrd.x_,mincrd.y_) );

    const TrcKeySampling& hs = SI().sampling( true ).hsamp_;
    TypeSet<Coord> corners( 4, Coord::udf() );
    for ( int idx=0; idx<corners.size(); idx++ )
	corners[idx] = SI().transform( hs.corner(idx) );

    // Label as NW/NE/SE/SW (image TL/TR/BR/BL), not by BinID order.
    int nw = 0, ne = 0, se = 0, sw = 0;
    for ( int idx=1; idx<corners.size(); idx++ )
    {
	if ( corners[idx].y_ - corners[idx].x_ >
	     corners[nw].y_ - corners[nw].x_ )
	    nw = idx;

	if ( corners[idx].x_ + corners[idx].y_ >
	     corners[ne].x_ + corners[ne].y_ )
	    ne = idx;

	if ( corners[idx].x_ - corners[idx].y_ >
	     corners[se].x_ - corners[se].y_ )
	    se = idx;

	if ( corners[idx].x_ + corners[idx].y_ <
	     corners[sw].x_ + corners[sw].y_ )
	    sw = idx;
    }

    extra->setCoords( corners[nw], corners[ne],
		      corners[se], corners[sw] );

    const float anglexinl = Math::Abs(SI().angleXInl());
    const float anglexcrl = Math::Abs(SI().angleXCrl());
    const bool isnorthup = mIsZero(anglexinl,1e-6f) ||
			   mIsZero(anglexcrl,1e-6f) ||
			   mIsEqual(anglexinl,M_PI_2f,1e-6f) ||
			   mIsEqual(anglexcrl,M_PI_2f,1e-6f);
    extra->setNorthUpMode( isnorthup );

    outputfld_ = new uiImageSel( this, false, uiImageSel::Setup() );
    outputfld_->attach( alignedBelow, coordgrp );

    mAttachCB( postFinalize(), uiImportImageDlg::finalizeCB );
}


uiImportImageDlg::~uiImportImageDlg()
{
    detachAllNotifiers();
    uiimportimage_hp_importcoord_.removeParam( this );
}


void uiImportImageDlg::finalizeCB( CallBacker* )
{
    const int nrdec = SI().nrXYDecimals();
    tlcrdfld_->setNrDecimals( nrdec, 0 );
    tlcrdfld_->setNrDecimals( nrdec, 1 );
    brcrdfld_->setNrDecimals( nrdec, 0 );
    brcrdfld_->setNrDecimals( nrdec, 1 );
}


bool uiImportImageDlg::isFileFormatSupported( const char* fnm )
{
    if ( isImageFormatSupported(fnm) )
	return true;

    BufferStringSet formatdescs;
    getImageFormatDescs( formatdescs, true, false );
    uiMSG().error( tr("The selected file format is not supported.\n\n"
		"Following is the list of supported formats:\n%1")
		.arg(formatdescs.cat()) );
    return false;
}


bool uiImportImageDlg::acceptOK( CallBacker* )
{
    const StringView fnm = inputfld_->fileName();
    if ( fnm.isEmpty() )
    {
	uiMSG().error( tr("Please select an image file") );
	return false;
    }

    if ( !File::exists(fnm.buf()) )
    {
	uiMSG().error( tr("Selected image file does not exist") );
	return false;
    }

    if ( !isFileFormatSupported(fnm) )
	return false;

    outputfld_->reset();
    const IOObj* ioobj = outputfld_->ioobj();
    if ( !ioobj )
	return false;

    PtrMan<Translator> translator = ioobj->createTranslator();
    mDynamicCastGet(ODImageDefTranslator*,imgtr,translator.ptr())
    if ( !imgtr )
	return false;

    ImageDef def;
    def.setBaseDir( IOM().rootDir().fullPath() ).setFileName( fnm );

    uiImageCoordGrp* coordgrp = uiimportimage_hp_importcoord_.getParam( this );
    IOPar crdpar;
    coordgrp->fillPar( crdpar );
    def.usePar( crdpar );

    if ( !imgtr->write(def,*ioobj) )
	return false;

    ioobj->updateCreationPars();
    IOM().commitChanges( *ioobj );

    const MultiID dbky = ioobj->key();;
    importDone.trigger( dbky );

    const uiString msg = tr("Image successfully imported.\n"
			    "Do you want to import more Images?");
    const bool ret = uiMSG().askGoOn( msg, uiStrings::sYes(),
				      tr("No, close window") );
    return !ret;
}


void uiImportImageDlg::fileSelectedCB( CallBacker* )
{
    const FilePath fnmfp( inputfld_->fileName() );
    if ( !isFileFormatSupported(fnmfp.fullPath().buf()) )
	return;

    outputfld_->setInputText( fnmfp.baseName() );
}


// uiImageCoordGrp

uiImageCoordGrp::uiImageCoordGrp( uiParent* p )
    : uiGroup(p,"Image Coordinate Group")
{
    tlcrdfld_ = new uiGenInput( this, tr("NorthWest (TopLeft) coordinate"),
			     PositionInpSpec(Coord()) );
    tlcrdfld_->setElemSzPol( uiObject::MedVar );

    brcrdfld_ = new uiGenInput( this, tr("SouthEast (BottomRight) coordinate"),
			     PositionInpSpec(Coord()) );
    brcrdfld_->setElemSzPol( uiObject::MedVar );
    brcrdfld_->attach( alignedBelow, tlcrdfld_ );

    auto* extra = new uiImageCoordGrpExtra( this, tlcrdfld_, brcrdfld_ );
    uiimagecoordgrp_hp_imgcoord_.setParam( this, extra );

    setHAlignObj( extra->modefld_->attachObj() );
}


uiImageCoordGrp::~uiImageCoordGrp()
{
    uiimagecoordgrp_hp_imgcoord_.removeAndDeleteParam( this );
}


void uiImageCoordGrp::fillCoords( const IOObj& ioobj )
{
    ImageDef def;
    def.setBaseDir( IOM().rootDir().fullPath() );
    ODImageDefTranslator::readDef( def, ioobj );

    uiImageCoordGrpExtra* extra = getCoordExtra( this );
    if ( def.isNorthUp() || !def.hasFourCorners() )
	extra->setCoords( def.topLeft(), def.bottomRight() );
    else
	extra->setCoords( def.topLeft(), def.topRight(),
			  def.bottomRight(), def.bottomLeft() );
}


bool uiImageCoordGrp::saveCoords( const IOObj& ioobj )
{
    ImageDef def;
    def.setBaseDir( IOM().rootDir().fullPath() );
    ODImageDefTranslator::readDef( def, ioobj );

    uiImageCoordGrpExtra* extra = getCoordExtra( this );
    if ( extra->isNorthUpMode() )
    {
	Coord tl, br;
	extra->getCoords( tl, br );
	def.tlcoord_.coord() = tl;
	def.brcoord_.coord() = br;
	mSetUdf( def.trcoord_ );
	mSetUdf( def.blcoord_ );
    }
    else
    {
	Coord tl, trcrd, br, bl;
	extra->getCoords( tl, trcrd, br, bl );
	def.tlcoord_.coord() = tl;
	def.trcoord_.coord() = trcrd;
	def.brcoord_.coord() = br;
	def.blcoord_.coord() = bl;
    }

    return ODImageDefTranslator::writeDef( def, ioobj );
}


void uiImageCoordGrp::fillPar( IOPar& par ) const
{
    uiImageCoordGrpExtra* extra = getCoordExtra( this );
    if ( extra->isNorthUpMode() )
    {
	Coord tl, br;
	extra->getCoords( tl, br );
	par.set( IOPar::compKey(sKey::Position(),0), Coord3(tl,mUdf(double)) );
	par.set( IOPar::compKey(sKey::Position(),1), Coord3(br,mUdf(double)) );
    }
    else
    {
	Coord tl, trcrd, br, bl;
	extra->getCoords( tl, trcrd, br, bl );
	par.set( IOPar::compKey(sKey::Position(),0), Coord3(tl,mUdf(double)) );
	par.set( IOPar::compKey(sKey::Position(),1), Coord3(br,mUdf(double)) );
	par.set( IOPar::compKey(sKey::Position(),2),
		 Coord3(trcrd,mUdf(double)) );
	par.set( IOPar::compKey(sKey::Position(),3), Coord3(bl,mUdf(double)) );
    }
}


bool uiImageCoordGrp::usePar( const IOPar& par )
{
    ImageDef def;
    // Positions are read even when FileSpec keys are absent (returns false).
    def.usePar( par );
    if ( !def.hasCorners() )
	return false;

    uiImageCoordGrpExtra* extra = getCoordExtra( this );
    if ( def.isNorthUp() || !def.hasFourCorners() )
	extra->setCoords( def.topLeft(), def.bottomRight() );
    else
	extra->setCoords( def.topLeft(), def.topRight(),
			  def.bottomRight(), def.bottomLeft() );

    return true;
}


// uiEditImageDlg

uiEditImageDlg::uiEditImageDlg( uiParent* p, const IOObj& ioobj )
    : uiDialog(p,Setup(tr("Edit Image"),mTODOHelpKey))
    , editDone(this)
    , ioobj_(ioobj)
{
    setOkCancelText( uiStrings::sEdit(), uiStrings::sClose() );

    imagegrp_ = new uiImageCoordGrp( this );

    mAttachCB( postFinalize(), uiEditImageDlg::finalizeCB );
}


uiEditImageDlg::~uiEditImageDlg()
{
    detachAllNotifiers();
}


void uiEditImageDlg::finalizeCB( CallBacker* )
{
    imagegrp_->fillCoords( ioobj_ );
}


bool uiEditImageDlg::acceptOK( CallBacker* )
{
    const bool res = imagegrp_->saveCoords( ioobj_ );
    if ( res )
	editDone.trigger();

    return res;
}
