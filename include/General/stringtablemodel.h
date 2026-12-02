#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "tablemodel.h"
#include "callback.h"
#include "bufstringset.h"
#include "manobjectset.h"
#include "stringview.h"
#include "typeset.h"
#include "uistring.h"
#include "uistrings.h"


/*!\brief One snapshot of the strings a StringTableModel shows.

  Leave a list empty for the default. types_ empty means every column is
  Text. A shorter types_ list leaves the remaining columns as Text. A
  DateTime cell is an ISO-8601 string such as "2026-11-23T09:22:00".
  icons_ empty means no icon on the left of the first column.
  secondaryicons_ empty means no secondary icon on the first column. An empty
  name in either list draws nothing for that row. tooltips_ empty, or an
  empty string, leaves that row without a tooltip on the first column.
  rowcolors_ empty, or OD::Color::NoColor(), leaves the view background.
  rowlabels_ empty, or an empty string, makes that row's header row+1.

  rows_ owns its sets. The model takes them. Do not put pointers into
  the source object in rows_.

  A source that leaves a list empty keeps the previous behavior.

*/

mClass(General) StringTableContents
{
public:
    BufferStringSet			columns_;
    TypeSet<TableModel::CellType>	types_;
    ManagedObjectSet<BufferStringSet>	rows_;
    BufferStringSet			icons_;
    BufferStringSet			secondaryicons_;
    BufferStringSet			tooltips_;
    TypeSet<OD::Color>			rowcolors_;
    BufferStringSet			rowlabels_;
};


/*!\brief TableModel of string rows copied from a domain object T.

  T is the source of truth. It is not a TableModel. This class keeps an
  owning cache of one BufferStringSet per row and answers the view from
  that cache.

  T must publicly inherit CallBacker and provide these members. The names
  are fixed. A missing or mismatched member fails when the template is
  instantiated, at the call inside this header.

  void fillStringTable( StringTableContents& ) const;
      Fill one snapshot. The contents are empty on entry. Do not fire
      stringTableChanged from this function.

  Notifier<T> stringTableChanged;
      Construct it with this. Fire it after the data shown in the table
      changes. The model then copies the snapshot again. T must outlive
      the model. Do not delete T.

  Cells are read-only. Call setBaseData before the model is given to a
  view. The view reads the column count and column types at that moment.

  A DateTime column reports DateTime. The view then installs the date-time
  delegate, and the model parses the ISO string into a QDateTime. Every
  other column reports Color, so the color delegate paints the row
  background and any icon.

*/


template <class T>
mClass(General) StringTableModel : public TableModel, public CallBacker
{
public:
			StringTableModel();
			~StringTableModel();
			mOD_DisableCopy(StringTableModel)

    void		setBaseData(T*);
    T*			baseData()		{ return basedata_; }
    const T*		baseData() const	{ return basedata_; }

    void		pullRows();
    bool		nameOnly() const;
    void		hideUniformIcons(bool yn);

protected:
    int			nrRows() const override;
    int			nrCols() const override;
    int			flags(int row,int col) const override;
    void		setCellData(int row,int col,const CellData&) override;
    CellData		getCellData(int row,int col) const override;
    uiString		headerText(int rowcol,OD::Orientation) const override;
    CellType		getColumnCellType(int col) const override;
    OD::Color		cellColor(int row,int col) const override;
    OD::Color		textColor(int row,int col) const override;
    PixmapDesc		pixmap(int row,int col) const override;
    uiString		tooltip(int row,int col) const override;
    static PixmapDesc	provideSecondaryPixmap(const TableModel&,int,int);

    void		modelChangeCB(CallBacker*);
    void		unsetBaseData();
    int			nrDataCols() const;
    bool		uniformIcons() const;

    T*					basedata_		= nullptr;
    ManagedObjectSet<BufferStringSet>	rows_;
    BufferStringSet			collabels_;
    BufferStringSet			rowlabels_;
    BufferStringSet			iconnames_;
    BufferStringSet			secondaryiconnames_;
    BufferStringSet			tooltips_;
    TypeSet<int>			coltypes_;
    TypeSet<OD::Color>			rowcolors_;
    bool				hideuniformicons_	= false;
    bool				skipicons_		= false;
};


template <class T> inline
StringTableModel<T>::StringTableModel()
    : TableModel()
{
    setSecondaryPixmapFn( &StringTableModel<T>::provideSecondaryPixmap );
}


template <class T> inline
StringTableModel<T>::~StringTableModel()
{
    detachAllNotifiers();
    unsetBaseData();
}


template <class T> inline
void StringTableModel<T>::unsetBaseData()
{
    if ( basedata_ )
	mDetachCB( basedata_->stringTableChanged,
		   StringTableModel::modelChangeCB );

    basedata_ = nullptr;
}


template <class T> inline
void StringTableModel<T>::setBaseData( T* data )
{
    unsetBaseData();
    basedata_ = data;
    if ( basedata_ )
	mAttachCB( basedata_->stringTableChanged,
		   StringTableModel::modelChangeCB );

    pullRows();
}


template <class T> inline
void StringTableModel<T>::pullRows()
{
    beginReset();
    rows_.setEmpty();
    collabels_.setEmpty();
    rowlabels_.setEmpty();
    iconnames_.setEmpty();
    secondaryiconnames_.setEmpty();
    tooltips_.setEmpty();
    coltypes_.setEmpty();
    rowcolors_.setEmpty();
    skipicons_ = false;
    if ( basedata_ )
    {
	StringTableContents contents;
	basedata_->fillStringTable( contents );
	collabels_ = contents.columns_;
	rowlabels_ = contents.rowlabels_;
	iconnames_ = contents.icons_;
	secondaryiconnames_ = contents.secondaryicons_;
	tooltips_ = contents.tooltips_;
	rowcolors_ = contents.rowcolors_;
	while ( !contents.rows_.isEmpty() )
	    rows_.add( contents.rows_.removeAndTake(0) );

	const int nrdata = nrDataCols();
	for ( int idx=0; idx<nrdata; idx++ )
	{
	    const CellType tp = contents.types_.validIdx(idx)
				? contents.types_[idx] : Text;
	    coltypes_ += sCast(int,tp);
	}

	if ( hideuniformicons_ )
	    skipicons_ = uniformIcons();
    }

    endReset();
}


template <class T> inline
void StringTableModel<T>::hideUniformIcons( bool yn )
{
    if ( hideuniformicons_ == yn )
	return;

    hideuniformicons_ = yn;
    if ( basedata_ )
	pullRows();
}


template <class T> inline
bool StringTableModel<T>::uniformIcons() const
{
    int nricons = rows_.size();
    if ( iconnames_.size() > nricons )
	nricons = iconnames_.size();

    if ( nricons < 1 )
	return false;

    const StringView first( iconnames_.validIdx(0)
			     ? iconnames_.get(0).buf() : "" );
    for ( int idx=1; idx<nricons; idx++ )
    {
	const StringView cur( iconnames_.validIdx(idx)
			       ? iconnames_.get(idx).buf() : "" );
	if ( cur != first )
	    return false;
    }

    return true;
}


template <class T> inline
void StringTableModel<T>::modelChangeCB( CallBacker* )
{
    pullRows();
}


template <class T> inline
int StringTableModel<T>::nrRows() const
{
    return rows_.size();
}


template <class T> inline
int StringTableModel<T>::nrDataCols() const
{
    int nrcols = collabels_.size();
    for ( int idx=0; idx<rows_.size(); idx++ )
    {
	const BufferStringSet* row = rows_.get( idx );
	if ( row && row->size()>nrcols )
	    nrcols = row->size();
    }

    return nrcols;
}


template <class T> inline
int StringTableModel<T>::nrCols() const
{
    return nrDataCols();
}


template <class T> inline
int StringTableModel<T>::flags( int, int col ) const
{
    int fl = ItemSelectable | ItemEnabled;
    if ( isRowCheckable() && col==0 )
	fl |= TableModel::ItemIsUserCheckable;

    return fl;
}


template <class T> inline
OD::Color StringTableModel<T>::textColor( int row, int col ) const
{
    return TableModel::textColor( row, col );
}


template <class T> inline
uiString StringTableModel<T>::tooltip( int row, int col ) const
{
    if ( col==0 && tooltips_.validIdx(row) &&
	 !tooltips_.get(row).isEmpty() )
	return toUiString( tooltips_.get(row).buf() );

    return TableModel::tooltip( row, col );
}


template <class T> inline
void StringTableModel<T>::setCellData( int, int, const CellData& )
{}


template <class T> inline
TableModel::CellData StringTableModel<T>::getCellData( int row, int col ) const
{
    if ( !rows_.validIdx(row) )
	return CellData();

    const BufferStringSet* cells = rows_.get( row );
    if ( !cells || col<0 || !cells->validIdx(col) )
	return CellData();

    const StringView txt( cells->get(col).buf() );
    if ( getColumnCellType(col) == DateTime )
    {
	CellData cd;
	if ( !txt.isEmpty() )
	    cd.setISODateTime( txt.buf() );

	return cd;
    }

    return CellData( txt.buf() );
}


template <class T> inline
uiString StringTableModel<T>::headerText( int rowcol,
					   OD::Orientation orient ) const
{
    if ( orient == OD::Horizontal )
    {
	if ( collabels_.validIdx(rowcol) )
	    return toUiString( collabels_.get(rowcol) );

	return uiString::empty();
    }

    if ( rowlabels_.validIdx(rowcol) && !rowlabels_.get(rowcol).isEmpty() )
	return toUiString( rowlabels_.get(rowcol) );

    return toUiString( rowcol + 1 );
}


template <class T> inline
TableModel::CellType StringTableModel<T>::getColumnCellType( int col ) const
{
    if ( col>=0 && coltypes_.validIdx(col) &&
	 sCast(CellType,coltypes_[col])==DateTime )
	return DateTime;

    return Color;
}


template <class T> inline
bool StringTableModel<T>::nameOnly() const
{
    if ( nrCols()!=1 )
	return false;

    return headerText(0,OD::Horizontal).getString() ==
	   uiStrings::sName().getString();
}


template <class T> inline
OD::Color StringTableModel<T>::cellColor( int row, int col ) const
{
    if ( nameOnly() )
	return OD::Color::NoColor();

    if ( rowcolors_.validIdx(row) &&
	 rowcolors_[row] != OD::Color::NoColor() )
	return rowcolors_[row];

    return OD::Color::NoColor();
}


template <class T> inline
PixmapDesc StringTableModel<T>::pixmap( int row, int col ) const
{
    if ( skipicons_ || col != 0 )
	return PixmapDesc();

    if ( !iconnames_.validIdx(row) || iconnames_.get(row).isEmpty() )
	return PixmapDesc();

    return PixmapDesc( iconnames_.get(row).buf(), 0, 0, OD::Color::NoColor() );
}


template <class T> inline
PixmapDesc StringTableModel<T>::provideSecondaryPixmap( const TableModel& mdl,
							int row, int col )
{
    if ( col != 0 )
	return PixmapDesc();

    const auto& self = sCast(const StringTableModel<T>&,mdl);
    if ( !self.secondaryiconnames_.validIdx(row) ||
	 self.secondaryiconnames_.get(row).isEmpty() )
	return PixmapDesc();

    return PixmapDesc( self.secondaryiconnames_.get(row).buf(), 0, 0,
		       OD::Color::NoColor() );
}
