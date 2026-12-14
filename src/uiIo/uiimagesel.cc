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
	importeditbut = new uiPushButton( this, tr("Import/Edit"), false );
	auto* mnu = new uiMenu;
	mnu->insertAction( new uiAction(uiStrings::sImport(),
		    mCB(this,uiImageSel,doImportCB),"import") );
	mnu->insertAction( new uiAction(uiStrings::sEdit(),
		    mCB(this,uiImageSel,doEditCB),"edit") );
	importeditbut->setMenu( mnu );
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
{}


uiImageSel::Setup::~Setup()
{}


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

    coordgrp_ = new uiImageCoordGrp( this );

    const Coord mincrd = SI().minCoord(true);
    const Coord maxcrd = SI().maxCoord(true);
    coordgrp_->setCoords( mincrd, maxcrd );

    const TrcKeySampling& hs = SI().sampling( true ).hsamp_;
    TypeSet<Coord> corners(4 );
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

    coordgrp_->setCoords( corners[nw], corners[ne],
			  corners[se], corners[sw] );

    const float anglexinl = Math::Abs(SI().angleXInl());
    const float anglexcrl = Math::Abs(SI().angleXCrl());
    const bool isnorthup = mIsZero(anglexinl,1e-6f) ||
			   mIsZero(anglexcrl,1e-6f) ||
			   mIsEqual(anglexinl,M_PI_2f,1e-6f) ||
			   mIsEqual(anglexcrl,M_PI_2f,1e-6f);

    coordgrp_->setNorthUpMode( isnorthup );
    coordgrp_->attach( alignedBelow, inputfld_ );

    outputfld_ = new uiImageSel( this, false, uiImageSel::Setup() );
    outputfld_->attach( alignedBelow, coordgrp_ );
}


uiImportImageDlg::~uiImportImageDlg()
{
    detachAllNotifiers();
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
    Coord tl, br;
    if ( coordgrp_->isNorthUpMode() )
    {
	coordgrp_->getCoords( tl, br );
	def.tlcoord_.coord() = tl;
	def.brcoord_.coord() = br;
    }
    else
    {
	Coord trcrd, bl;
	coordgrp_->getCoords( tl, trcrd, br, bl );
	def.tlcoord_.coord() = tl;
	def.trcoord_.coord() = trcrd;
	def.brcoord_.coord() = br;
	def.blcoord_.coord() = bl;
    }

    if ( !imgtr->write(def,*ioobj) )
	return false;

    ioobj->updateCreationPars();
    IOM().commitChanges( *ioobj );

    const MultiID dbky = ioobj->key();;
    importDone.trigger( dbky );

    const uiString msg = tr("Image successfully imported.\n"
			    "Do you want to import more Images?");
    const bool ret = uiMSG().askGoOn( msg, uiStrings::sYes(),
				      uiStrings::sNoCloseWindow() );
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
    modefld_ = new uiGenInput( this, tr("Corner setup"),
		BoolInpSpec(true,tr("North-up"),tr("Four corners")) );
    mAttachCB( modefld_->valueChanged, uiImageCoordGrp::modeChgCB );

    tlcrdfld_ = new uiGenInput( this, tr("NorthWest (TopLeft) coordinate"),
			    PositionInpSpec(Coord()) );
    tlcrdfld_->setElemSzPol( uiObject::MedVar );
    tlcrdfld_->attach( alignedBelow, modefld_ );

    brcrdfld_ = new uiGenInput( this, tr("SouthEast (BottomRight) coordinate"),
			    PositionInpSpec(Coord()) );
    brcrdfld_->setElemSzPol( uiObject::MedVar );
    brcrdfld_->attach( alignedBelow, tlcrdfld_ );

    rtlcrdfld_ = new uiGenInput( this, tr("NorthWest (TopLeft) coordinate"),
			    PositionInpSpec(Coord()) );
    rtlcrdfld_->setElemSzPol( uiObject::MedVar );
    rtlcrdfld_->attach( alignedBelow, modefld_ );

    rtrcrdfld_ = new uiGenInput( this, tr("NorthEast (TopRight) coordinate"),
			     PositionInpSpec(Coord()) );
    rtrcrdfld_->setElemSzPol( uiObject::MedVar );
    rtrcrdfld_->attach( alignedBelow, rtlcrdfld_ );

    rbrcrdfld_ = new uiGenInput( this, tr("SouthEast (BottomRight) coordinate"),
			    PositionInpSpec(Coord()) );
    rbrcrdfld_->setElemSzPol( uiObject::MedVar );
    rbrcrdfld_->attach( alignedBelow, rtrcrdfld_ );

    rblcrdfld_ = new uiGenInput( this, tr("SouthWest (BottomLeft) coordinate"),
			     PositionInpSpec(Coord()) );
    rblcrdfld_->setElemSzPol( uiObject::MedVar );
    rblcrdfld_->attach( alignedBelow, rbrcrdfld_ );

    setNrDecimals();
    setHAlignObj( modefld_->attachObj() );
    mAttachCB( postFinalize(), uiImageCoordGrp::initGrpCB );
}


uiImageCoordGrp::~uiImageCoordGrp()
{
    detachAllNotifiers();
}


void uiImageCoordGrp::setNrDecimals()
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


void uiImageCoordGrp::initGrpCB( CallBacker* )
{
    modeChgCB( nullptr );
}


bool uiImageCoordGrp::isNorthUpMode() const
{
    return modefld_->getBoolValue();
}


void uiImageCoordGrp::setNorthUpMode( bool yn )
{
    NotifyStopper ns( modefld_->valueChanged );
    modefld_->setValue( yn );
    modeChgCB( nullptr );
}


void uiImageCoordGrp::modeChgCB( CallBacker* )
{
    const bool northup = isNorthUpMode();
    tlcrdfld_->display( northup );
    brcrdfld_->display( northup );
    rtlcrdfld_->display( !northup );
    rtrcrdfld_->display( !northup );
    rbrcrdfld_->display( !northup );
    rblcrdfld_->display( !northup );
}


void uiImageCoordGrp::setCoords( const Coord& tl, const Coord& br )
{
    NotifyStopper ns( modefld_->valueChanged );
    setNorthUpMode( true );
    tlcrdfld_->setValue( tl );
    brcrdfld_->setValue( br );
    setNrDecimals();
    modeChgCB( nullptr );
}


void uiImageCoordGrp::setCoords( const Coord& tl, const Coord& trcrd,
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


void uiImageCoordGrp::getCoords( Coord& tl, Coord& br ) const
{
    tl = tlcrdfld_->getCoord();
    br = brcrdfld_->getCoord();
}


void uiImageCoordGrp::getCoords( Coord& tl, Coord& trcrd,
				 Coord& br, Coord& bl ) const
{
    tl = rtlcrdfld_->getCoord();
    br = rbrcrdfld_->getCoord();
    trcrd = rtrcrdfld_->getCoord();
    bl = rblcrdfld_->getCoord();
}


void uiImageCoordGrp::fillCoords( const IOObj& ioobj )
{
    ImageDef def;
    def.setBaseDir( IOM().rootDir().fullPath() );
    ODImageDefTranslator::readDef( def, ioobj );
    if ( def.isNorthUp() || !def.hasFourCorners() )
	setCoords( def.topLeft(), def.bottomRight() );
    else
	setCoords( def.topLeft(), def.topRight(),
		   def.bottomRight(), def.bottomLeft() );
}


bool uiImageCoordGrp::saveCoords( const IOObj& ioobj )
{
    ImageDef def;
    def.setBaseDir( IOM().rootDir().fullPath() );
    ODImageDefTranslator::readDef( def, ioobj );

    if ( isNorthUpMode() )
    {
	Coord tl, br;
	getCoords( tl, br );
	def.tlcoord_.coord() = tl;
	def.brcoord_.coord() = br;
    }
    else
    {
	Coord tl, trcrd, br, bl;
	getCoords( tl, trcrd, br, bl );
	def.tlcoord_.coord() = tl;
	def.trcoord_.coord() = trcrd;
	def.brcoord_.coord() = br;
	def.blcoord_.coord() = bl;
    }

    return ODImageDefTranslator::writeDef( def, ioobj );
}


void uiImageCoordGrp::fillPar( IOPar& par ) const
{
    if ( isNorthUpMode() )
    {
	Coord tl, br;
	getCoords( tl, br );
	par.set( IOPar::compKey(sKey::Position(),0), Coord3(tl,mUdf(double)) );
	par.set( IOPar::compKey(sKey::Position(),1), Coord3(br,mUdf(double)) );
    }
    else
    {
	Coord tl, trcrd, br, bl;
	getCoords( tl, trcrd, br, bl );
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
    if ( !def.usePar(par) || !def.hasCorners() )
	return false;

    if ( def.isNorthUp() || !def.hasFourCorners() )
	setCoords( def.topLeft(), def.bottomRight() );
    else
	setCoords( def.topLeft(), def.topRight(),
		def.bottomRight(), def.bottomLeft() );

    return true;
}


// uiEditImageDlg

uiEditImageDlg::uiEditImageDlg( uiParent* p, const IOObj& ioobj )
    : uiDialog(p,Setup(tr("Edit Image"),mTODOHelpKey))
    , ioobj_(ioobj)
    , editDone(this)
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
