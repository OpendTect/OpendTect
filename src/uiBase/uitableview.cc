/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uitableview.h"
#include "i_qtableview.h"

#include "uiclipboard.h"
#include "uiobjbodyimpl.h"
#include "uipixmap.h"
#include "uiicon.h"

#include "tablemodel.h"
#include "globexpr.h"

#include "q_uiimpl.h"

#ifdef __win__
# include "winutils.h"
#endif

#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QComboBox>
#include <QColor>
#include <QDate>
#include <QDateTime>
#include <QEvent>
#include <QFontMetrics>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLocale>
#include <QMargins>
#include <QPainter>
#include <QPalette>
#include <QSortFilterProxyModel>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QUndoCommand>

#include "hiddenparam.h"

class ODRowFilterProxyModel : public QSortFilterProxyModel
{
public:
void setRowTextFilter( const char* txt )
{
    filt_.set( txt ? txt : "" );
    GlobExpr::validateFilterString( filt_ );
    if ( filt_ != "*" )
    {
	if ( !filt_.startsWith("*") )
	    filt_.insertAt( 0, "*" );

	if ( !filt_.endsWith("*") )
	    filt_.add( "*" );
    }

    invalidateFilter();
}


void setShowCheckedOnly( bool yn )
{
    onlychecked_ = yn;
    invalidateFilter();
}

protected:

bool filterAcceptsRow( int sourcerow,
		       const QModelIndex& sourceparent ) const override
{
    const QAbstractItemModel* src = sourceModel();
    if ( !src )
	return true;

    if ( onlychecked_ )
    {
	const QModelIndex idx = src->index( sourcerow, 0, sourceparent );
	if ( src->data(idx,Qt::CheckStateRole).toInt() != int(Qt::Checked) )
	    return false;
    }

    if ( filt_.isEmpty() || filt_ == "*" )
	return true;

    const GlobExpr ge( filt_.buf(), OD::CaseInsensitive );
    const int nrcols = src->columnCount( sourceparent );
    for ( int col=0; col<nrcols; col++ )
    {
	const QModelIndex idx = src->index( sourcerow, col, sourceparent );
	const QByteArray bytes = src->data( idx, Qt::DisplayRole )
				     .toString().toUtf8();
	if ( ge.matches(bytes.constData()) )
	    return true;
    }

    return false;
}

    BufferString	filt_;
    bool		onlychecked_		= false;

};


class ODStyledItemDelegate : public QStyledItemDelegate
{
public:
ODStyledItemDelegate( QObject* parent )
    : QStyledItemDelegate(parent)
{}

ODStyledItemDelegate( TableModel::CellType typ )
    : celltype_(typ)
{}

void paint( QPainter* painter, const QStyleOptionViewItem& option,
	    const QModelIndex& index ) const override
{
    QStyleOptionViewItem myoption = option;
    if ( option.state & QStyle::State_Selected )
	myoption.font.setBold( true );
    else
	myoption.font.setBold( false );

    initStyleOption( &myoption, index );

    // Give cells their original background color
    QVariant background = index.data( Qt::BackgroundRole );
    if ( background.canConvert<QBrush>() )
	painter->fillRect( option.rect, background.value<QBrush>() );
    else if ( background.canConvert<QString>() )
    {
	const QColor bgcol( background.toString() );
	if ( bgcol.isValid() )
	    painter->fillRect( option.rect, bgcol );
    }

    QStyledItemDelegate::paint( painter, myoption, index );
}


void paintCell( QPainter* painter, const QStyleOptionViewItem& option,
		const QModelIndex& index, bool drawcheck ) const
{
    QStyleOptionViewItem myoption = option;
    if ( option.state & QStyle::State_Selected )
	myoption.font.setBold( true );
    else
	myoption.font.setBold( false );

    initStyleOption( &myoption, index );
    if ( !drawcheck )
	myoption.features &= ~QStyleOptionViewItem::HasCheckIndicator;

    myoption.fontMetrics = QFontMetrics( myoption.font );
    const QWidget* widget = myoption.widget;
    QStyle* style = widget ? widget->style() : QApplication::style();
    style->drawControl( QStyle::CE_ItemViewItem, &myoption, painter, widget );
}


QSize sizeHint( const QStyleOptionViewItem& option,
		const QModelIndex& index ) const override
{
    QStyleOptionViewItem myoption = option;
    myoption.font.setBold( true );
    myoption.fontMetrics = QFontMetrics( myoption.font );
    return QStyledItemDelegate::sizeHint( myoption, index );
}

TableModel::CellType cellType() const
{
    return celltype_;
}

private:

    TableModel::CellType	celltype_	= TableModel::Text;

}; // class ODStyledItemDelegate


class DecorationItemDelegate : public ODStyledItemDelegate
{
public:
DecorationItemDelegate()
    : ODStyledItemDelegate(TableModel::Color)
{}

static const int sXPosPadding = 2;
static const int sIconSz = 16;

const uiPixmap* createPixmap( const QVariant& qvar, qreal dpr ) const
{
    const QString qstr = qvar.toString();
    const BufferString desc( qstr );
    if ( desc.isEmpty() )
	return nullptr;

    PixmapDesc pd;
    pd.fromString( desc );
    if ( !pd.isValid() )
	return nullptr;

    auto* pm = new uiPixmap( pd );
    if ( !pm->qpixmap() || pm->qpixmap()->isNull() )
	return pm;

    const BufferString pmsrc = pm->source();
    if ( pmsrc == PixmapDesc::sKeySingleColorSrc() )
	return pm;

    if ( dpr < 1. )
	dpr = 1.;

    const int physh = qRound( sIconSz * dpr );
    QPixmap scaled = pm->qpixmap()->scaledToHeight( physh,
						    Qt::SmoothTransformation );
    if ( !scaled.isNull() )
    {
	scaled.setDevicePixelRatio( dpr );
	*pm->qpixmap() = scaled;
    }

    return pm;
}


void paint( QPainter* painter, const QStyleOptionViewItem& option,
	    const QModelIndex& index ) const override
{
    QVariant color = index.data( Qt::BackgroundRole );
    if ( color.canConvert<QColor>() )
	painter->fillRect( option.rect, color.value<QColor>() );
    else if ( color.canConvert<QString>() )
    {
	const QColor bgcol( color.toString() );
	if ( bgcol.isValid() )
	    painter->fillRect( option.rect, bgcol );
    }

    const qreal dpr = painter->device() ? painter->device()->devicePixelRatio()
					: 1.;
    const QVariant qvar = index.data( Qt::DecorationRole );
    ConstPtrMan<uiPixmap> pm = createPixmap( qvar, dpr );
    const QPixmap* qpm = pm ? pm->qpixmap() : nullptr;
    const QVariant secondaryvar =
			index.data( TableModel::secondaryDecorationRole() );
    ConstPtrMan<uiPixmap> secondarypm = createPixmap( secondaryvar, dpr );
    const QPixmap* secondaryqpm = secondarypm ? secondarypm->qpixmap()
					      : nullptr;
    int checkw = 0;
    QStyleOptionViewItem indopt;
    const QWidget* checkwidget = nullptr;
    QStyle* checkstyle = nullptr;
    if ( index.flags() & Qt::ItemIsUserCheckable )
    {
	QStyleOptionViewItem chkopt = option;
	initStyleOption( &chkopt, index );
	checkwidget = chkopt.widget;
	checkstyle = checkwidget ? checkwidget->style()
				 : QApplication::style();
	const QRect crect = checkstyle->subElementRect(
		QStyle::SE_ItemViewItemCheckIndicator, &chkopt, checkwidget );
	indopt = chkopt;
	indopt.rect = crect;
	indopt.state &= ~(QStyle::State_On | QStyle::State_Off
			  | QStyle::State_NoChange);
	if ( indopt.checkState==Qt::Checked )
	    indopt.state |= QStyle::State_On;
	else if ( indopt.checkState==Qt::PartiallyChecked )
	    indopt.state |= QStyle::State_NoChange;
	else
	    indopt.state |= QStyle::State_Off;

	checkw = crect.right() - option.rect.left() + sXPosPadding;
    }

    int secondaryw = 0;
    if ( secondaryqpm && !secondaryqpm->isNull() )
	secondaryw = sXPosPadding + secondaryqpm->width() + sXPosPadding;

    QStyleOptionViewItem textopt = option;
    int textleft = option.rect.left() + checkw;
    if ( qpm && !qpm->isNull() )
	textleft += sXPosPadding + qpm->width() + sXPosPadding;

    textopt.rect.setLeft( textleft );
    if ( secondaryw > 0 )
    {
	const int newright = option.rect.right() - secondaryw;
	if ( newright > textopt.rect.left() )
	    textopt.rect.setRight( newright );
    }

    paintCell( painter, textopt, index, checkw==0 );
    if ( qpm && !qpm->isNull() )
    {
	const int xpos = option.rect.left() + checkw + sXPosPadding;
	const int ypos = option.rect.center().y() - qpm->height()/2;
	painter->drawPixmap( xpos, ypos, *qpm );
    }

    if ( secondaryqpm && !secondaryqpm->isNull() )
    {
	const int xpos = option.rect.right() - sXPosPadding
					      - secondaryqpm->width();
	const int ypos = option.rect.center().y() - secondaryqpm->height()/2;
	painter->drawPixmap( xpos, ypos, *secondaryqpm );
    }

    if ( checkstyle )
	checkstyle->drawPrimitive( QStyle::PE_IndicatorItemViewItemCheck,
				   &indopt, painter, checkwidget );
}

QSize sizeHint( const QStyleOptionViewItem& option,
		const QModelIndex& index ) const override
{
    QSize sz = ODStyledItemDelegate::sizeHint( option, index );
    const QVariant qvar = index.data( Qt::DecorationRole );
    if ( qvar.isValid() && !qvar.toString().isEmpty() )
	sz.rwidth() += sIconSz + 2*sXPosPadding;

    const QVariant secondaryvar =
			index.data( TableModel::secondaryDecorationRole() );
    if ( secondaryvar.isValid() && !secondaryvar.toString().isEmpty() )
	sz.rwidth() += sIconSz + 2*sXPosPadding;

    return sz;
}

}; // class DecorationItemDelegate


class DoubleItemDelegate : public ODStyledItemDelegate
{
public:
DoubleItemDelegate( TableModel::CellType tp,
		    char specifier, int precision )
    : ODStyledItemDelegate(tp)
    , specifier_(specifier)
    , precision_(precision)
{}


QString displayText( const QVariant& val, const QLocale& locale ) const override
{
    bool ok;
    const double dval = val.toDouble( &ok );
    if ( !ok )
	return QStyledItemDelegate::displayText( val, locale );

    QString ret;
    toUiString( dval, 0, specifier_, precision_ ).fillQString( ret );
    return ret;
}

   int		precision_;
   char		specifier_;

}; // class DoubleItemDelegate


class TextItemDelegate : public ODStyledItemDelegate
{
public:
TextItemDelegate()
    : ODStyledItemDelegate(TableModel::Text)
{}


QWidget* createEditor( QWidget* prnt,
		       const QStyleOptionViewItem&,
		       const QModelIndex& ) const override
{
    return new QLineEdit( prnt );
}


void setEditorData( QWidget* editor, const QModelIndex& index ) const override
{
    QString value = index.model()->data(index,Qt::DisplayRole).toString();
    QLineEdit* lineedit = static_cast<QLineEdit*>(editor);
    lineedit->setText( value );
}


void setModelData( QWidget* editor, QAbstractItemModel* model,
		   const QModelIndex& index ) const override
{
    QLineEdit* lineedit = static_cast<QLineEdit*>(editor);
    QString txt = lineedit->text();
    model->setData( index, txt, Qt::EditRole );
}

}; // class TextItemDelegate


class EnumItemDelegate : public ODStyledItemDelegate
{
public:
EnumItemDelegate(const EnumDef* enumdef)
    : ODStyledItemDelegate(TableModel::Enum)
    , enumdef_(enumdef)
{}


static const int sXPosPadding = 2;

void paint( QPainter* painter, const QStyleOptionViewItem& option,
	    const QModelIndex& index ) const override
{
    if ( !enumdef_ )
    {
	pErrMsg("Model must supply an EnumDef for columns with CellType Enum");
	QStyledItemDelegate::paint( painter, option, index );
	return;
    }

    const int fontheight = option.fontMetrics.height();
    QRect rect = option.rect;
    const int ymargin = (rect.height() - fontheight) / 2;
    rect -= QMargins( sXPosPadding, ymargin, sXPosPadding, ymargin );

    const QVariant qvar = index.data( Qt::DisplayRole );
    const int enumidx = enumdef_->indexOf( qvar.toInt() );
    const char* iconfnm = enumdef_->getIconFileForIndex( enumidx );
    Qt::Alignment textalignment = Qt::AlignCenter;
    if ( iconfnm && *iconfnm )
    {
	uiIcon icon( iconfnm );
	QRect iconrect = rect;
	iconrect.setWidth( rect.height() );
	rect.adjust( rect.height()+sXPosPadding, 0, 0, 0 );
	textalignment = Qt::AlignLeft;
	icon.qicon().paint( painter, iconrect, Qt::AlignCenter );
    }

    uiString label = enumdef_->getUiStringForIndex( enumidx );
    QString labeltxt;
    painter->drawText( rect, textalignment, label.fillQString(labeltxt) );
}


QWidget* createEditor( QWidget* prnt,
		       const QStyleOptionViewItem&,
		       const QModelIndex& ) const override
{
    auto* qcb = new QComboBox( prnt );
    if ( !enumdef_ )
	return qcb;

    for ( int idx=0; idx<enumdef_->size(); idx++ )
    {
	qcb->addItem( toQString(enumdef_->getUiStringForIndex(idx)) );
	const char* iconnm = enumdef_->getIconFileForIndex( idx );
	if ( !iconnm )
	    continue;

	uiIcon icon( iconnm );
	qcb->setItemIcon( idx, icon.qicon() );
    }

    return qcb;
}


void setEditorData( QWidget* editor, const QModelIndex& index ) const override
{
    if ( !enumdef_ )
	return;

    const QVariant qvar = index.data( Qt::DisplayRole );
    const int enumidx = enumdef_->indexOf( qvar.toInt() );
    QComboBox* qcb = static_cast<QComboBox*>(editor);
    qcb->setCurrentIndex( enumidx );
}


void setModelData( QWidget* editor, QAbstractItemModel* model,
		   const QModelIndex& index ) const override
{
    if ( !enumdef_ )
	return;

    QComboBox* qcb = static_cast<QComboBox*>(editor);
    const int enumval = enumdef_->getEnumValForIndex( qcb->currentIndex() );
    model->setData( index, enumval, Qt::EditRole );
}

protected:

    const EnumDef*	enumdef_;

}; // class EnumItemDelegate


class DateItemDelegate : public ODStyledItemDelegate
{
public:
DateItemDelegate()
    : ODStyledItemDelegate(TableModel::Date)
{}


QString displayText( const QVariant& value,
		     const QLocale& locale ) const override
{
    return locale.toString( value.toDate(),
			    locale.dateFormat(QLocale::ShortFormat) );
}

}; // class DateItemDelegate


class DateTimeItemDelegate : public ODStyledItemDelegate
{
public:
DateTimeItemDelegate()
    : ODStyledItemDelegate(TableModel::DateTime)
{}


QString displayText( const QVariant& value,
		     const QLocale& ) const override
{
    const QDateTime qdt = value.toDateTime();
    if ( !qdt.isValid() )
	return QString();

#ifdef __win__
    BufferString txt;
    if ( WinUtils::FormatDateTime(qdt.toMSecsSinceEpoch(),txt) )
	return QString::fromUtf8( txt.buf() );
#endif

    const QLocale loc = QLocale::system();
    const QDateTime localdt = qdt.toLocalTime();
    return loc.toString( localdt.date(), QLocale::ShortFormat )
	 + QLatin1Char(' ')
	 + loc.toString( localdt.time(), QLocale::ShortFormat );
}

}; // class DateTimeItemDelegate


class ODTableView : public uiObjBodyImpl2<uiTableView,QTableView>
{
public:
		ODTableView( uiTableView&,uiParent*,const char* nm);
		~ODTableView();

    void	currentChanged(const QModelIndex& current,
				const QModelIndex& previous) override;
    void	selectionChanged(const QItemSelection& selected,
				 const QItemSelection& deselected) override;
    void	setModel(QAbstractItemModel*) override;
    void	init();
    void	initFrozenView();
    void	updateColumns();
    void	setNrFrozenColumns(int nrcols);
    void	setColumnDelegate(int col,QAbstractItemDelegate*);
    void	setDefaultRowHeight(int height);
    void	setSelectionMode(QAbstractItemView::SelectionMode);
    void	setSelectionBehavior(QAbstractItemView::SelectionBehavior);
    void	setSortEnabled(bool yn);
    void	setContextMenuEnabled(bool yn);
    void	setAlternatingColors(bool yn);
		//!<Not setAlternatingRowColors: would shadow QTableView's
    void	setAlternatingRowColor(const OD::Color&);
    void	setShowGrid(bool yn);
    void	setHeaderVisible(Qt::Orientation,bool yn);
    bool	setSourceDataDirect(const TableModelEditRequest&,
					bool useoldval);
    bool	setSourceDataWithUndo(const TableModelEditRequest& req);
    void	setCurrentCell(const RowCol&,bool noselection);
    void	scrollTo(const QModelIndex&,ScrollHint) override;
    void	applyColumnSort(int col,Qt::SortOrder);
    void	currentColumnSort(int& col,Qt::SortOrder& order) const;
    void	pushUndoCommand(QUndoCommand*);
    void	clearUndoStack();
    void	undo();
    void	redo();
    void	markUndoBaseline();
    bool	canUndo() const;
    bool	canRedo() const;
    void	_setWordWrap(bool);
    bool	_wordWrap() const;

    RowCol	notifcell_;

protected:

    bool	eventFilter(QObject*,QEvent*) override;
    void	keyPressEvent(QKeyEvent*) override;
    void	resizeEvent(QResizeEvent*) override;
    QModelIndex moveCursor(CursorAction,Qt::KeyboardModifiers) override;
    void	enableCustomContextMenu();
    void	setContextMenuPolicyToDefault();

    QTableView*			frozenview_;
    int				nrfrozencols_	= 1;
    FrozenColumnsHelper*	helper_;
    i_tableViewMessenger&	messenger_;
    QUndoStack			undostack_;
    int				undobaselineidx_ = 0;
    bool			iscellundoactive_ = false;

};


class ODUndoCommand : public QUndoCommand
{
public:
    ODUndoCommand( ODTableView* view, QUndoCommand* parent = nullptr )
	: QUndoCommand(parent), view_(view)
    {}

protected:

    ODTableView*	    view_;

};



class CellEditUndoCommand : public ODUndoCommand
{
public:
CellEditUndoCommand( ODTableView* view,
		     const TypeSet<TableModelEditRequest>& reqs,
		     QUndoCommand* parent = nullptr )
    : ODUndoCommand(view,parent)
    , reqs_(reqs)
{
    setText( "Edit cell" );
}

void undo() override
{
    if ( !view_ )
	return;

    for ( int idx=reqs_.size()-1; idx>=0; idx-- )
	view_->setSourceDataDirect( reqs_.get(idx), true );
}

void redo() override
{
    if ( !view_ )
	return;

    for ( const auto& req : reqs_ )
	view_->setSourceDataDirect( req, false );
}

private:
    TypeSet<TableModelEditRequest> reqs_;
};


class RowDisplayUndoCommand : public ODUndoCommand
{
public:
RowDisplayUndoCommand( ODTableView* view, int row,
		   bool dohide, ODUndoCommand* parent )
    : ODUndoCommand( view, parent )
    , row_(row)
    , dohide_(dohide)
{
    setText( dohide ? "Hide row" : "Show row" );
}

void undo() override
{
    if ( view_ )
	view_->setRowHidden( row_, !dohide_ );
}

void redo() override
{
    if ( view_ )
	view_->setRowHidden( row_, dohide_ );
}

private:

    int		    row_;
    bool	    dohide_;
};


class ColDisplayUndoCommand : public ODUndoCommand
{
public:
ColDisplayUndoCommand( ODTableView* view, int col,
		   bool dohide, ODUndoCommand* parent )
    : ODUndoCommand( view, parent )
    , col_(col)
    , dohide_(dohide)
{
    setText( dohide ? "Hide column" : "Show column" );
}

void undo() override
{
    if ( view_ )
	view_->setColumnHidden( col_, !dohide_ );
}

void redo() override
{
    if ( view_ )
	view_->setColumnHidden( col_, dohide_ );
}

private:

    int		    col_;
    bool	    dohide_;
};


class SortUndoCommand : public ODUndoCommand
{
public:
SortUndoCommand( ODTableView* view, int oldcol, Qt::SortOrder oldorder,
		 int newcol, Qt::SortOrder neworder, ODUndoCommand* parent )
    : ODUndoCommand(view,parent)
    , oldcol_(oldcol)
    , oldorder_(oldorder)
    , newcol_(newcol)
    , neworder_(neworder)
{
    setText( "Sort column" );
}

void undo() override
{
    if ( view_ )
	view_->applyColumnSort( oldcol_, oldorder_ );
}

void redo() override
{
    if ( view_ )
	view_->applyColumnSort( newcol_, neworder_ );
}

private:

    int			oldcol_;
    Qt::SortOrder	oldorder_;
    int			newcol_;
    Qt::SortOrder	neworder_;
};


static const char* sBaseStyleSheet()
{
    return "selection-background-color: rgba(173,216,230,120);"
	   "selection-color: black;";
}


ODTableView::ODTableView( uiTableView& hndl, uiParent* p, const char* nm )
    : uiObjBodyImpl2<uiTableView,QTableView>(hndl,p,nm)
    , messenger_(*new i_tableViewMessenger(this,&hndl))
{
    frozenview_ = new QTableView( this );
    helper_ = new FrozenColumnsHelper( this, frozenview_ );
    setStyleSheet( sBaseStyleSheet() );
    setAlternatingRowColor( OD::Color(232,232,232) );
    installEventFilter( this );
    if ( viewport() )
	viewport()->installEventFilter( this );
    if ( window() )
	window()->installEventFilter( this );
}


ODTableView::~ODTableView()
{
    if ( window() )
	window()->removeEventFilter( this );
    if ( viewport() )
	viewport()->removeEventFilter( this );
    removeEventFilter( this );
    delete helper_;
    delete frozenview_;
    delete &messenger_;
}


void ODTableView::currentChanged( const QModelIndex& current,
				  const QModelIndex& previous )
{
    QTableView::currentChanged( current, previous );
}


void ODTableView::selectionChanged( const QItemSelection& selected,
				    const QItemSelection& deselected )
{
    QTableView::selectionChanged( selected, deselected );
}


void ODTableView::setModel( QAbstractItemModel* tblmodel )
{
    QTableView::setModel( tblmodel );
    frozenview_->setModel( model() );
    frozenview_->setSelectionModel( selectionModel() );
    messenger_.connectSelectionModel();
}


void ODTableView::init()
{
    if ( horizontalHeader() )
	horizontalHeader()->setDefaultAlignment(
		Qt::AlignCenter | Qt::Alignment(Qt::TextWordWrap) );

    setHorizontalScrollMode( ScrollPerPixel );
    initFrozenView();
}


void ODTableView::initFrozenView()
{
    viewport()->stackUnder( frozenview_ );

    frozenview_->setStyleSheet( styleSheet() );
    frozenview_->setFrameStyle( QFrame::NoFrame );
    frozenview_->setFocusPolicy( Qt::NoFocus );

    frozenview_->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    frozenview_->setHorizontalScrollMode( horizontalScrollMode() );
    frozenview_->setVerticalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    frozenview_->setVerticalScrollMode( verticalScrollMode() );

    frozenview_->verticalHeader()->hide();
    frozenview_->horizontalHeader()->setSectionResizeMode( QHeaderView::Fixed );
    frozenview_->setSelectionMode( selectionMode() );
    frozenview_->setSelectionBehavior( selectionBehavior() );
    frozenview_->setShowGrid( showGrid() );

    updateColumns();
}


void ODTableView::updateColumns()
{
    for ( int col=0; col<nrfrozencols_; col++ )
	frozenview_->setColumnWidth( col, columnWidth(col) );

    for ( int col=0; col<model()->columnCount(); col++ )
	frozenview_->setColumnHidden( col, col>=nrfrozencols_ );

    helper_->updateGeom();
}


void ODTableView::setColumnDelegate( int col, QAbstractItemDelegate* del )
{
    setItemDelegateForColumn( col, del );
    if ( frozenview_ && col>=0 && col<nrfrozencols_ )
	frozenview_->setItemDelegateForColumn( col, del );
}


static void setViewRowHeight( QTableView* view, int height )
{
    if ( !view || !view->verticalHeader() )
	return;

    QHeaderView* header = view->verticalHeader();
    header->setDefaultSectionSize( height );
    header->setSectionResizeMode( QHeaderView::Fixed );
}


void ODTableView::setDefaultRowHeight( int height )
{
    setViewRowHeight( this, height );
    setViewRowHeight( frozenview_, height );
}


void ODTableView::setSelectionMode( QAbstractItemView::SelectionMode mode )
{
    QTableView::setSelectionMode( mode );
    if ( frozenview_ )
	frozenview_->setSelectionMode( mode );
}


void ODTableView::setSelectionBehavior(
			    QAbstractItemView::SelectionBehavior bh )
{
    QTableView::setSelectionBehavior( bh );
    if ( frozenview_ )
	frozenview_->setSelectionBehavior( bh );
}


void ODTableView::setNrFrozenColumns( int nrcols )
{
    nrfrozencols_ = nrcols;
    helper_->setNrColumns( nrcols );
    updateColumns();
    if ( nrcols>0 )
	frozenview_->show();
    else
	frozenview_->hide();
}


void ODTableView::setSortEnabled( bool yn )
{
    setSortingEnabled( yn );
    frozenview_->setSortingEnabled( yn );
}


void ODTableView::applyColumnSort( int col, Qt::SortOrder order )
{
    if ( col < 0 )
	return;

    sortByColumn( col, order );
    if ( frozenview_ && frozenview_->horizontalHeader() )
	frozenview_->horizontalHeader()->setSortIndicator( col, order );
}


void ODTableView::currentColumnSort( int& col, Qt::SortOrder& order ) const
{
    const QHeaderView* header = horizontalHeader();
    col = header ? header->sortIndicatorSection() : -1;
    order = header ? header->sortIndicatorOrder() : Qt::AscendingOrder;
}


void ODTableView::setContextMenuEnabled( bool yn )
{
    yn ? enableCustomContextMenu() : setContextMenuPolicyToDefault();
}


void ODTableView::setAlternatingColors( bool yn )
{
    setAlternatingRowColors( yn );
    frozenview_->setAlternatingRowColors( yn );
}


void ODTableView::setShowGrid( bool yn )
{
    QTableView::setShowGrid( yn );
    if ( frozenview_ )
	frozenview_->setShowGrid( yn );
}


void ODTableView::setHeaderVisible( Qt::Orientation orient, bool yn )
{
    QHeaderView* header = orient==Qt::Horizontal ? horizontalHeader()
						 : verticalHeader();
    if ( header )
	header->setVisible( yn );

    if ( !frozenview_ )
	return;

    QHeaderView* frozenheader = orient==Qt::Horizontal
				    ? frozenview_->horizontalHeader()
				    : frozenview_->verticalHeader();
    if ( frozenheader )
	frozenheader->setVisible( yn );
}


void ODTableView::setAlternatingRowColor( const OD::Color& col )
{
    QPalette qpal = palette();
    qpal.setColor( QPalette::AlternateBase,
		   QColor(col.r(),col.g(),col.b()) );
    setPalette( qpal );
    frozenview_->setPalette( qpal );
}


bool ODTableView::setSourceDataDirect( const TableModelEditRequest& req,
				       bool useoldval )
{
    if ( !handle_.getModel() || req.row_<0 || req.col_<0 )
	return false;

    iscellundoactive_ = true;
    const bool ret = handle_.getModel()->applyEditRequest( req, useoldval );
    iscellundoactive_ = false;
    return ret;
}


void ODTableView::setCurrentCell( const RowCol& rc, bool noselection )
{
    notifcell_ = rc;
    const QModelIndex idx( model()->index(rc.row(),rc.col()) );
    if ( noselection )
	selectionModel()->setCurrentIndex( idx, QItemSelectionModel::NoUpdate );
    else
	setCurrentIndex( idx );
}


void ODTableView::pushUndoCommand( QUndoCommand* command )
{
    undostack_.push( command );
}


void ODTableView::clearUndoStack()
{
    undostack_.clear();
    undobaselineidx_ = 0;
}


void ODTableView::undo()
{
    if ( canUndo() )
	undostack_.undo();
}


void ODTableView::redo()
{
    undostack_.redo();
}


void ODTableView::markUndoBaseline()
{
    undobaselineidx_ = undostack_.index();
}


bool ODTableView::canUndo() const
{
    return undostack_.index() > undobaselineidx_;
}


bool ODTableView::canRedo() const
{
    return undostack_.canRedo();
}


bool ODTableView::eventFilter( QObject* obj, QEvent* ev )
{
    if ( !ev )
	return QObject::eventFilter( obj, ev );

    const bool isshcoverride = ev->type() == QEvent::ShortcutOverride;
    const bool iskeypress = ev->type() == QEvent::KeyPress;
    if ( !isshcoverride && !iskeypress )
	return QObject::eventFilter( obj, ev );

    auto* keyev = static_cast<QKeyEvent*>( ev );
    const bool isundo = keyev->matches( QKeySequence::Undo );
    const bool isredo = keyev->matches( QKeySequence::Redo );
    if ( !isundo && !isredo )
	return QObject::eventFilter( obj, ev );

    if ( isshcoverride )
    {
	keyev->accept();
	return true;
    }

    QWidget* focuswdgt = QApplication::focusWidget();
    QWidget* focuswindow = focuswdgt ? focuswdgt->window() : nullptr;
    if ( focuswindow != window() )
	return QObject::eventFilter( obj, ev );

    if ( isundo )
	undo();
    else
	redo();

    handle_.undoRedoHappened().trigger();
    keyev->accept();
    return true;
}


void ODTableView::keyPressEvent( QKeyEvent* ev )
{
    if ( !ev )
	return;

    if ( ev->key() == Qt::Key_Escape )
    {
	clearSelection();
	setFocus( Qt::OtherFocusReason );
	ev->setAccepted( true );
    }
    else if ( ev->matches(QKeySequence::Copy) )
    {
	BufferString text;
	QItemSelectionRange range = selectionModel()->selection().first();
	for ( int row = range.top(); row <= range.bottom(); row++ )
	{
	    for ( int col = range.left(); col <= range.right(); col++ )
	    {
		text.add( model()->index(row,col).data().toString() );
		text.addTab();
	    }

	    text.addNewLine();
	}

	uiClipboard::setText( text );
	ev->setAccepted( true );
    }
    else if ( ev->matches(QKeySequence::Undo) )
    {
	undo();
	handle_.undoRedoHappened().trigger();
	ev->setAccepted( true );
    }
    else if ( ev->matches(QKeySequence::Redo) )
    {
	redo();
	handle_.undoRedoHappened().trigger();
	ev->setAccepted( true );
    }
    else
	QTableView::keyPressEvent( ev );
}


void ODTableView::resizeEvent( QResizeEvent* event )
{
    QTableView::resizeEvent( event );
    helper_->updateGeom();
}


void ODTableView::scrollTo( const QModelIndex& index, ScrollHint hint )
{
    if ( index.column() > nrfrozencols_-1 )
	QTableView::scrollTo( index, hint );
}


QModelIndex ODTableView::moveCursor( CursorAction act,
				     Qt::KeyboardModifiers modif )
{
    QModelIndex current = QTableView::moveCursor( act, modif );
    const int mainviewx0 = visualRect(current).topLeft().x();
    int frozenwidth = 0;
    for ( int col=0; col<nrfrozencols_; col++ )
	frozenwidth += frozenview_->columnWidth( col );

    if ( act==MoveLeft && current.column()>0 && mainviewx0<frozenwidth )
    {
	const int newvalue =
		horizontalScrollBar()->value() + mainviewx0 - frozenwidth;
	horizontalScrollBar()->setValue( newvalue );
    }

    return current;
}


void ODTableView::enableCustomContextMenu()
{
    if ( contextMenuPolicy() == Qt::CustomContextMenu )
	return;

    setContextMenuPolicy( Qt::CustomContextMenu );
    horizontalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    verticalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    frozenview_->setContextMenuPolicy( Qt::CustomContextMenu );
    frozenview_->horizontalHeader()
	       ->setContextMenuPolicy( Qt::CustomContextMenu );
}


void ODTableView::setContextMenuPolicyToDefault()
{
    if ( contextMenuPolicy() == Qt::DefaultContextMenu )
	return;

    setContextMenuPolicy( Qt::DefaultContextMenu );
    horizontalHeader()->setContextMenuPolicy( Qt::DefaultContextMenu );
    verticalHeader()->setContextMenuPolicy( Qt::DefaultContextMenu );
    frozenview_->setContextMenuPolicy( Qt::DefaultContextMenu );
    frozenview_->horizontalHeader()
	       ->setContextMenuPolicy( Qt::DefaultContextMenu );
}


bool ODTableView::setSourceDataWithUndo( const TableModelEditRequest& req )
{
    if ( !handle_.getModel() )
	return false;

    if ( req.role_!=Qt::EditRole || !handle_.isUndoEnabled() ||
	 iscellundoactive_ || req.row_ < 0 || req.col_ < 0 )
	return false;

    if ( handle_.getModel()->getColumnCellType(req.col_) == TableModel::Color )
	return false;

    if ( req.oldval_ == req.newval_ )
	return true;

    TypeSet<TableModelEditRequest> relatedreqs;
    iscellundoactive_ = true;
    const bool collected = handle_.getModel()->collectEditRequests( req,
								 relatedreqs );
    iscellundoactive_ = false;
    if ( !collected )
	return false;

    if ( relatedreqs.isEmpty() )
	return true;

    iscellundoactive_ = true;
    for ( int idx=relatedreqs.size()-1; idx>=0; idx-- )
	handle_.getModel()->applyEditRequest( relatedreqs.get(idx), true );

    iscellundoactive_ = false;
    pushUndoCommand( new CellEditUndoCommand(this,relatedreqs,nullptr) );
    return true;
}


void ODTableView::_setWordWrap( bool yn )
{
    setWordWrap( yn );
    frozenview_->setWordWrap( yn );
}


bool ODTableView::_wordWrap() const
{
    return wordWrap();
}


// uiTableView

class HP_uiTableView
{
public:
HP_uiTableView()
{}

~HP_uiTableView()
{
    delete activeundogroup_;
    delete undoredohappened_;
    delete leftclicked_;
}

    bool			enableundo_			= true;
    ODUndoCommand*		activeundogroup_		= nullptr;
    Notifier<uiTableView>*	undoredohappened_		= nullptr;
    Notifier<uiTableView>*	leftclicked_			= nullptr;
    RowCol			notifcell_			= RowCol::udf();
};

static HiddenParam<uiTableView,HP_uiTableView*> hp_tv( nullptr );


uiTableView::uiTableView( uiParent* p, const char* nm )
    : uiObject(p,nm,mkView(p,nm))
    , doubleClicked(this)
    , rightClicked(this)
    , selectionChanged(this)
    , columnClicked(this)
    , rowClicked(this)
{
    hp_tv.setParam( this, new HP_uiTableView );
    columndelegates_.setNullAllowed( true );
}


uiTableView::~uiTableView()
{
    detachAllNotifiers();
    if ( tablemodel_ )
	mDetachCB( tablemodel_->editRequested(), uiTableView::editRequestCB );

    delete horizontalheaderstate_;
    deepErase( columndelegates_ );
    hp_tv.removeAndDeleteParam( this );
}


ODTableView& uiTableView::mkView( uiParent* p, const char* nm )
{
    odtableview_ = new ODTableView( *this, p, nm );
    return *odtableview_;
}


void uiTableView::setModel( TableModel* mdl )
{
    if ( tablemodel_ )
	mDetachCB( tablemodel_->editRequested(), uiTableView::editRequestCB );

    tablemodel_ = mdl;
    if ( !tablemodel_ )
	return;

    deleteAndNullPtr( horizontalheaderstate_ );
    delete qproxymodel_;
    qproxymodel_ = new ODRowFilterProxyModel();
    qproxymodel_->setSourceModel( tablemodel_->getAbstractModel() );
    mAttachCB( tablemodel_->editRequested(), uiTableView::editRequestCB );
    odtableview_->setModel( qproxymodel_ );
    odtableview_->init();

    for ( int idx=0; idx<mdl->nrCols(); idx++ )
    {
	const char format = mdl->getColumnFormatSpecifier( idx );
	const int precision = mdl->getColumnPrecision( idx );
	setColumnValueType( idx, mdl->getColumnCellType(idx),
			    format, precision );
    }
}


void uiTableView::editRequestCB( CallBacker* cb )
{
    if ( !cb || !cb->isCapsule() )
	return;

    mCBCapsuleUnpack( const TableModelEditRequest&, req, cb );
    req.handled_ = odtableview_ && odtableview_->setSourceDataWithUndo( req );
}


void uiTableView::setNrFrozenColumns( int nrcols )
{
    odtableview_->setNrFrozenColumns( nrcols );
}


void uiTableView::setContextMenuEnabled( bool yn )
{
    odtableview_->setContextMenuEnabled( yn );
}


void uiTableView::saveHorizontalHeaderState()
{
    deleteAndNullPtr( horizontalheaderstate_ );
    QHeaderView* horhdr = odtableview_->horizontalHeader();
    if ( horhdr )
	horizontalheaderstate_ = new QByteArray( horhdr->saveState() );
}


void uiTableView::resetHorizontalHeader()
{
    if ( !horizontalheaderstate_ )
	return;

    QHeaderView* horhdr = odtableview_->horizontalHeader();
    if ( horhdr )
	horhdr->restoreState( *horizontalheaderstate_ );

    odtableview_->clearSelection();
    odtableview_->clearFocus();
}


void uiTableView::setColumnStretchable( int col, bool yn )
{
    QHeaderView* header = odtableview_->horizontalHeader();
    QHeaderView::ResizeMode mode = yn ? QHeaderView::Stretch
				      : QHeaderView::Interactive ;

    const int idx = header->logicalIndex( col );
    if ( idx >= 0 )
	header->setSectionResizeMode( idx, mode );
    else
	header->setSectionResizeMode( mode );
}


void uiTableView::resizeColumnsToContents()
{
    odtableview_->resizeColumnsToContents();
}


void uiTableView::resizeColumnToContents( int column )
{
    odtableview_->resizeColumnToContents( column );
}


void uiTableView::setColumnResizeMode( ResizeMode mode )
{
    QHeaderView* header = odtableview_->horizontalHeader();
    if ( header )
	header->setSectionResizeMode( (QHeaderView::ResizeMode)(int)mode );
}


void uiTableView::setRowResizeMode( ResizeMode mode )
{
    QHeaderView* header = odtableview_->verticalHeader();
    if ( header )
	header->setSectionResizeMode( (QHeaderView::ResizeMode)(int)mode );
}


void uiTableView::setRowHeight( int row, int height )
{
    if ( row >= 0 )
	odtableview_->setRowHeight( row, height );
    else if ( row == -1 )
    {
	for ( int idx=0; idx<tablemodel_->nrRows(); idx++ )
	    odtableview_->setRowHeight( idx, height );
    }

    odtableview_->setRowHeight( row, height );
}


void uiTableView::setRowHeight( int height )
{
    auto* header = odtableview_->verticalHeader();
    if ( !header )
	return;

    header->setDefaultSectionSize( height );
    header->setSectionResizeMode( QHeaderView::Fixed );
}


void uiTableView::setAlternatingRowColors( bool yn )
{
    odtableview_->setAlternatingColors( yn );
}


bool uiTableView::hasAlternatingRowColors() const
{
    return odtableview_->alternatingRowColors();
}


void uiTableView::setAlternatingRowColor( const OD::Color& col )
{
    odtableview_->setAlternatingRowColor( col );
}


void uiTableView::setSectionsMovable( bool yn )
{
    odtableview_->horizontalHeader()->setSectionsMovable( yn );
}


void uiTableView::setSortingEnabled( bool yn )
{
    odtableview_->setSortEnabled( yn );
}


bool uiTableView::isSortingEnabled() const
{
    return odtableview_->isSortingEnabled();
}


void uiTableView::sortByColumn( int col, bool asc )
{
    if ( !odtableview_ || col < 0 )
	return;

    const Qt::SortOrder neworder = asc ? Qt::AscendingOrder
				       : Qt::DescendingOrder;
    int oldcol = -1;
    Qt::SortOrder oldorder = Qt::AscendingOrder;
    odtableview_->currentColumnSort( oldcol, oldorder );
    const bool unchanged = oldcol == col && oldorder == neworder;
    if ( !hp_tv.getParam(this)->enableundo_ || unchanged )
    {
	odtableview_->applyColumnSort( col, neworder );
	return;
    }

    ODUndoCommand* undoparent = hp_tv.getParam(this)->activeundogroup_;
    auto* cmd = new SortUndoCommand( odtableview_, oldcol, oldorder,
				     col, neworder, undoparent );
    if ( undoparent )
	cmd->redo();
    else
	odtableview_->pushUndoCommand( cmd );
}


void uiTableView::enableUndo( bool yn )
{
    hp_tv.getParam( this )->enableundo_ = yn;
}


bool uiTableView::isUndoEnabled() const
{
    return hp_tv.getParam( this )->enableundo_;
}


Notifier<uiTableView>& uiTableView::undoRedoHappened()
{
    auto* notif =  hp_tv.getParam(this)->undoredohappened_;
    if ( !notif )
    {
	notif = new Notifier<uiTableView>( this );
	hp_tv.getParam(this)->undoredohappened_ = notif;
    }

    return *notif;
}


Notifier<uiTableView>& uiTableView::leftClicked()
{
    auto* notif =  hp_tv.getParam(this)->leftclicked_;
    if ( !notif )
    {
	notif = new Notifier<uiTableView>( this );
	hp_tv.getParam(this)->leftclicked_ = notif;
    }

    return *notif;
}


void uiTableView::clearUndo()
{
    odtableview_->clearUndoStack();
}


void uiTableView::markUndoBaseline()
{
    odtableview_->markUndoBaseline();
}


void uiTableView::beginUndoGroup()
{
    if ( !isUndoEnabled() || hp_tv.getParam(this)->activeundogroup_ )
	return;

    hp_tv.getParam(this)->activeundogroup_ =
				  new ODUndoCommand( odtableview_, nullptr );
}


void uiTableView::endUndoGroup()
{
    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    if ( !activeundogroup )
	return;

    ODUndoCommand* finishedgroup = activeundogroup;
    hp_tv.getParam(this)->activeundogroup_ = nullptr;
    if ( finishedgroup->childCount() )
	odtableview_->pushUndoCommand( finishedgroup );
    else
	delete finishedgroup;
}


void uiTableView::undo()
{
    odtableview_->undo();

    undoRedoHappened().trigger();
}


void uiTableView::redo()
{
    odtableview_->redo();

    undoRedoHappened().trigger();
}


void uiTableView::setWordWrap( bool yn )
{
    odtableview_->_setWordWrap( yn );
}


bool uiTableView::wordWrap() const
{
    return odtableview_->_wordWrap();
}


void uiTableView::scrollTo( const RowCol& rc )
{
    const QModelIndex sourceidx =
	tablemodel_->getAbstractModel()->index( rc.row(), rc.col() );
    const QModelIndex proxyidx = qproxymodel_->mapFromSource( sourceidx );
    if ( !proxyidx.isValid() )
	return;

    odtableview_->scrollTo( proxyidx, QAbstractItemView::PositionAtCenter );
}


void uiTableView::doHideRow( int row, bool yn, ODUndoCommand* parent )
{
    if ( odtableview_->isRowHidden(row) == yn )
	return;

    if ( !isUndoEnabled() )
    {
	odtableview_->setRowHidden( row, yn );
	return;
    }

    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    ODUndoCommand* undoparent = parent ? parent : activeundogroup;
    auto* cmd = new RowDisplayUndoCommand( odtableview_, row, yn, undoparent );
    if ( undoparent )
	cmd->redo();
    else
	odtableview_->pushUndoCommand( cmd );
}


void uiTableView::setRowHidden( int row, bool yn )
{
    doHideRow( row, yn, nullptr );
}


void uiTableView::setRowsHidden( const TypeSet<int>& rows, bool yn )
{
    if ( rows.isEmpty() )
	return;

    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    if ( activeundogroup )
    {
	for ( int idx=0; idx<rows.size(); idx++ )
	    doHideRow( rows[idx], yn, nullptr );

	return;
    }

    auto* undocommand = new ODUndoCommand( odtableview_, nullptr );
    for ( int idx=0; idx<rows.size(); idx++ )
	doHideRow( rows[idx], yn, undocommand );

    odtableview_->pushUndoCommand( undocommand );
}


bool uiTableView::isRowHidden( int row ) const
{
    return odtableview_->isRowHidden( row );
}


void uiTableView::doHideColumn( int col, bool yn, ODUndoCommand* parent )
{
    if ( odtableview_->isColumnHidden(col) == yn )
	return;

    if ( !isUndoEnabled() )
    {
	odtableview_->setColumnHidden( col, yn );
	return;
    }

    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    ODUndoCommand* undoparent = parent ? parent : activeundogroup;
    auto* cmd = new ColDisplayUndoCommand( odtableview_, col, yn, undoparent );
    if ( undoparent )
	cmd->redo();
    else
	odtableview_->pushUndoCommand( cmd );
}


void uiTableView::setColumnHidden( int col, bool yn )
{
    doHideColumn( col, yn, nullptr );
}


void uiTableView::setColumnsHidden( const TypeSet<int>& cols, bool yn )
{
    if ( cols.isEmpty() )
	return;

    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    if ( activeundogroup )
    {
	for ( int idx=0; idx<cols.size(); idx++ )
	    doHideColumn( cols[idx], yn, nullptr );

	return;
    }

    auto* undocommand = new ODUndoCommand( odtableview_, nullptr );
    for ( int idx=0; idx<cols.size(); idx++ )
	doHideColumn( cols[idx], yn, undocommand );

    odtableview_->pushUndoCommand( undocommand );
}


bool uiTableView::isColumnHidden( int col ) const
{
    return odtableview_->isColumnHidden( col );
}


void uiTableView::getVisibleRows( TypeSet<int>& rows,
				  bool mappedtosource ) const
{
    for ( int idx=0; idx<tablemodel_->nrRows(); idx++ )
    {
	if ( isRowHidden(idx) )
	    continue;

	if ( mappedtosource )
	{
	    const RowCol rc = mapToSource( RowCol(idx,0) );
	    rows += rc.row();
	}
	else
	    rows += idx;
    }
}


void uiTableView::getVisibleColumns( TypeSet<int>& cols,
				     bool mappedtosource ) const
{
    for ( int idx=0; idx<tablemodel_->nrCols(); idx++ )
    {
	if ( isColumnHidden(idx) )
	    continue;

	if ( mappedtosource )
	{
	    const RowCol rc = mapToSource( RowCol(0,idx) );
	    cols += rc.col();
	}
	else
	    cols += idx;
    }
}


void uiTableView::setRowsAndColsHidden( const TypeSet<int>& rows,
					const TypeSet<int>& cols, bool yn )
{
    if ( rows.isEmpty() && cols.isEmpty() )
	return;

    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    auto* parent = activeundogroup ? activeundogroup
				   : new ODUndoCommand( odtableview_, nullptr );
    for ( const auto& row : rows )
	doHideRow( row, yn, parent );

    for ( const auto& col : cols )
	doHideColumn( col, yn, parent );

    if ( !activeundogroup )
	odtableview_->pushUndoCommand( parent );
}


void uiTableView::setRowsVisibility( const TypeSet<int>& rowstoshow,
				     const TypeSet<int>& rowstohide )
{
    if ( rowstoshow.isEmpty() && rowstohide.isEmpty() )
	return;

    if ( !isUndoEnabled() )
    {
	for ( const auto& row : rowstoshow )
	    odtableview_->setRowHidden( row, false );

	for ( const auto& row : rowstohide )
	    odtableview_->setRowHidden( row, true );

	return;
    }

    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    auto* parent = activeundogroup ? activeundogroup
				   : new ODUndoCommand( odtableview_, nullptr );
    for ( const auto& row : rowstoshow )
	doHideRow( row, false, parent );

    for ( const auto& row : rowstohide )
	doHideRow( row, true, parent );

    if ( !activeundogroup )
	odtableview_->pushUndoCommand( parent );
}


void uiTableView::setColumnsVisibility( const TypeSet<int>& colstoshow,
					const TypeSet<int>& colstohide )
{
    if ( colstoshow.isEmpty() && colstohide.isEmpty() )
	return;

    if ( !isUndoEnabled() )
    {
	for ( const auto& col : colstoshow )
	    odtableview_->setColumnHidden( col, false );

	for ( const auto& col : colstohide )
	    odtableview_->setColumnHidden( col, true );

	return;
    }

    ODUndoCommand* activeundogroup = hp_tv.getParam(this)->activeundogroup_;
    auto* parent = activeundogroup ? activeundogroup
				   : new ODUndoCommand( odtableview_, nullptr );
    for ( const auto& col : colstoshow )
	doHideColumn( col, false, parent );

    for ( const auto& col : colstohide )
	doHideColumn( col, true, parent );

    if ( !activeundogroup )
	odtableview_->pushUndoCommand( parent );
}


void uiTableView::setHeaderVisible( OD::Orientation odor, bool yn )
{
    const Qt::Orientation orient = odor==OD::Horizontal ? Qt::Horizontal
							: Qt::Vertical;
    odtableview_->setHeaderVisible( orient, yn );
}


void uiTableView::setShowGrid( bool yn )
{
    if ( odtableview_ )
	odtableview_->setShowGrid( yn );
}


void uiTableView::setRowHeightPolicy( RowHeightPol pol )
{
    if ( pol!=Compact || !odtableview_ )
	return;

    const int texth = odtableview_->fontHeight() + 4;
    const int iconh = 16 + 4;
    odtableview_->setDefaultRowHeight( mMAX(texth,iconh) );
}


void uiTableView::setRowTextFilter( const char* txt )
{
    mDynamicCastGet(ODRowFilterProxyModel*,proxy,qproxymodel_)
    if ( !proxy )
	return;

    proxy->setRowTextFilter( txt );
}


void uiTableView::setShowCheckedOnly( bool yn )
{
    mDynamicCastGet(ODRowFilterProxyModel*,proxy,qproxymodel_)
    if ( !proxy )
	return;

    proxy->setShowCheckedOnly( yn );
}


bool uiTableView::isHeaderVisible( OD::Orientation odor ) const
{
    if ( odor == OD::Horizontal )
	return odtableview_->horizontalHeader() &&
	       odtableview_->horizontalHeader()->isVisible();

    return odtableview_->verticalHeader() &&
	       odtableview_->verticalHeader()->isVisible();
}


RowCol uiTableView::mapFromSource( const RowCol& rc ) const
{
    QModelIndex sourceidx =
	tablemodel_->getAbstractModel()->index( rc.row(), rc.col() );
    QModelIndex qmi = qproxymodel_->mapFromSource( sourceidx );
    return RowCol( qmi.row(), qmi.column() );
}


RowCol uiTableView::mapToSource( const RowCol& rc ) const
{
    QModelIndex proxyidx = qproxymodel_->index( rc.row(), rc.col() );
    QModelIndex qmi = qproxymodel_->mapToSource( proxyidx );
    return RowCol( qmi.row(), qmi.column() );
}


void uiTableView::setSelectionBehavior( SelectionBehavior sb )
{
    odtableview_->setSelectionBehavior(
		sCast(QAbstractItemView::SelectionBehavior,sCast(int,sb)) );
}


uiTableView::SelectionBehavior uiTableView::getSelectionBehavior() const
{
    QAbstractItemView::SelectionBehavior sb = odtableview_->selectionBehavior();
    return sCast(uiTableView::SelectionBehavior,sb);
}


void uiTableView::setSelectionMode( SelectionMode sm )
{
    odtableview_->setSelectionMode(
		    sCast(QAbstractItemView::SelectionMode,sCast(int,sm)) );
}


uiTableView::SelectionMode uiTableView::getSelectionMode() const
{
    QAbstractItemView::SelectionMode sm = odtableview_->selectionMode();
    return sCast(uiTableView::SelectionMode,sm);
}


void uiTableView::clearSelection()
{
    odtableview_->clearSelection();
}


int uiTableView::maxNrOfSelections() const
{
    if ( getSelectionMode()==NoSelection )
	return 0;
    if ( getSelectionMode()==SingleSelection )
	return 1;
    if ( getSelectionBehavior()==SelectRows )
	return tablemodel_->nrRows();
    if ( getSelectionBehavior()==SelectColumns )
	return tablemodel_->nrCols();

    return tablemodel_->nrRows() * tablemodel_->nrCols();
}


bool uiTableView::getSelectedRows( TypeSet<int>& rows,
				   bool mappedtosource ) const
{
    QItemSelectionModel* selmdl = odtableview_->selectionModel();
    if ( !selmdl->hasSelection() )
	return false;

    QModelIndexList selection = selmdl->selectedRows();
    for ( int idx=0; idx<selection.size(); idx++ )
    {
	const int selrow = selection[idx].row();
	if ( isRowHidden(selrow) )
	    continue;

	if ( mappedtosource )
	{
	    const RowCol rc( selrow, 0 );
	    rows += mapToSource( rc ).row();
	}
	else
	    rows += selrow;
    }

    return rows.size();
}


bool uiTableView::getSelectedColumns( TypeSet<int>& cols,
				      bool mappedtosource ) const
{
    QItemSelectionModel* selmdl = odtableview_->selectionModel();
    if ( !selmdl->hasSelection() )
	return false;

    QModelIndexList selection = selmdl->selectedColumns();
    for ( int idx=0; idx<selection.size(); idx++ )
    {
	const int selcol = selection[idx].column();
	if ( isColumnHidden(selcol) )
	    continue;

	if ( mappedtosource )
	{
	    const RowCol rc( 0, selcol );
	    cols += mapToSource( rc ).col();
	}
	else
	    cols += selcol;
    }

    return cols.size();
}


bool uiTableView::getSelectedRows( TypeSet<int>& rows ) const
{
    return getSelectedRows( rows, false );
}


bool uiTableView::getSelectedColumns( TypeSet<int>& cols ) const
{
    return getSelectedColumns( cols, false );
}


bool uiTableView::getSelectedCells( TypeSet<RowCol>& rcs,
				    bool mappedtosource ) const
{
    QItemSelectionModel* selmdl = odtableview_->selectionModel();
    if ( !selmdl->hasSelection() )
	return false;

    QModelIndexList selection = selmdl->selectedIndexes();
    for ( int idx=0; idx<selection.size(); idx++ )
    {
	const int selrow = selection[idx].row();
	const int selcol = selection[idx].column();
	if ( isRowHidden(selrow) || isColumnHidden(selcol) )
	    continue;

	const RowCol rc( selrow, selcol );
	if ( mappedtosource )
	    rcs += mapToSource( rc );
	else
	    rcs += rc;
    }

    return rcs.size();
}


void uiTableView::setSelectedCells( const TypeSet<RowCol>& rcs )
{
    QItemSelectionModel* selmdl = odtableview_->selectionModel();
    for ( const auto& rc : rcs )
    {
	const QModelIndex idx =
		tablemodel_->getAbstractModel()->index( rc.row(), rc.col() );
	selmdl->select( idx, QItemSelectionModel::Select );
    }
}


void uiTableView::setSelectedCells( const TypeSet<RowCol>& rcs,
				    bool mapfromsource )
{
    QItemSelectionModel* selmdl = odtableview_->selectionModel();
    for ( const auto& rc : rcs )
    {
	const QModelIndex sourceidx =
		tablemodel_->getAbstractModel()->index( rc.row(), rc.col() );
	if ( !mapfromsource )
	{
	    selmdl->select( sourceidx, QItemSelectionModel::Select );
	    continue;
	}

	const QModelIndex qmi = qproxymodel_->mapFromSource( sourceidx );
	selmdl->select( qmi, QItemSelectionModel::Select );
    }
}


void uiTableView::setCellSelected( const RowCol& rc, bool yn,
				   bool mapfromsource )
{
    QItemSelectionModel* selmdl = odtableview_->selectionModel();
    if ( !selmdl || !tablemodel_ )
	return;

    const QModelIndex sourceidx =
		tablemodel_->getAbstractModel()->index( rc.row(), rc.col() );
    QModelIndex idx = sourceidx;
    if ( mapfromsource )
    {
	idx = qproxymodel_->mapFromSource( sourceidx );
	if ( !idx.isValid() )
	    return;
    }

    QItemSelectionModel::SelectionFlags flags = yn
		? QItemSelectionModel::Select
		: QItemSelectionModel::Deselect;
    if ( getSelectionBehavior()==SelectRows )
	flags |= QItemSelectionModel::Rows;
    else if ( getSelectionBehavior()==SelectColumns )
	flags |= QItemSelectionModel::Columns;

    selmdl->select( idx, flags );
    if ( yn )
	selmdl->setCurrentIndex( idx, QItemSelectionModel::Current );
}


bool uiTableView::isCellSelected( const RowCol& rc, bool mapfromsource ) const
{
    const QItemSelectionModel* selmdl = odtableview_->selectionModel();
    const QAbstractItemModel* model = selmdl ? selmdl->model() : nullptr;
    if ( !model )
	return false;

    QModelIndex idx = odtableview_->rootIndex();
    idx = model->index( rc.row(), rc.col(), idx );
    return selmdl->isSelected( idx );
}


void uiTableView::selectColumn( int col )
{
    odtableview_->selectColumn( col );
}


void uiTableView::selectRow( int row )
{
    odtableview_->selectRow( row );
}


void uiTableView::removeSelection( const TypeSet<RowCol>& rcs )
{
    QItemSelectionModel* selmdl = odtableview_->selectionModel();
    if ( !selmdl->hasSelection() )
	return;

    for ( const auto& rc : rcs )
    {
	const QModelIndex idx = tablemodel_->getAbstractModel()
					   ->index( rc.row(), rc.col() );
	selmdl->select( idx, QItemSelectionModel::Deselect );
    }
}


void uiTableView::selectAll()
{
    odtableview_->selectAll();
}


void uiTableView::setColumnValueType( int col, TableModel::CellType tp,
				      char format, int precision )
{
    ODStyledItemDelegate* coldelegate = getColumnDelegate( col, tp,
							   format, precision );
    if ( coldelegate )
	odtableview_->setColumnDelegate( col, coldelegate );
}


ODStyledItemDelegate*
	uiTableView::getColumnDelegate( int col, TableModel::CellType tp,
					char format, int precision )
{
    if ( columndelegates_.validIdx(col) && columndelegates_[col] &&
	 columndelegates_[col]->cellType() == tp )
	return columndelegates_[col];

    while ( columndelegates_.size() <= col )
	columndelegates_ += nullptr;

    ODStyledItemDelegate* res = createColumnDelegate( col, tp,
						      format, precision );
    delete columndelegates_.replace( col, res );
    return res;
}


ODStyledItemDelegate*
	uiTableView::createColumnDelegate( int col, TableModel::CellType tp,
					   char format, int precision )
{
    if ( tp==TableModel::NumD || tp==TableModel::NumF )
	return new DoubleItemDelegate( tp, format, precision );
    if ( tp==TableModel::Text )
	return new TextItemDelegate;
    if ( tp==TableModel::Enum )
	return new EnumItemDelegate( tablemodel_ ? tablemodel_->getEnumDef(col)
						 : nullptr );
    if ( tp==TableModel::Color )
	return new DecorationItemDelegate;
    if ( tp==TableModel::Date )
	return new DateItemDelegate;
    if ( tp==TableModel::DateTime )
	return new DateTimeItemDelegate;

    return nullptr;
}


void uiTableView::setColumnWidth( int col, int wdth )
{
    odtableview_->setColumnWidth( col, wdth );
}


int uiTableView::columnWidth( int col ) const
{
    return odtableview_ ? odtableview_->columnWidth( col ) : 0;
}


const RowCol& uiTableView::currentCell() const
{
    return odtableview_->notifcell_;
}


void uiTableView::setCurrentCell( const RowCol& rc, bool noselection )
{
    return odtableview_->setCurrentCell( rc, noselection );
}


TableModel::CellType uiTableView::getCellType( int col ) const
{
    if ( columndelegates_.validIdx(col) && columndelegates_[col] )
	return columndelegates_[col]->cellType();

    return TableModel::Other;
}


void uiTableView::setNotifCell( const RowCol& rc )
{
    hp_tv.getParam( this )->notifcell_ = rc;
}


RowCol uiTableView::getNotifCell() const
{
    return hp_tv.getParam( this )->notifcell_;
}


void uiTableView::moveColumn( int from, int to )
{
    const QModelIndex fromidx
		= tablemodel_->getAbstractModel()->index( 0, from );
    if ( !fromidx.isValid() )
    {
	pErrMsg("Invalid \"from\" column");
	return;
    }

    const QModelIndex toidx
		= tablemodel_->getAbstractModel()->index( 0, to );
    if ( !toidx.isValid() )
    {
	pErrMsg("Invalid \"to\" column");
	return;
    }

    QHeaderView *headerView = odtableview_->horizontalHeader();
    headerView->moveSection(from,to);
}
