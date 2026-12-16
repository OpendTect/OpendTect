/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uimenu.h"

#include "uiaction.h"
#include "uibody.h"
#include "uiicon.h"
#include "uimain.h"
#include "uiobjbody.h"

#include "draw.h"
#include "menuhandler.h"
#include "texttranslator.h"
#include "uistring.h"

#include "q_uiimpl.h"

#include <QApplication>
#include <QCursor>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QProxyStyle>
#include <QStyleOption>

mUseQtnamespace

// ------------------------------------------------------------------------

/*! Custom painting for menu separators that opted in via
    uiAction::setSeparatorAlignment (Center / Right). */
class ODMenuStyle : public QProxyStyle
{
public:
ODMenuStyle( const QString& key )
    : QProxyStyle(key)
{}


void drawControl( ControlElement element, const QStyleOption* opt,
		  QPainter* p, const QWidget* w ) const override
{
    if ( element == CE_MenuItem )
    {
	const auto* mi = qstyleoption_cast<const QStyleOptionMenuItem*>( opt );
	Alignment::HPos hpos;
	if ( mi && separatorAlignment( *mi, w, hpos )
	     && hpos != Alignment::Left )
	{
	    drawLabeledSeparator( *mi, p, hpos );
	    return;
	}
    }

    QProxyStyle::drawControl( element, opt, p, w );
}


QSize sizeFromContents( ContentsType type, const QStyleOption* opt,
			const QSize& csz, const QWidget* w ) const override
{
    QSize sz = QProxyStyle::sizeFromContents( type, opt, csz, w );
    if ( type != CT_MenuItem )
	return sz;

    const auto* mi = qstyleoption_cast<const QStyleOptionMenuItem*>( opt );
    Alignment::HPos hpos;
    if ( mi && separatorAlignment( *mi, w, hpos )
	 && hpos != Alignment::Left )
    {
	const int minh = mi->fontMetrics.height() + 6;
	if ( sz.height() < minh )
	    sz.setHeight( minh );
    }

    return sz;
}

private:

static bool separatorAlignment( const QStyleOptionMenuItem& mi,
				const QWidget* w, Alignment::HPos& hpos )
{
    if ( mi.menuItemType != QStyleOptionMenuItem::Separator
	 || mi.text.isEmpty() )
	return false;

    const auto* menu = qobject_cast<const QMenu*>( w );
    if ( !menu )
	return false;

    for ( QAction* act : menu->actions() )
    {
	if ( !act->isSeparator() || act->text() != mi.text )
	    continue;

	const QVariant val = act->property( "odSepAlign" );
	if ( !val.isValid() )
	    return false;

	hpos = sCast(Alignment::HPos,val.toInt());
	return true;
    }

    return false;
}


void drawLabeledSeparator( const QStyleOptionMenuItem& mi, QPainter* p,
			   Alignment::HPos hpos ) const
{
    const int margin = 8;
    const int gap = 6;
    const QRect r = mi.rect.adjusted( margin, 0, -margin, 0 );
    p->save();
    p->setFont( mi.font );
    const QFontMetrics fm( p->font() );
    const int textw = fm.horizontalAdvance( mi.text );

    int textx = r.left();
    if ( hpos == Alignment::HCenter )
	textx = r.left() + (r.width() - textw) / 2;
    else if ( hpos == Alignment::Right )
	textx = r.right() - textw;

    const QRect textrect( textx, r.top(), textw, r.height() );
    proxy()->drawItemText( p, textrect, Qt::AlignCenter, mi.palette,
			   mi.state & QStyle::State_Enabled, mi.text,
			   QPalette::Text );

    p->setPen( QPen(mi.palette.color(QPalette::Mid)) );
    const qreal y = r.center().y() + 0.5;
    if ( hpos == Alignment::HCenter )
    {
	if ( textx - gap > r.left() )
	    p->drawLine( QPointF(r.left(), y), QPointF(textx - gap, y) );
	if ( textx + textw + gap < r.right() )
	    p->drawLine( QPointF(textx + textw + gap, y),
			 QPointF(r.right(), y) );
    }
    else if ( hpos == Alignment::Right )
    {
	if ( textx - gap > r.left() )
	    p->drawLine( QPointF(r.left(), y), QPointF(textx - gap, y) );
    }

    p->restore();
}

};


uiMenuBar::uiMenuBar( uiParent* parnt, const char* nm )
    : uiBaseObject( nm )
    , qmenubar_( new mQtclass(QMenuBar)(parnt->body()->qwidget()) )
{
    qmenubar_->setObjectName( nm );
}


uiMenuBar::uiMenuBar( uiParent* parnt, const char* nm,
		      mQtclass(QMenuBar)* qThing )
    : uiBaseObject( nm )
    , qmenubar_( qThing )
{
}


uiMenuBar::~uiMenuBar()
{
    removeAllActions();
}


void uiMenuBar::setSensitive( bool yn )
{
    qmenubar_->setEnabled( yn );
}


bool uiMenuBar::isSensitive() const
{ return qmenubar_->isEnabled(); }


void uiMenuBar::doInsertMenu(mQtclass(QMenu)* menu,
			   mQtclass(QAction)* before)
{
    qmenubar_->insertMenu( before, menu );
}


void uiMenuBar::doInsertAction(mQtclass(QAction)* action,
			     mQtclass(QAction)* before)
{
    qmenubar_->insertAction( before, action );
}


void uiMenuBar::doInsertSeparator( QAction* )
{
    qmenubar_->addSeparator();
}


void uiMenuBar::doClear()
{
    qmenubar_->clear();
}


void uiMenuBar::doRemoveAction( mQtclass(QAction)* action )
{
    qmenubar_->removeAction( action );
}


QWidget* uiMenuBar::getWidget()
{ return qmenubar_; }

// -----------------------------------------------------------------------

static CallBackSet& interceptors_ = *new CallBackSet;


class ODMenu : public QMenu
{
public:
ODMenu( QWidget* parent )
    : QMenu(parent)
{}


ODMenu( const QString& title, QWidget* parent )
    : QMenu(title,parent)
{}

void preventClose( bool yn=true )
{
    preventclose_ = yn;
}

void mouseReleaseEvent( QMouseEvent* event ) override
{
    if ( !preventclose_ )
	return QMenu::mouseReleaseEvent( event );

    QAction* action = activeAction();
    if ( action && action->isCheckable() && action->isEnabled() )
	action->trigger();
    else
	QMenu::mouseReleaseEvent( event );
}

bool preventclose_ = false;
};


uiMenu::uiMenu( uiParent* p, const uiString& txt, const char* pmnm )
    : uiBaseObject( txt.getFullString() )
    , text_(txt)
    , qmenu_(new ODMenu(toQString(txt),p ? p->getWidget() : 0))
{
    setIcon( pmnm );
    useStyleSheet();
}


uiMenu::uiMenu( const uiString& txt, const char* pmnm )
    : uiBaseObject( txt.getFullString() )
    , text_(txt)
    , qmenu_(new ODMenu(toQString(txt),nullptr))
{
    setIcon( pmnm );
    useStyleSheet();
}


uiMenu::uiMenu( const MenuItem& itm )
    : uiBaseObject(itm.text.getFullString())
    , text_(itm.text)
    , qmenu_(new ODMenu(toQString(itm.text),nullptr))
{
    setIcon( itm.iconfnm );
    addItems( itm.getItems() );
    useStyleSheet();
}


uiMenu::~uiMenu()
{
    removeAllActions();
    delete qmenu_;
}


void uiMenu::useStyleSheet()
{
    if ( !qmenu_ )
	return;

    qmenu_->setStyleSheet( "QMenu { menu-scrollable: 1; }" );
    if ( !dynamic_cast<ODMenuStyle*>(qmenu_->style()) )
    {
	auto* style = new ODMenuStyle( QApplication::style()->name() );
	style->setParent( qmenu_ );
	qmenu_->setStyle( style );
    }
}


void uiMenu::addItems( const ObjectSet<MenuItem>& subitms )
{
    ObjectSet<const MenuItem> validsubitms;
    for ( int idx=0; idx<subitms.size(); idx++ )
    {
	if ( subitms[idx]->id >= 0 )
	    validsubitms += subitms[idx];
    }

    if ( validsubitms.isEmpty() )
	return;

    BoolTypeSet handled( validsubitms.size(), false );

    while ( true )
    {
	int lowest = mUdf(int);
	int lowestitem = -1;
	for ( int idx=0; idx<validsubitms.size(); idx++ )
	{
	    if ( lowestitem==-1 || lowest<validsubitms[idx]->placement )
	    {
		if ( handled[idx] ) continue;

		lowest = validsubitms[idx]->placement;
		lowestitem = idx;
	    }
	}

	if ( lowestitem==-1 )
	    break;

	const MenuItem& subitm = *validsubitms[lowestitem];
	if ( subitm.nrItems() )
	{
	    uiMenu* submenu = new uiMenu( subitm );
	    if ( submenu )
	    {
		addMenu( submenu );
		submenu->setEnabled( subitm.enabled );
		submenu->setCheckable( subitm.checkable );
		submenu->setChecked( subitm.checked );
	    }
	}
	else
	{
	    uiAction* mnuitem = new uiAction( subitm.text, subitm.cb );
	    insertAction( mnuitem, subitm.id );
	    mnuitem->setEnabled( subitm.enabled );
	    mnuitem->setCheckable( subitm.checkable );
	    mnuitem->setChecked( subitm.checked );
	    if ( !subitm.iconfnm.isEmpty() )
		mnuitem->setIcon( subitm.iconfnm );
	}

	handled[lowestitem] = true;
    }
}


void uiMenu::setAction( uiAction* action )
{
    if ( (submenuaction_ && action) || (!submenuaction_ && !action ) )
    { //Sanity check
	pErrMsg("Action set");
    }
    submenuaction_ = action;
}


bool uiMenu::isCheckable() const
{
    return submenuaction_ ? submenuaction_->isCheckable() : false;
}


void uiMenu::setCheckable( bool yn )
{
    if ( submenuaction_ )
	submenuaction_->setCheckable( yn );
}


bool uiMenu::isChecked() const
{
    return submenuaction_ ? submenuaction_->isChecked() : false;
}


void uiMenu::setChecked( bool yn )
{
    if ( submenuaction_ )
	submenuaction_->setChecked( yn );
}


bool uiMenu::isEnabled() const
{
    return submenuaction_ ? submenuaction_->isEnabled() : true;
}


void uiMenu::setEnabled( bool yn )
{
    if ( submenuaction_ )
	submenuaction_->setEnabled( yn );
}


void uiMenu::setText( const uiString& txt )
{
    uiBaseObject::setName( txt.getFullString() );
    text_ = txt;
    if ( submenuaction_ )
	submenuaction_->setText( txt );
}


const uiString& uiMenu::text() const
{ return text_; }


void uiMenu::setIcon( const uiIcon& icon )
{ setIcon( icon.source() ); }


void uiMenu::setIcon( const char* iconnm )
{
    iconnm_ = iconnm;
    if ( iconnm_.isEmpty() )
	qmenu_->setIcon( QIcon() );
    else
    {
	uiIcon icon( iconnm );
	qmenu_->setIcon( icon.qicon() );
    }
}


const char* uiMenu::getIconName() const
{
    return iconnm_;
}


int uiMenu::exec()
{
    if ( !qmenu_ )
	return -1;

    if ( !interceptors_.isEmpty() )
    {
	dointercept_ = false;
	interceptaction_ = nullptr;
	interceptors_.doCall( this );

	if ( dointercept_ )
	{
	    if ( !interceptaction_ )
		return -1;

	    interceptaction_->triggered.trigger();
	    return interceptaction_->getID();
	}
    }

    QAction* qaction = qmenu_->exec(QCursor::pos());
    return getID( qaction );
}


void uiMenu::doIntercept( bool yn, uiAction* interceptaction )
{
    if ( !dointercept_ && yn )
    {
	dointercept_ = yn;
	interceptaction_ = interceptaction;
    }
    else if ( dointercept_ && yn )
    {
	pErrMsg( "Can handle multiple passive, \
		  but only one active popup menu interceptor" );
    }
}


void uiMenu::removeInterceptor( const CallBack& cb )
{
    interceptors_ -= cb;
}


void uiMenu::addInterceptor( const CallBack& cb )
{
    interceptors_ += cb;
}


void uiMenu::doInsertMenu(mQtclass(QMenu)* menu,
			mQtclass(QAction)* before)
{
    qmenu_->insertMenu( before, menu );
}


void uiMenu::doInsertAction(mQtclass(QAction)* action,
			  mQtclass(QAction)* before)
{
    qmenu_->insertAction( before, action );
}


void uiMenu::doInsertSeparator(QAction* before)
{
    qmenu_->insertSeparator( before );
}


void uiMenu::doClear()
{
    qmenu_->clear();
}


void uiMenu::doRemoveAction( mQtclass(QAction)* action )
{
    qmenu_->removeAction( action );
}


QWidget* uiMenu::getWidget()
{
    return qmenu_;
}


void uiMenu::preventClose( bool yn )
{
    sCast(ODMenu*,qmenu_)->preventClose( yn );
}
