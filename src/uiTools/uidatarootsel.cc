/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uidatarootsel.h"

#include "uibutton.h"
#include "uilineedit.h"
#include "uimsg.h"
#include "uisetdatadir.h"
#include "uitoolbutton.h"

#include "nrbytes2string.h"
#include "oddirs.h"
#include "systeminfo.h"


uiDataRootSel::uiDataRootSel( uiParent* p )
    : uiGroup(p)
    , selectionChanged(this)
    , dataroot_(GetBaseDataDir())
{
    auto* datarootbut = new uiPushButton( this, tr("Survey Data Root"), false );
    datarootbut->setIcon( "database" );
    datarootbut->attach( leftBorder );
    mAttachCB(datarootbut->activated, uiDataRootSel::dataRootSelCB);

    datarootlbl_ = new uiLineEdit( this, "Data Root Label" );
    datarootlbl_->setHSzPol( uiObject::WideMax );
    datarootlbl_->setReadOnly();
    datarootlbl_->setBackgroundColor( backgroundColor() );
    datarootlbl_->attach( rightOf, datarootbut );

    auto* infobut = new uiToolButton( this, "info",
				      tr("Survey Data Root Information"),
				      mCB(this,uiDataRootSel,dataRootInfoCB) );
    infobut->attach( rightTo, datarootlbl_ );

    datarootlbl_->setText( dataroot_ );
}


uiDataRootSel::~uiDataRootSel()
{
    detachAllNotifiers();
}


extern "C" { mGlobal(Basic) void SetCurBaseDataDir(const char*); }

void uiDataRootSel::setDataRoot( const char* dataroot )
{
    if ( dataroot_ == dataroot )
	return;

    dataroot_.set( dataroot );
    SetCurBaseDataDir( dataroot_ );
    datarootlbl_->setText( dataroot_ );
    selectionChanged.trigger();
}


void uiDataRootSel::dataRootSelCB( CallBacker* )
{
    uiSetDataDir dlg( this );
    if ( dlg.go() != uiDialog::Accepted || dataroot_ == dlg.selectedDir() )
	return;

    setDataRoot( dlg.selectedDir() );
}


void uiDataRootSel::dataRootInfoCB( CallBacker* )
{
    const char* dataroot = dataroot_.buf();
    uiString msg;
    const BufferString fsnm = System::fileSystemName( dataroot );
    if ( !fsnm.isEmpty() )
    {
	uiString fsnmmsg = uiStrings::sName();
	fsnmmsg.addMoreInfo( fsnm.str() );
	msg.set( fsnmmsg );
    }

    const BufferString fstp = System::fileSystemType( dataroot );
    if ( !fstp.isEmpty() )
    {
	uiString fstpmsg = tr( "File system" );
	fstpmsg.addMoreInfo( fstp.str() );
	msg.appendPhrase( fstpmsg, uiString::SeparType::NoSep );
    }

    od_int64 avail, free, total;
    if ( System::getDiskSpace(dataroot,avail,free,total) &&
	total >= 0 && !mIsUdf(total) )
    {
	msg.addNewLine();
	const NrBytesToStringCreator conv( total );
	if ( avail>=0 && !mIsUdf(avail) )
	{
	    uiString availmsg = tr( "Available disk space" );
	    const BufferString availstr = conv.getString( avail, 2 );
	    availmsg.addMoreInfo( availstr.str() );
	    msg.appendPhrase( availmsg, uiString::SeparType::NoSep );
	}

	if ( free >= 0 && !mIsUdf(free) )
	{
	    uiString freemsg = tr( "Free disk space" );
	    const BufferString freestr = conv.getString( free, 2 );
	    freemsg.addMoreInfo( freestr.str() );
	    msg.appendPhrase( freemsg, uiString::SeparType::NoSep );
	}

	uiString totalmsg = tr( "Total disk space" );
	const BufferString totalstr = conv.getString( total, 2 );
	totalmsg.addMoreInfo( totalstr.str() );
	msg.appendPhrase( totalmsg, uiString::SeparType::NoSep );
    }

    if ( msg.isEmpty() )
	uiMSG().warning( tr( "No information available for '%1'" )
			    .arg( dataroot ) );
    else
	uiMSG().message( msg );
}
