/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uivisisosurface.h"

#include "coltabmapper.h"
#include "marchingcubes.h"
#include "picksettr.h"

#include "uibutton.h"
#include "uigeninput.h"
#include "uihistogramdisplay.h"
#include "uiioobjsel.h"
#include "uimsg.h"
#include "uistatsdisplay.h"
#include "uitaskrunner.h"
#include "vismarchingcubessurface.h"
#include "visvolumedisplay.h"


uiVisIsoSurfaceThresholdDlg::uiVisIsoSurfaceThresholdDlg( uiParent* p,
	visBase::MarchingCubesSurface* isosurface,
	visSurvey::VolumeDisplay* vd, int attrib )
    : uiDlgGroup( p, tr("Iso surface threshold") )
    , isosurfacedisplay_( isosurface )
    , vd_( vd )
    , initialvalue_( vd->isoValue( isosurface ) )
{
    bool fullmode = vd->isFullMode(isosurface);
    modefld_ = new uiGenInput( this, tr("Mode"),
	    BoolInpSpec(true,tr("Full volume"),tr("Seed based")) );
    modefld_->setValue( fullmode );
    modefld_->valueChanged.notify(
	    mCB(this,uiVisIsoSurfaceThresholdDlg,modeChangeCB) );

    seedselfld_ = new uiIOObjSel( this, *mMkCtxtIOObj(PickSet), tr("Seeds") );
    MultiID mid = vd->getSeedsID( isosurface );
    if ( !mid.isUdf() )
    	seedselfld_->setInput( mid );

    seedselfld_->display( !fullmode );
    seedselfld_->attach( alignedBelow, modefld_ );

    aboveisovaluefld_ = new uiGenInput( this, tr("Seeds value"),
	    BoolInpSpec(true,tr("Above iso-value"),tr("Below iso-value")) );
    aboveisovaluefld_->display( !fullmode );
    aboveisovaluefld_->setValue( vd->seedAboveIsovalue(isosurface) );
    aboveisovaluefld_->attach( alignedBelow, seedselfld_ );

    TypeSet<float> histogram;
    if ( vd->getHistogram(attrib) ) histogram = *vd->getHistogram(attrib);
    const ColTab::MapperSetup* ms = vd->getColTabMapperSetup( attrib );
    const Interval<float> rg = ms->range_;

    uiStatsDisplay::Setup su; su.withtext(false);
    statsdisplay_ = new uiStatsDisplay( this, su );
    statsdisplay_->funcDisp()->setHistogram( histogram, rg );
    statsdisplay_->attach( leftAlignedBelow, aboveisovaluefld_ );

    OD::LineStyle linestyle;
    linestyle.width_ = 2;
    linestyle.color_ = OD::Color( 255, 0, 0 );
    isovallineidx_ = funcDisp().addVerticalLine( linestyle );
    linestyle.color_ = OD::Color( 0, 150, 0 );
    initiallineidx_ = funcDisp().addVerticalLine( linestyle );
    linestyle.color_ = OD::Color( 0, 255, 0 );
    thresholdlineidx_ = funcDisp().addVerticalLine( linestyle );
    mAttachCB( funcDisp().mousePressed,
	       uiVisIsoSurfaceThresholdDlg::mousePressed );
    mAttachCB( funcDisp().doubleClicked,
	       uiVisIsoSurfaceThresholdDlg::doubleClick );

    thresholdfld_ = new uiGenInput( this, tr("Iso value"),
	    			    FloatInpSpec(initialvalue_) );
    thresholdfld_->setValue( vd->isoValue(isosurface) );
    thresholdfld_->attach( leftAlignedBelow, statsdisplay_ );
    updatebutton_ = new uiPushButton( this, tr("Update"),
	    mCB(this,uiVisIsoSurfaceThresholdDlg,updatePressed), true );
    updatebutton_->attach( rightOf, thresholdfld_ );
    updatebutton_->display( false );
    drawHistogram();
}


uiVisIsoSurfaceThresholdDlg::~uiVisIsoSurfaceThresholdDlg()
{
    detachAllNotifiers();
}


bool uiVisIsoSurfaceThresholdDlg::acceptOK()
{
    if ( mIsUdf(thresholdfld_->getFValue()) )
    {
	uiMSG().error( tr("Please define the threshhold.") );
	return false;
    }

    updatePressed( 0 );

    if ( !vd_->isFullMode(isosurfacedisplay_) &&
	  vd_->getSeedsID(isosurfacedisplay_).isUdf() )
	return false;

    return true;
}


bool uiVisIsoSurfaceThresholdDlg::rejectOK()
{
    modefld_->setValue( vd_->isFullMode(isosurfacedisplay_) );
    aboveisovaluefld_->setValue( vd_->seedAboveIsovalue(isosurfacedisplay_) );
    seedselfld_->setInput( vd_->getSeedsID(isosurfacedisplay_) );

    return revertChanges();
}


bool uiVisIsoSurfaceThresholdDlg::revertChanges()
{
    const float curvalue = vd_->isoValue( isosurfacedisplay_ );
    if ( mIsZero(curvalue,mDefEps) && mIsZero(initialvalue_,mDefEps) )
	return true;

    const float prec = sCast(float,(curvalue+initialvalue_)*5e-4);
    if ( !mIsEqual(curvalue,initialvalue_,prec) )
	updateIsoDisplay(initialvalue_);

    return true;
}


void uiVisIsoSurfaceThresholdDlg::updatePressed(CallBacker*)
{
    const float oldthreshhold = vd_->isoValue( isosurfacedisplay_ );
    const float newthreshhold = thresholdfld_->getFValue();
    if ( mIsUdf(newthreshhold) )
	return;

    const bool fullmode = modefld_->getBoolValue();
    const bool aboveisoval = aboveisovaluefld_->getBoolValue();
    MultiID mid;
    mid.setUdf();
    if ( !fullmode && seedselfld_->commitInput() &&
	  seedselfld_->ctxtIOObj().ioobj_ )
	mid = seedselfld_->ctxtIOObj().ioobj_->key();

    if ( isosurfacedisplay_->getSurface() &&
	!isosurfacedisplay_->getSurface()->isEmpty() )
    {

	if ( mIsEqual(oldthreshhold, newthreshhold,
		      (oldthreshhold+newthreshhold)*5e-5) )
	{
	    if ( fullmode )
	    {
		if ( vd_->isFullMode(isosurfacedisplay_) == 1 )
    		    return;
	    }
	    else if ( !vd_->isFullMode(isosurfacedisplay_) )
	    {
		bool isseedabv = vd_->seedAboveIsovalue(isosurfacedisplay_)==1;
		if ( aboveisoval==isseedabv &&
		     mid==vd_->getSeedsID(isosurfacedisplay_) )
		    return;
	    }
	}
    }

    vd_->setFullMode( isosurfacedisplay_, fullmode );
    if ( !fullmode )
    {
	if ( mid.isUdf() )
	{
	    uiMSG().error(tr("Cannot find input seeds"));
	    return;
	}

	vd_->setSeedAboveIsovalue( isosurfacedisplay_, aboveisoval );
	if ( seedselfld_->ctxtIOObj().ioobj_ )
    	    vd_->setSeedsID( isosurfacedisplay_, mid );
    }

    updateIsoDisplay( newthreshhold );
}


void uiVisIsoSurfaceThresholdDlg::mousePressed( CallBacker* cb )
{
    mCBCapsuleUnpack(const Geom::PointF&,mousepos,cb);
    thresholdfld_->setValue( funcDisp().plot().mapToValue(mousepos).x_ );
    drawHistogram();
}


void uiVisIsoSurfaceThresholdDlg::modeChangeCB( CallBacker* )
{
    const bool fullmode = modefld_->getBoolValue();
    seedselfld_->display( !fullmode );
    aboveisovaluefld_->display( !fullmode );
}


void uiVisIsoSurfaceThresholdDlg::doubleClick( CallBacker* )
{
    updateIsoDisplay( thresholdfld_->getFValue() );
}


uiHistogramDisplayBase& uiVisIsoSurfaceThresholdDlg::funcDisp()
{
    return *statsdisplay_->funcDisp();
}


void uiVisIsoSurfaceThresholdDlg::updateIsoDisplay( float nv )
{
    uiTaskRunner taskrunner( this );
    vd_->setIsoValue( isosurfacedisplay_, nv, &taskrunner );
    drawHistogram();
}


void uiVisIsoSurfaceThresholdDlg::drawHistogram()
{
    funcDisp().setVerticalLine( initiallineidx_, initialvalue_ );
    funcDisp().setVerticalLine( thresholdlineidx_, thresholdfld_->getFValue() );
    funcDisp().setVerticalLine( isovallineidx_,
				vd_->isoValue(isosurfacedisplay_) );
}
