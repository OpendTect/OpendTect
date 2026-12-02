/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiwellfiltergrp.h"

#include "welldatafilter.h"

#include "ioman.h"
#include "uiioobjselgrp.h"
#include "uistringtableviewgrp.h"
#include "uitableview.h"
#include "uilabel.h"
#include "hiddenparam.h"

static HiddenParam<uiWellFilterGrp,uiIOObjSelGrp*> hp_wellsel_( nullptr );
static HiddenParam<uiWellFilterGrp,uiLabel*> hp_welllbl_( nullptr );

static uiIOObjSelGrp* wellSel( const uiWellFilterGrp* grp )
{
    return hp_wellsel_.getParam( const_cast<uiWellFilterGrp*>(grp) );
}
#include "uilistbox.h"
#include "uilistboxfilter.h"
#include "uimsg.h"
#include "uimnemonicsel.h"
#include "uiseparator.h"
#include "uistatusbar.h"
#include "uitoolbutton.h"
#include "wellman.h"
#include "wellman.h"
#include "welltransl.h"

static const int cSelWellsEntireSet		= 0;
static const int cSelCommonLogsMrkrsFromWells	= 0;

uiWellFilterGrp::uiWellFilterGrp( uiParent* p, OD::Orientation orient )
    : uiGroup(p)
    , orient_(orient)
    , markerSelectionChg(this)
{
    CallBack cb = mCB(this,uiWellFilterGrp,selButPush);
    maingrp_ = new uiGroup( this, "Main group" );
    const bool hor = orient_ == OD::Horizontal;
    const IOObjContext ctxt = mIOObjContext( Well );
    uiIOObjSelGrp::Setup suw( OD::ChooseZeroOrMore );
    suw.withinserters(false);
    uiIOObjSelGrp* welllistselgrp = new uiIOObjSelGrp( maingrp_, ctxt, suw );
    welllistselgrp->displayManipGroup( false, true );
    hp_wellsel_.setParam( this, welllistselgrp );
    welllist_ = nullptr;
    welllistselgrp->chooseAll();
    auto* wellsellbl = new uiLabel( welllistselgrp->getTopGroup(),
				    uiStrings::sSelection() );
    if ( welllistselgrp->getTableField() )
	wellsellbl->attach( centeredBelow, welllistselgrp->getTableGroup() );

    hp_welllbl_.setParam( this, wellsellbl );
    fromwellbut_ = new uiToolButton( maingrp_,
		 hor ? uiToolButton::RightArrow : uiToolButton::DownArrow,
		tr("Show logs/markers present selected wells"), cb );
    fromwellbut_->attach(hor ? centeredBelow : centeredRightOf, welllistselgrp);

    logormnslist_ = new uiListBox( maingrp_, "logs", OD::ChooseZeroOrMore );
    logormnsfilter_ = new uiListBoxFilter( *logormnslist_ );
    logormnslist_->setHSzPol( uiObject::Wide );
    logormnslist_->attach( hor ? rightOf : alignedBelow, welllistselgrp );
    logormnslist_->addLabel( uiStrings::sSelection(), uiListBox::BelowMid );
    fromlogormnsbut_ = new uiToolButton( maingrp_,
		hor ? uiToolButton::LeftArrow : uiToolButton::UpArrow,
		tr("Show wells which have selected logs/mnemonics"), cb );
    fromlogormnsbut_->attach( hor ? centeredBelow : centeredRightOf,
			      logormnslist_ );

    markerlist_ = new uiListBox( maingrp_, "markers", OD::ChooseZeroOrMore );
    markerfilter_ = new uiListBoxFilter( *markerlist_ );
    markerlist_->attach( hor ? rightOf : alignedBelow, logormnslist_ );
    markerlist_->setHSzPol( uiObject::Wide );
    markerlist_->addLabel( uiStrings::sSelection(), uiListBox::BelowMid );
    frommarkerbut_ = new uiToolButton( maingrp_,
		hor ? uiToolButton::LeftArrow : uiToolButton::UpArrow,
		tr("Show wells which have selected markers"), cb );
    frommarkerbut_->attach( hor ? centeredBelow : centeredRightOf,
			    markerlist_ );
    if ( hor )
    {
	uiSeparator* sep = new uiSeparator( this );
	sep->attach( centeredBelow, maingrp_ );

	optionsgrp_ = new uiGroup( this, "Selection options goup" );

	auto* fromwelllbl = new uiLabel( optionsgrp_,
			  tr("Arrow selection from Wells returns: ") );
	uiStringSet fromwellstrs( tr("Logs/Markers in ALL selected wells"),
			  tr("Logs/Markers in AT LEAST ONE selected wells") );
	wellseloptionscb_ = new uiComboBox( optionsgrp_,
			  fromwellstrs, "Well selection options" );
	wellseloptionscb_->setHSzPol( uiObject::Wide );
	optionsgrp_->attach( ensureBelow, sep );
	wellseloptionscb_->attach( rightOf, fromwelllbl );

	auto* fromlogslbl = new uiLabel( optionsgrp_,
			  tr("Arrow selection from Logs / Markers returns: ") );
	uiStringSet towellstrs( tr("Wells with ALL selected objects"),
			  tr("Wells with at least one selected object") );
	seloptionscb_ = new uiComboBox( optionsgrp_,
			  towellstrs, "Log/Marker selection options" );
	seloptionscb_->setHSzPol( uiObject::Wide );
	seloptionscb_->attach( rightOf, fromlogslbl );
	seloptionscb_->attach( alignedBelow, wellseloptionscb_ );
    }

    mAttachCB( welllistselgrp->selectionChanged, uiWellFilterGrp::selChgCB );
    mAttachCB( logormnslist_->selectionChanged, uiWellFilterGrp::selChgCB );
    mAttachCB( markerlist_->selectionChanged, uiWellFilterGrp::selChgCB );
    mAttachCB( markerlist_->selectionChanged, uiWellFilterGrp::markerSelChgCB );
    mAttachCB( postFinalize(), uiWellFilterGrp::initGrp );
}


uiWellFilterGrp::uiWellFilterGrp( uiParent* p, const ObjectSet<Well::Data>& wds,
				  const BufferStringSet& lognms,
				  const BufferStringSet& markernms,
				  OD::Orientation orient )
    : uiWellFilterGrp(p, orient)
{
    setFilterItems( wds, lognms, markernms );
}


uiWellFilterGrp::uiWellFilterGrp( uiParent* p, const ObjectSet<Well::Data>& wds,
				  const MnemonicSelection& mns,
				  const BufferStringSet& markernms,
				  OD::Orientation orient )
    : uiWellFilterGrp(p, orient)
{
    setFilterItems( wds, mns, markernms );
}


uiWellFilterGrp::~uiWellFilterGrp()
{
    detachAllNotifiers();
    hp_wellsel_.removeParam( this );
    hp_welllbl_.removeParam( this );
}


void uiWellFilterGrp::initGrp( CallBacker* )
{
    fillListBoxes();
    initdesc_.logmode_ ? setSelection( initdesc_.selwellnms_,
				       initdesc_.sellognms_,
				       initdesc_.selmrkrnms_ )
		       : setSelection( initdesc_.selwellnms_, initdesc_.selmns_,
				       initdesc_.selmrkrnms_ );
    if ( markerlist_->isEmpty() )
	frommarkerbut_->setSensitive( false );
}


void uiWellFilterGrp::setFilterItems( const ObjectSet<Well::Data>& wds,
				      const BufferStringSet& lognms,
				      const BufferStringSet& markernms )
{
    initdesc_.wds_ = &wds;
    initdesc_.logmode_ = true;
    initdesc_.mns_.setEmpty();
    BufferStringSet sortedlognms = lognms;
    sortedlognms.sort();
    initdesc_.lognms_ = sortedlognms;
    initdesc_.markernms_ = markernms;
}


void uiWellFilterGrp::setFilterItems( const ObjectSet<Well::Data>& wds,
				      const MnemonicSelection& mns,
				      const BufferStringSet& markernms )
{
    initdesc_.wds_ = &wds;
    initdesc_.mns_ = mns;
    initdesc_.logmode_ = false;
    initdesc_.markernms_ = markernms;
}


void uiWellFilterGrp::fillListBoxes()
{
    if ( initdesc_.logmode_ )
    {
	logormnsfilter_->setItems( initdesc_.lognms_ );
	logormnslist_->chooseAll();
    }
    else if ( !initdesc_.mns_.isEmpty() )
    {
	BufferStringSet mnemnms;
	for ( const auto* mn : initdesc_.mns_ )
	    mnemnms.addIfNew( mn->name() );

	logormnsfilter_->setItems( mnemnms );
	logormnslist_->chooseAll();
    }

    markerfilter_->setItems( initdesc_.markernms_ );
    markerlist_->chooseAll();
    setMaxLinesForLists();
}


void uiWellFilterGrp::setLogMode( bool yn )
{
    if ( initdesc_.logmode_ == yn )
	return;

    if ( yn )
    {
	BufferStringSet lognms;
	Well::Man::getAllLogNames( lognms, true );
	setFilterItems( *initdesc_.wds_, lognms, initdesc_.markernms_ );
    }
    else
    {
	MnemonicSelection mns;
	Well::Man::getAllMnemonics( mns, true );
	setFilterItems( *initdesc_.wds_, mns, initdesc_.markernms_ );
    }
}


void uiWellFilterGrp::setMaxLinesForLists()
{
    if ( orient_==OD::Vertical )
	return;

    int maxsz = mMAX( wellSel(this)->size(),
		      mMAX(logormnslist_->size(),markerlist_->size()) );
    if ( maxsz > 25 )
	maxsz = 25;

    if ( wellSel(this)->getTableField() )
	wellSel(this)->getTableField()->setPrefHeightInChar( maxsz );
    logormnslist_->setNrLines( maxsz );
    markerlist_->setNrLines( maxsz );
}


void uiWellFilterGrp::setSelected( const DBKeySet& wellids,
				   const BufferStringSet& lognms,
				   const BufferStringSet& mrkrnms )
{
    BufferStringSet wellnms;
    for ( const auto* wellid : wellids )
	wellnms.add( IOM().objectName(*wellid) );

    setSelected( wellnms, lognms, mrkrnms );
}


void uiWellFilterGrp::setSelected( const BufferStringSet& wellnms,
				   const BufferStringSet& lognms,
				   const BufferStringSet& mrkrnms )
{
    if ( !finalized() )
    {
	fillInitSelection( wellnms, lognms, mrkrnms );
	return;
    }

    setSelection( wellnms, lognms, mrkrnms );
}


void uiWellFilterGrp::setSelected( const BufferStringSet& wellnms,
				   const MnemonicSelection& mns,
				   const BufferStringSet& mrkrnms )
{
    if ( !finalized() )
    {
	fillInitSelection( wellnms, mns, mrkrnms );
	return;
    }

    setSelection( wellnms, mns, mrkrnms );
}


void uiWellFilterGrp::setSelected( const DBKeySet& wellids,
				   const MnemonicSelection& mns,
				   const BufferStringSet& mrkrnms )
{
    BufferStringSet wellnms;
    for ( const auto* wellid : wellids )
	wellnms.add( IOM().objectName(*wellid) );

    setSelected( wellnms, mns, mrkrnms );
}


void uiWellFilterGrp::setSelection( const BufferStringSet& wellnms,
				    const BufferStringSet& lognms,
				    const BufferStringSet& mrkrnms )
{
    wellSel(this)->setChosen( wellnms );
    if ( initdesc_.logmode_ )
	logormnslist_->setChosen( lognms );

    markerlist_->setChosen( mrkrnms );
    selChgCB( nullptr );
}


void uiWellFilterGrp::setSelection( const BufferStringSet& wellnms,
				    const MnemonicSelection& mns,
				    const BufferStringSet& mrkrnms )
{
    wellSel(this)->setChosen( wellnms );
    BufferStringSet mnemnms;
    for ( const auto* mn : mns )
	mnemnms.addIfNew( mn->name() );

    if ( !initdesc_.logmode_ )
	logormnslist_->setChosen( mnemnms );

    markerlist_->setChosen( mrkrnms );
    selChgCB( nullptr );
}


void uiWellFilterGrp::setMnemonicsSensitive( const MnemonicSelection& sensmns )
{
    if ( initdesc_.logmode_ )
	return;

    for ( int idx=0; idx<logormnslist_->size(); idx++ )
    {
	const Mnemonic* mn = MNC().getByName( logormnslist_->textOfItem(idx),
					      false);
	const bool setsensitive = sensmns.isPresent( mn );
	logormnslist_->setItemSelectable( idx, setsensitive );
	logormnslist_->setChoosable( idx, setsensitive );
    }
}


void uiWellFilterGrp::getSelected( DBKeySet& wellids,
				   BufferStringSet& lognms,
				   BufferStringSet& mrkrnms ) const
{
    BufferStringSet wellnms;
    getSelected( wellnms, lognms, mrkrnms );
    wellids.setEmpty();
    for ( const auto* wellnm : wellnms )
    {
	const IOObj* ioobj = Well::findIOObj( *wellnm, nullptr );
	if ( !ioobj )
	    continue;
	wellids += ioobj->key();
    }
}


void uiWellFilterGrp::getSelected( BufferStringSet& wellnms,
				   BufferStringSet& lognms,
				   BufferStringSet& mrkrnms ) const
{
    wellSel(this)->getChosen( wellnms );
    if ( initdesc_.logmode_ )
	logormnslist_->getChosen( lognms );
    else
	lognms.setEmpty();

    markerlist_->getChosen( mrkrnms );
}


void uiWellFilterGrp::getSelected( BufferStringSet& wellnms,
				   MnemonicSelection& mns,
				   BufferStringSet& mrkrnms ) const
{
    wellSel(this)->getChosen( wellnms );
    mns.setEmpty();
    if ( !initdesc_.logmode_ )
    {
	BufferStringSet selmnnms;
	logormnslist_->getChosen( selmnnms );
	for ( const auto* mnnm : selmnnms )
	    mns.addIfNew( initdesc_.mns_.getByName(*mnnm) );
    }

    markerlist_->getChosen( mrkrnms );
}


void uiWellFilterGrp::getSelected( DBKeySet& wellids,
				   MnemonicSelection& mns,
				   BufferStringSet& mrkrnms ) const
{
    BufferStringSet wellnms;
    getSelected( wellnms, mns, mrkrnms );
    wellids.setEmpty();
    for ( const auto* wellnm : wellnms )
    {
	const IOObj* ioobj = Well::findIOObj( *wellnm, nullptr );
	if ( !ioobj )
	    continue;
	wellids += ioobj->key();
    }
}


BufferStringSet uiWellFilterGrp::getSelectedMarkers() const
{
    BufferStringSet mrkrnms;
    markerlist_->getChosen( mrkrnms );
    return mrkrnms;
}


void uiWellFilterGrp::noLogFilterCB( CallBacker* )
{
    BufferStringSet wellstohide;
    TypeSet<int> idxstohide;
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    wdf.getWellsWithNoLogs( wellstohide );
    for ( const auto* wellnm : wellstohide )
	idxstohide += wellSel(this)->indexOf( *wellnm );

    for ( const auto& idx : idxstohide )
	wellSel(this)->setChosen( idx, false );
}


void uiWellFilterGrp::mnemFilterCB( CallBacker* )
{
    MnemonicSelection mns;
    BufferStringSet suitablelogs;
    uiMultiMnemonicsSel dlg( this, mns );
    if ( !dlg.go() )
	return;

    Well::WellDataFilter wdf( *initdesc_.wds_ );
    wdf.getLogsForMnems( mns, suitablelogs );
    logormnslist_->setChosen( suitablelogs );
}


void uiWellFilterGrp::wellTypeFilter( OD::WellType wt )
{
    BufferStringSet wellnms;
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    wdf.getWellsOfType( wt, wellnms );
    wellSel(this)->setChosen( wellnms );
}


void uiWellFilterGrp::markerZoneFilter( const BufferString& topnm,
					const BufferString& botnm )
{
    BufferStringSet wellnms, lognms, markernms;
    MnemonicSelection mns;
    markernms.add( topnm ).add( botnm );
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    wdf.getWellsFromMarkers( markernms, wellnms );
    if ( initdesc_.logmode_ )
    {
	wdf.getLogsInMarkerZone( wellnms, topnm, botnm, lognms );
	wellSel(this)->setChosen( wellnms );
	logormnslist_->setChosen( lognms );
    }
    else
    {
	BufferStringSet mnnms;
	wdf.getMnemsInMarkerZone( wellnms, topnm, botnm, mns );
	wellSel(this)->setChosen( wellnms );
	for ( const auto* mn : mns )
	    mnnms.add( mn->name() );

	logormnslist_->setChosen( mnnms );
    }
}


void uiWellFilterGrp::depthRangeFilter( const Interval<float> depthrg )
{
    BufferStringSet wellnms, lognms;
    MnemonicSelection mns;
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    if ( initdesc_.logmode_ )
    {
	wdf.getLogsInDepthInterval( depthrg, wellnms, lognms );
	wellSel(this)->setChosen( wellnms );
	logormnslist_->setChosen( lognms );
    }
    else
    {
	BufferStringSet mnnms;
	wdf.getMnemsInDepthInterval( depthrg, wellnms, mns );
	wellSel(this)->setChosen( wellnms );
	for ( const auto* mn : mns )
	    mnnms.add( mn->name() );

	logormnslist_->setChosen( mnnms );
    }
}


void uiWellFilterGrp::logValRangeFilter( const MnemonicSelection& mns,
				 const TypeSet<Interval<float>>& logvalrg )
{
    BufferStringSet wellnms, lognms;
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    wdf.getLogsInValRange( mns, logvalrg, wellnms, lognms );
    wellSel(this)->setChosen( wellnms );
    logormnslist_->setChosen( lognms );
}


void uiWellFilterGrp::positionFilterXY( bool inside,
					const Interval<double>& xrg,
					const Interval<double>& yrg )
{
    if ( !initdesc_.wds_ )
	return;

    BufferStringSet wellnms;
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    wdf.getWellsInCoordRange( xrg, yrg, inside, wellnms );
    wellSel(this)->setChosen( wellnms );
}


void uiWellFilterGrp::positionFilterInlCrl( bool inside,
					    const Interval<int>& inlrg,
					    const Interval<int>& crlrg )
{
    if ( !initdesc_.wds_ )
	return;

    BufferStringSet wellnms;
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    wdf.getWellsInInlCrlRange( inlrg, crlrg, inside, wellnms );
    wellSel(this)->setChosen( wellnms );
}


void uiWellFilterGrp::selChgCB( CallBacker* )
{
    const int selwells = wellSel(this)->nrChosen();
    const int totalwells = wellSel(this)->size();
    hp_welllbl_.getParam( this )->setText(
	    tr("Selected Wells %1/%2").arg(selwells).arg(totalwells) );

    const char* logormn = initdesc_.logmode_ ? "Logs" : "Mnemonics";
    const int sellogsormns = logormnslist_->nrChosen();
    const int totallogsormns =	logormnslist_->size();
    logormnslist_->setLabelText( tr("Selected %1 %2/%3").arg(logormn)
						    .arg(sellogsormns)
						    .arg(totallogsormns), 0 );

    const int selmarkers = markerlist_->nrChosen();
    const int totalmarkers = markerlist_->size();
    markerlist_->setLabelText( tr("Selected Markers %1/%2").arg(selmarkers)
						     .arg(totalmarkers), 0 );
}


void uiWellFilterGrp::markerSelChgCB( CallBacker* )
{
    markerSelectionChg.trigger();
}


void uiWellFilterGrp::selButPush( CallBacker* cb )
{
    mDynamicCastGet(uiToolButton*,but,cb)
    BufferStringSet wellnames, lognames, markernames;
    MnemonicSelection mns;
    Well::WellDataFilter wdf( *initdesc_.wds_ );
    const bool fromwellgetcommon = wellseloptionscb_
	    ? wellseloptionscb_->currentItem() == cSelCommonLogsMrkrsFromWells
	    : true;
    const bool basedonentireset = seloptionscb_
	    ? seloptionscb_->currentItem() == cSelWellsEntireSet : true ;
    if ( but == fromwellbut_ )
    {
	wellSel(this)->getChosen( wellnames );
	wdf.getMarkersLogsMnemsFromWells( wellnames, lognames, mns,
					  markernames, fromwellgetcommon );
	if ( initdesc_.logmode_ )
	    logormnslist_->setChosen( lognames );
	else
	{
	    BufferStringSet mnnms;
	    for ( const auto* mn : mns )
		mnnms.add( mn->name() );

	    logormnslist_->setChosen( mnnms );
	}

	markerlist_->setChosen( markernames );
    }
    else if ( but == fromlogormnsbut_ )
    {
	if ( initdesc_.logmode_ )
	{
	    logormnslist_->getChosen( lognames );
	    wdf.getWellsFromLogs( lognames, wellnames, basedonentireset );
	}
	else
	{
	    BufferStringSet mnnms;
	    logormnslist_->getChosen( mnnms );
	    for ( const auto* mnnm : mnnms )
		mns.addIfNew( initdesc_.mns_.getByName(*mnnm) );

	    wdf.getWellsFromMnems( mns, wellnames, basedonentireset );
	}

	wellSel(this)->setChosen( wellnames );
    }
    else if ( but == frommarkerbut_ )
    {
	markerlist_->getChosen( markernames );
	wdf.getWellsFromMarkers( markernames, wellnames, basedonentireset );
	wellSel(this)->setChosen( wellnames );
    }
}


void uiWellFilterGrp::fillInitSelection( const BufferStringSet& wellnms,
					 const BufferStringSet& lognms,
					 const BufferStringSet& mrkrnms )
{
    initdesc_.selwellnms_ = wellnms;
    initdesc_.sellognms_ = lognms;
    initdesc_.selmrkrnms_ = mrkrnms;
}


void uiWellFilterGrp::fillInitSelection( const BufferStringSet& wellnms,
					 const MnemonicSelection& mns,
					 const BufferStringSet& mrkrnms )
{
    initdesc_.selwellnms_ = wellnms;
    initdesc_.selmns_ = mns;
    initdesc_.selmrkrnms_ = mrkrnms;
}
