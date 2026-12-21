/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiseiswvltgen.h"

#include "arrayndimpl.h"
#include "ctxtioobj.h"
#include "ioobj.h"
#include "iodir.h"
#include "iodirentry.h"
#include "survinfo.h"
#include "wavelet.h"
#include "waveletio.h"
#include "waveletattrib.h"

#include "uibutton.h"
#include "uicombobox.h"
#include "uigeninput.h"
#include "uiioobjsel.h"
#include "uimsg.h"
#include "uiseiswvltsel.h"
#include "uitoolbutton.h"
#include "uiwindowfuncseldlg.h"
#include "od_helpids.h"

static constexpr float cSampleEps = 1e-3f;


uiSeisWvltCreate::uiSeisWvltCreate( uiParent* p, uiDialog::Setup su )
	: uiDialog(p,su)
{
    setCtrlStyle( RunAndClose );
    wvltfld_ = new uiWaveletSel( this, false );
}


uiSeisWvltCreate::~uiSeisWvltCreate()
{
}


#define mErrRet(s) { uiMSG().error(s); return false; }

bool uiSeisWvltCreate::putWvlt( const Wavelet& wvlt )
{
    const IOObj* ioobj = wvltfld_->ioobj( true );
    if ( !ioobj )
	mErrRet( tr("Please enter a name for the new Wavelet") );

    if ( !wvlt.put(ioobj) )
	mErrRet( tr("Cannot write wavelet") )

    return true;
}


MultiID uiSeisWvltCreate::storeKey( bool noerr ) const
{
    return wvltfld_->key( noerr );
}


bool uiSeisWvltCreate::acceptOK( CallBacker* )
{
    wvltfld_->reset();
    const IOObj* outioobj = wvltfld_->ioobj();
    return outioobj;
}


static float getFreqScaler()
{
    return SI().zIsTime() ? 1.f : 1000.f;
    /*
       /ft are converted to /kft
       /m are converted to /km
   */
}

uiSeisWvltGen::uiSeisWvltGen( uiParent* p )
    : uiSeisWvltCreate(p,Setup(uiStrings::phrCreate(uiStrings::sWavelet()),
			       tr("Specify wavelet creation parameters"),
			       mODHelpKey(mSeisWvltManCrWvltHelpID)))
{
    isrickfld_ = new uiGenInput( this, tr("Wavelet type"),
				BoolInpSpec(true,tr("Ricker"),tr("Bandpass")) );

    const float sisr = SI().zStep();
    const float deffrq = sCast( float, mNINT32(getFreqScaler()*0.1f/sisr) );
    // 20% of nyquist frequency

    uiString txt = tr("%1 (%2)")
	.arg( SI().zIsTime() ? uiStrings::sFrequency()
			     : uiStrings::sWaveNumber() )
	.arg( SI().zIsTime() ? "Hz" : SI().depthsInFeet() ? "/kft" : "/km" );
    freqfld_ = new uiGenInput( this, txt, FloatInpSpec(deffrq),
			       FloatInpSpec(deffrq), FloatInpSpec(deffrq));
    freqfld_->addInput( FloatInpSpec(deffrq) );
    freqfld_->attach( alignedBelow, isrickfld_ );

    const float usrsr = sisr * SI().zDomain().userFactor();
    txt = tr("Sample interval %1").arg(SI().getUiZUnitString());
    srfld_ = new uiGenInput( this, txt, FloatInpSpec(usrsr) );
    srfld_->attach( alignedBelow, freqfld_ );

    peakamplfld_ = new uiGenInput(this, tr("Peak amplitude"), FloatInpSpec(1));
    peakamplfld_->attach( alignedBelow, srfld_ );

    wvltfld_->attach( alignedBelow, peakamplfld_ );
    mAttachCB(postFinalize(), uiSeisWvltGen::initUI);
}


uiSeisWvltGen::~uiSeisWvltGen()
{
    detachAllNotifiers();
}


void uiSeisWvltGen::initUI( CallBacker* )
{
    mAttachCB(isrickfld_->valueChanged, uiSeisWvltGen::typeChgCB);
    typeChgCB( nullptr );
}


void uiSeisWvltGen::typeChgCB( CallBacker* )
{
    const bool isrick = isrickfld_->getBoolValue();
    freqfld_->displayField( true, 0, 0);
    freqfld_->displayField( !isrick, 0, 1);
    freqfld_->displayField( !isrick, 0, 2);
    freqfld_->displayField( !isrick, 0, 3);
    const float sisr = SI().zStep();
    const float deffrq = sCast( float, mNINT32(getFreqScaler()*0.1f/sisr) );
    if ( isrick )
	freqfld_->setValue( deffrq, 0 );
    else
    {
	freqfld_->setValue( deffrq*0.25f, 0 );
	freqfld_->setValue( deffrq*0.5f, 1 );
	freqfld_->setValue( deffrq*2.0f, 2 );
	freqfld_->setValue( deffrq*4.0f, 3 );
    }
}


bool uiSeisWvltGen::acceptOK( CallBacker* cb )
{
    if ( !uiSeisWvltCreate::acceptOK(cb) )
	return false;

    const bool isrick = isrickfld_->getBoolValue();
    const int nrfreq = isrick ? 1 : 4;
    TypeSet<float> freq;
    bool isvalid = false;
    float last = 0.f;
    const float freqscalar = getFreqScaler();
    for ( int ifr=0; ifr<nrfreq; ifr++	)
    {
	freq += freqfld_->getFValue( ifr ) / freqscalar;
	isvalid = !mIsUdf(freq[ifr]) && freq[ifr]>0.f && freq[ifr]>last;
	last = freq[ifr];
    }

    float sr = srfld_->getFValue();
    const float peakampl = peakamplfld_->getFValue();

    if ( mIsUdf(sr) || sr <= 0 )
	mErrRet( tr("The sample interval is not valid") )
    else if ( peakampl == 0 )
	mErrRet( tr("The peak amplitude must be non-zero") )
    else if ( !isvalid )
    {
	if ( isrick )
	    mErrRet( tr("The frequency must be positive") )
	else
	    mErrRet( tr("The frequencies must be positive and increasing") )
    }

    sr /= SI().zDomain().userFactor();

    bool res;
    if ( isrickfld_->getBoolValue() )
    {
	if ( Wavelet::getNrOutSamples(sr, freq[0])>mMaxWaveletSamples )
	    mErrRet( Wavelet::sTooManyWaveletSamples() );

	Wavelet wvlt( true, freq[0], sr, peakampl );
	res = putWvlt( wvlt );
    }
    else if ( freq.size()==4 )
    {
	if ( Wavelet::getNrOutSamples(sr, freq[1], freq[2])>mMaxWaveletSamples )
	    mErrRet( Wavelet::sTooManyWaveletSamples() );

	Wavelet wvlt( freq, sr, peakampl );
	res = putWvlt( wvlt );
    }
    else
	mErrRet( tr("Invalid wavelet specification."))

    if ( !res )
	return res;

    const uiString msg = tr("Wavelet successfully created.\n\n"
			    "Do you want to create more Wavelets?");
    const bool ret =
	uiMSG().askGoOn( msg, uiStrings::sYes(),uiStrings::sNoCloseWindow() );

    return !ret;
}


static const char* centernms[] = { "Maximum amplitude", "Maximum energy", 0 };
uiSeisWvltMerge::uiSeisWvltMerge( uiParent* p, const char* curwvltnm )
    : uiSeisWvltCreate(p,Setup(tr("Stack Wavelets"),
			       mODHelpKey(mSeisWvltMergeHelpID)))
    , maxwvltsize_(0)
    , stackedwvlt_(nullptr)
    , curwvltnm_(curwvltnm)
{
    normalizefld_ = new uiCheckBox( this, tr("Normalize wavelets") );
    mAttachCB( normalizefld_->activated, uiSeisWvltMerge::reloadAll );

    centerfld_ = new uiCheckBox( this, tr("Center wavelets") );
    mAttachCB( centerfld_->activated, uiSeisWvltMerge::centerChged );
    mAttachCB( centerfld_->activated, uiSeisWvltMerge::reloadAll );
    centerfld_->attach( rightOf, normalizefld_ );

    centerchoicefld_ = new uiLabeledComboBox( this, centernms, tr("at") );
    mAttachCB( centerchoicefld_->box()->selectionChanged,
	       uiSeisWvltMerge::reloadAll );
    centerchoicefld_->box()->setHSzPol( uiObject::MedVar );
    centerchoicefld_->attach( rightOf, centerfld_ );
    centerchoicefld_->display( false );

    fillbut_ = new uiToolButton( this, "wavelet_fill", tr("Fill color"),
				 mCB(this,uiSeisWvltMerge,fillChged) );
    fillbut_->setToggleButton( true );

    reloadWvlts();
    constructDrawer( false );
    constructDrawer( true );
    reloadFunctions();

    wvltfld_->setLabelText( tr("Save stacked wavelet") );
    wvltfld_->setSensitive( false );
    fillbut_->attach( rightOf, wvltfld_ );

    for ( int idx=0; idx<wvltdrawer_.size(); idx++ )
    {
	wvltdrawer_[idx]->setAsCurrent( curwvltnm );
	wvltdrawer_[idx]->display( !idx );
	mAttachCB( wvltdrawer_[idx]->funclistselChged,
		   uiSeisWvltMerge::funcSelChg );
	normalizefld_->attach( alignedAbove, wvltdrawer_[idx] );
	wvltfld_->attach( ensureBelow, wvltdrawer_[idx] );
    }

    funcSelChg( nullptr );
}


uiSeisWvltMerge::~uiSeisWvltMerge()
{
    detachAllNotifiers();
    deepErase( wvltset_ );
    deepErase( wvltfuncset_ );
    stackedwvlt_ = nullptr;
}


void uiSeisWvltMerge::funcSelChg( CallBacker* cb )
{
    uiFuncSelDraw* wd = getCurrentDrawer();
    if ( !wd || (cb && cb != wd) )
	return;

    NotifyStopper nsf( wd->funclistselChged );
    const int selsz = wd->getNrSel();
    const int stackidx = wd->getListSize()-1;
    const bool stacksel = wd->isSelected( stackidx );
    if ( selsz==1 && stacksel )
	return;

    const int nrwvlts = stacksel ? selsz-1 : selsz;
    clearStackedWvlt( nullptr );
    wvltfld_->setSensitive( nrwvlts > 1 );
    if ( nrwvlts > 1 )
	makeStackedWvlt();

    fitTimeRange( *wd );
    wd->redraw();
    if ( nrwvlts <= 1 )
	return;

    TypeSet<int> selitems;
    wd->getSelectedItems( selitems );
    uiFuncSelDraw* od = wvltdrawer_[!normalizefld_->isChecked()];
    od->setSelectedItems( selitems ); // select same items in other drawer
}


void uiSeisWvltMerge::clearStackedWvlt( uiFuncSelDraw* )
{
    if ( !stackedwvlt_ )
	return;

    for ( int idx=0; idx<stackedwvlt_->size(); idx++ )
	stackedwvlt_->samples()[idx] = 0;
}


void uiSeisWvltMerge::makeStackedWvlt()
{
    uiFuncSelDraw* wd = getCurrentDrawer();
    if ( !wd )
	return;

    TypeSet<int> selitems;
    wd->getSelectedItems( selitems );
    int selsize = selitems.size();
    if ( selitems.last() == wvltset_.size()-1 )
	selsize--;

    for ( int selidx=0; selidx<selsize; selidx++ )
    {
	WvltMathFunction* func = wvltfuncset_[selitems[selidx]];
	for ( int idx=0; idx<maxwvltsize_; idx++ )
	{
	    const float xval = wvltsampling_.atIndex( idx );
	    const float val = func->getValue( xval );
	    stackedwvlt_->samples()[idx] += val/selsize;
	}
    }
}


void uiSeisWvltMerge::fitTimeRange( uiFuncSelDraw& wd )
{
    TypeSet<int> selitems;
    wd.getSelectedItems( selitems );
    const int stackidx = wvltset_.size()-1;
    Interval<float> timerg = Interval<float>::udf();
    for ( const int idx : selitems )
    {
	if ( idx == stackidx || !wvltset_.validIdx(idx) )
	    continue;

	const StepInterval<float> samppos = wvltset_[idx]->samplePositions();
	if ( timerg.isUdf() )
	    timerg = samppos;
	else
	    timerg.include( samppos );
    }

    if ( timerg.isUdf() )
	timerg = wvltsampling_;

    StepInterval<float> funcrg( timerg.start_, timerg.stop_,
				wvltsampling_.step_ );
    funcrg = funcrg.niceInterval( 5 );
    wd.setFunctionRange( funcrg );
    funcrg.scale( sCast(float,SI().zDomain().userFactor()) );
    wd.setAxisRange( funcrg );
}


void uiSeisWvltMerge::constructDrawer( bool isnormalized )
{
    float minhght=0;
    float maxhght=0;
    for ( int wvltidx=0; wvltidx<wvltset_.size(); wvltidx++ )
    {
	Wavelet* wvlt = new Wavelet( *wvltset_[wvltidx] );
	if ( isnormalized ) wvlt->normalize();

	const float minval = wvlt->getExtrValue(false);
	const float maxval = wvlt->getExtrValue(true);
	if ( minval < minhght ) minhght = minval;
	if ( maxval > maxhght ) maxhght = maxval;
	delete wvlt;
    }

    StepInterval<float> xaxrg( wvltsampling_ );
    const StepInterval<float> yaxrg( minhght, maxhght, (maxhght-minhght)/8);

    uiFunctionDrawer::Setup su; su.name_ = "Wavelet Stacking";
    xaxrg = xaxrg.niceInterval( 5 );
    su.funcrg_ = xaxrg;
    xaxrg.scale( float(SI().zDomain().userFactor()) );
    su.xaxrg_ = xaxrg;
    su.yaxrg_ = yaxrg.niceInterval( 5 );

    su.xaxcaption_ = tr("Time %1").arg(SI().getUiZUnitString());
    su.yaxcaption_ = tr("Amplitude");

    wvltdrawer_ += new uiFuncSelDraw( this, su );
}


uiFuncSelDraw* uiSeisWvltMerge::getCurrentDrawer()
{ return wvltdrawer_[normalizefld_->isChecked()]; }


void uiSeisWvltMerge::reloadWvlts()
{
    deepErase( wvltset_ );
    stackedwvlt_ = nullptr;
    namelist_.setEmpty();

    IOObjContext ctxt = mIOObjContext(Wavelet);
    const IODir iodir( ctxt.getSelKey() );
    const IODirEntryList del( iodir, ctxt );
    if ( del.size() < 2 )
    {
	uiMSG().error( tr("Not enough wavelets available") );
	return;
    }

    Interval<float> xrg;
    float minsampling = mUdf(float);
    for ( int delidx=0; delidx<del.size(); delidx++ )
    {
	const IOObj* ioobj = del[delidx]->ioobj_;
	if ( !ioobj )
	    continue;

	auto* wvlt = Wavelet::get( ioobj );
	if ( !wvlt )
	    continue;

	wvltset_ += wvlt;
	namelist_.add( ioobj->name() );

	xrg.include( wvlt->samplePositions() );
	if ( wvlt->sampleRate() < minsampling )
	    minsampling = wvlt->sampleRate();
    }

    wvltsampling_.set( xrg.start_, xrg.stop_, minsampling );
    maxwvltsize_ = wvltsampling_.nrSteps() + 1;

    for ( int idx=0; idx<wvltset_.size(); idx++ )
    {
	auto* wvlt = wvltset_[idx];

	if ( !mIsEqual(wvltsampling_.step_,wvlt->sampleRate(),mDefEps) )
	{
	    if ( Wavelet::getNrOutSamples(wvltsampling_.step_,
				wvlt->samplePositions())>mMaxWaveletSamples )
	    {
		uiMSG().error( Wavelet::sTooManyWaveletSamples() );
		return;
	    }

	    wvlt->reSample( wvltsampling_.step_ );
	}

	if ( normalizefld_->isChecked() )
	    wvlt->normalize();

	if ( centerfld_->isChecked() )
	{
	    if ( centerchoicefld_->box()->currentItem() )
		centerToMaxEnergyPos( *wvlt );
	    else
		centerToMaxAmplPos( *wvlt );
	}
    }

    const char* wvltname = "<Stacked Wavelet>";
    stackedwvlt_ = new Wavelet( wvltname );
    wvltset_ += stackedwvlt_;
    namelist_.add( wvltname );
    stackedwvlt_->reSize( maxwvltsize_ );
    stackedwvlt_->setSampleRate( wvltsampling_.step_ );
    stackedwvlt_->setCenterSample( wvltsampling_.nearestIndex(0.f) );
    for ( int idx=0; idx<maxwvltsize_; idx++ )
	stackedwvlt_->samples()[idx] = 0;
}


void uiSeisWvltMerge::reloadFunctions()
{
    uiFuncSelDraw* wd = getCurrentDrawer();
    TypeSet<int> selitms;
    wd->getSelectedItems( selitms );

    for ( int widx=0; widx<wvltdrawer_.size(); widx++ )
    {
	for ( int idx=wvltdrawer_[widx]->getListSize()-1; idx>=0; idx-- )
	    wvltdrawer_[widx]->removeItem( idx );
    }

    deepErase( wvltfuncset_ );
    for ( int widx=0; widx<wvltdrawer_.size(); widx++ )
    {
	for ( int idx=0; idx<wvltset_.size(); idx++ )
	{
	    wvltfuncset_ += new WvltMathFunction( wvltset_[idx] );
	    wvltdrawer_[widx]->addFunction( namelist_[idx]->buf(),
					    wvltfuncset_[idx] );
	}

	wvltdrawer_[widx]->setHighlighted( wvltset_.size()-1, true );
	wvltdrawer_[widx]->setSelectedItems( selitms );
	const int firstsel = selitms.isEmpty() ? 0 : selitms.first();
	wvltdrawer_[widx]->setAsCurrent( namelist_.get(firstsel).buf() );
    }
}


void uiSeisWvltMerge::fillChged( CallBacker* )
{
    for ( auto* drawer : wvltdrawer_ )
	drawer->setFillAll( fillbut_->isOn() );

    getCurrentDrawer()->redraw();
}


void uiSeisWvltMerge::restoreSelection( const BufferStringSet& selnms )
{
    TypeSet<int> selitms;
    for ( const auto* nm : selnms )
    {
	const int idx = namelist_.indexOf( nm->buf() );
	if ( idx >= 0 )
	    selitms += idx;
    }

    for ( auto* drawer : wvltdrawer_ )
    {
	drawer->setSelectedItems( selitms );
	if ( !selitms.isEmpty() )
	    drawer->setAsCurrent( namelist_.get(selitms.first()).buf() );
    }
}


void uiSeisWvltMerge::reloadAll( CallBacker* )
{
    NotifyStopper nsf0( wvltdrawer_[0]->funclistselChged );
    NotifyStopper nsf1( wvltdrawer_[1]->funclistselChged );

    TypeSet<int> selitms;
    getCurrentDrawer()->getSelectedItems( selitms );
    BufferStringSet selnms;
    for ( const int idx : selitms )
	selnms.add( namelist_.get(idx) );

    reloadWvlts();
    reloadFunctions();
    restoreSelection( selnms );

    funcSelChg( nullptr );
    wvltdrawer_[0]->display( !normalizefld_->isChecked() );
    wvltdrawer_[1]->display( normalizefld_->isChecked() );
}


void uiSeisWvltMerge::centerToMaxEnergyPos( Wavelet& wvlt )
{
    WaveletAttrib wvltattr( wvlt );
    Array1DImpl<float> hilb ( wvlt.size() );
    wvltattr.getHilbert( hilb );

    float max = 0;
    int centeridx = 0;
    for ( int idx=0; idx<wvlt.size(); idx++ )
    {
	float val = fabs( hilb.get(idx) );
	if ( max < val )
	{
	    max = val;
	    centeridx = idx;
	}
    }
    wvlt.setCenterSample( centeridx );
}


void uiSeisWvltMerge::centerToMaxAmplPos( Wavelet& wvlt )
{
    int centeridx = 0;
    float extrval = wvlt.getExtrValue( true );
    const float minval = wvlt.getExtrValue( false );
    if ( fabs(minval) > fabs(extrval) )
	extrval = minval;

    for ( int idx=0; idx<wvlt.size(); idx++ )
    {
	if ( mIsEqual(wvlt.samples()[idx],extrval,mDefEps) )
	{
	    centeridx = idx;
	    break;
	}
    }
    wvlt.setCenterSample( centeridx );
}


void uiSeisWvltMerge::centerChged( CallBacker* )
{
    centerchoicefld_->display( centerfld_->isChecked() );
}


bool uiSeisWvltMerge::acceptOK( CallBacker* cb )
{
    if ( !uiSeisWvltCreate::acceptOK(cb) )
	return false;

    if ( !stackedwvlt_ )
	mErrRet( tr("There is no stacked wavelet to be saved") );

// Get samplerate of selected items only and resample stackedwavelet accordingly
    uiFuncSelDraw* wd = getCurrentDrawer();
    TypeSet<int> selitms;
    wd->getSelectedItems( selitms );
    float sr = mUdf(float);
    for ( int idx=0; idx<selitms.size(); idx++ )
    {
	const int itm = selitms[idx];
	PtrMan<IOObj> wvltioobj = Wavelet::getIOObj( namelist_.get(itm) );
	PtrMan<Wavelet> wvlt = Wavelet::get( wvltioobj.ptr() );
	if ( !wvlt )
	    continue;

	if ( wvlt->sampleRate() < sr )
	    sr = wvlt->sampleRate();
    }
    Wavelet wvlt( *stackedwvlt_ );
    if ( sr != wvlt.sampleRate() )
    {
	if ( Wavelet::getNrOutSamples(sr,
				wvlt.samplePositions())>mMaxWaveletSamples )
	{
	    uiMSG().error( Wavelet::sTooManyWaveletSamples() );
	    return false;
	}

	    wvlt.reSample( sr );
    }

    if ( !putWvlt(wvlt) )
	return false;

    const uiString msg = tr("Wavelets successfully merged.\n\n"
			    "Do you want to merge more Wavelets?");
    const bool ret =
	uiMSG().askGoOn( msg, uiStrings::sYes(), uiStrings::sNoCloseWindow() );

    return !ret;
}


uiSeisWvltMerge::WvltMathFunction::WvltMathFunction( const Wavelet* wvlt )
    : samples_(wvlt->samples())
    , samppos_(wvlt->samplePositions())
    , size_(wvlt->size())
{}


uiSeisWvltMerge::WvltMathFunction::~WvltMathFunction()
{}


float uiSeisWvltMerge::WvltMathFunction::getValue( float t ) const
{
    const float x = ( t - samppos_.start_ ) / samppos_.step_;
    if ( x < -cSampleEps || x > size_-1+cSampleEps )
	return 0;

    const int x1 = sCast(int,x);
    if ( x1 == size_-1 )
	return samples_[x1];

    const float val1 = samples_[x1];
    const int x2 = x1+1 ;
    const float val2 = samples_[x2];
    const float factor = ( x-x1 )/( x2-x1 );

    if ( x1==0 || x2 == size_-1 )
	return Interpolate::linearReg1D( val1, val2, factor );
    else
    {
	float val0 = samples_[x1-1];
	float val3 = samples_[x2+1];
	Interpolate::PolyReg1D<float> pr;
	pr.set( val0, val1, val2, val3 );
	return pr.apply( factor );
    }
}
