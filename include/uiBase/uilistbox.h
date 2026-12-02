#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uibasemod.h"
#include "uigroup.h"
#include "uistrings.h"
#include "keyenum.h"
#include "draw.h"

class BufferStringSet;
class uiCheckBox;
class uiLabel;
class uiListBoxBody;
class uiMenu;
class uiString;
class uiToolButton;

mFDQtclass(QListWidgetItem)



/*!\brief List Box.

  The size of the box is determined automatically (prefNrLines=0) but can be
  overruled by setNrLines().

  If the user can select multiple items, then there is a difference between
  selected and current item. In the old (Windows) style, you got something that
  resembles having many current items. Two main problems make us want to phase
  out this style:
  * The fact that the user can in fact choose multiple items is visually hidden,
  * In many styles you don't know what the current item is after selecting
    blocks
  Especially the first problem is a big thing.

  New style multi-select works with a check boxes in front of each item. This
  delivers a challenge because what if the current item is not checked?

  This is the basis for the 'chosen' concept, which works in both single- and
  multi-selection modes. In multi-selection, an item is chosen if it is
  checked. If no box is checked, then you can have the listbox report the
  current item as the chosen item. To switch this off, tell the listbox that
  no chosen is a valid thing, i.e. pick the ZeroOrMore mode.

  Lastly, you can have some of the items marked. This will be done by
  surrounding the item with curly braces, like: '{the item}'. This will not
  affect selection/checked/chosen status.

*/
mExpClass(uiBase) uiListBoxObj : public uiObject
{
public:
			uiListBoxObj(uiParent*,const char* nm,OD::ChoiceMode);
			~uiListBoxObj();
			mOD_DisableCopy(uiListBoxObj)

    uiListBoxBody&	body()		{ return *body_; }

private:
    uiListBoxBody*	body_;
    uiListBoxBody&	mkbody(uiParent*,const char*,OD::ChoiceMode);
};



mExpClass(uiBase) uiListBox : public uiGroup
{ mODTextTranslationClass(uiListBox)
friend class i_listMessenger;
friend class uiListBoxBody;
public:
    enum LblPos		{ LeftTop, RightTop, LeftMid, RightMid,
			  AboveLeft, AboveMid, AboveRight,
			  BelowLeft, BelowMid, BelowRight };

    enum DecorationType	{ Pixmap, Star, Legacy, Invisible, None };

    enum DecorationPos	{ Left, Right };

    mExpClass(uiBase) Setup
    {
    public:
			Setup(OD::ChoiceMode icm=OD::ChooseOnlyOne,
			      const uiString& l=uiStrings::sEmptyString(),
			      uiListBox::LblPos lp=uiListBox::LeftTop)
			    : lbl_(l)
			    , cm_(icm)
			    , prefnrlines_(0)
			    , prefwidth_(0)
			    , lblpos_(lp)
			    {}
			~Setup()
			{}

	mDefSetupMemb(uiString,lbl)
	mDefSetupMemb(OD::ChoiceMode,cm)
	mDefSetupMemb(int,prefnrlines)
	mDefSetupMemb(int,prefwidth)
	mDefSetupMemb(uiListBox::LblPos,lblpos)
    };

			uiListBox(uiParent*,const char* nm,
				  OD::ChoiceMode cm=OD::ChooseOnlyOne);
			uiListBox(uiParent*,const Setup&,const char* nm);
			uiListBox(uiParent*,const uiString& lbl,
				  OD::ChoiceMode cm=OD::ChooseOnlyOne,
				  uiListBox::LblPos lp=uiListBox::LeftTop,
				  const char* nm="listbox");
    virtual		~uiListBox();
			mOD_DisableCopy(uiListBox)

    uiListBoxObj*	box()				{ return lb_; }
    uiGroup*		checkGroup()			{ return checkgrp_; }
    uiCheckBox*		primaryCheckBox()		{ return cb_; }
    void		setPrimaryCheckBox(bool yn);
    int			nrLabels() const		{ return lbls_.size(); }
    uiLabel*		label( int nr=0 )		{ return lbls_[nr]; }
    void		setLabelText(const uiString&,int nr=0);
    void		addLabel(const uiString&,LblPos);

    inline OD::ChoiceMode choiceMode() const	{ return choicemode_; }
    inline bool		isMultiChoice() const
					{ return ::isMultiChoice(choicemode_); }
    void		setChoiceMode(OD::ChoiceMode);
    void		setMultiChoice(bool yn=true);
    void		setAllowNoneChosen(bool);
    void		setNotSelectable();

    int			size() const;
    inline bool		isEmpty() const		{ return size() == 0; }
    bool		validIdx(int) const;
    bool		isPresent(const char*) const;
    int			maxNrOfChoices() const;

    Alignment::HPos	alignment() const	{ return alignment_; }
    void		setAlignment(Alignment::HPos);
    void		setNrLines(int);
    void		setFieldWidth(int);
    void		setHSzPol(uiObject::SzPolicy);
    void		setVSzPol(uiObject::SzPolicy);

    void		setEmpty();
    void		removeItem(int);
    void		removeItem(const char*);
    void		removeItem( const StringView& fs )
						{ removeItem( fs.str() ); }
    void		setAllowDuplicates(bool yn);
    void		addItem(const uiString&,bool marked=false,int id=-1);
    void		addItem(const uiString&,const uiPixmap&,int id=-1);
    void		addItem(const uiString&,const OD::Color&,int id=-1);
    void		addItem( const char* str, bool marked=false, int id=-1 )
				{ addItem( toUiString(str), marked, id ); }
    void		addItems(const char**);
    void		addItems(const BufferStringSet&);
    void		addItems(const uiStringSet&);
    void		insertItem(const uiString&,int idx=-1,
				   bool marked=false,int id=-1);
    void		insertItem(const uiString&,const uiPixmap&,
				   int idx=-1,int id=-1);
    void		insertItem(const uiString&,const OD::Color&,
				   int idx=-1,int id=-1);
    void		setPixmap(int,const OD::Color&,DecorationPos=Left);
    void		setPixmap(int,const uiPixmap&,DecorationPos=Left);
    void		setIcon(int,const char* icon_identifier);
    void		setColor(int,const OD::Color&);
    void		setDefaultColor(int);
    OD::Color		getColor(int) const;
    void		setBold(int,bool);

    void		sortItems(bool asc=true);

    int			indexOf(const char*) const;	//!< First match
    const char*		textOfItem(int) const;
    void		setItemText(int,const uiString&);
    void		setItemText( int idx, const char* txt )
			{ setItemText( idx, toUiString(txt) ); }
    void		getItems(BufferStringSet&) const;

    int			currentItem() const;
    const char*		getText() const	 { return textOfItem(currentItem()); }
    void		setCurrentItem(int);
    void		setCurrentItem(const char*);	//!< First match
    void		setCurrentItem( const StringView& fs )
						{ setCurrentItem( fs.str() ); }
    void		setItemSelectable(int,bool);

    int			nrChosen() const;
    bool		isChoosable(int) const;
    bool		isChosen(int) const;
    int			firstChosen() const;
    int			nextChosen(int prev=-1) const;
    void		getChosen(BufferStringSet&) const;
    void		getChosen(TypeSet<int>&) const;
    void		setChoosable(int,bool yn);
    void		setChosen(int,bool yn=true);
    void		setChosen(Interval<int>,bool yn=true);
    void		chooseAll(bool yn=true);
    void		setChosen(const BufferStringSet&);
    void		setChosen(const TypeSet<int>&);

    void		displayItem(int, bool);

    bool		isMarked(int) const;
    void		setMarked(int,DecorationType markingop=Legacy);

    void		setItemID(int idx,int id);
    int			currentItemID() const;
    int			getItemID(int idx) const;
    int			getItemIdx(int id) const;	//!< First match

    void		scrollToTop();
    void		scrollToBottom();
    bool		handleLongTabletPress();
    void		disableRightClick(bool yn);
    void		blockScrolling(bool yn) { scrollingblocked_ = yn; }

    void		setDragEnabled(bool);
    bool		dragEnabled() const;

    Notifier<uiListBox> selectionChanged;
    CNotifier<uiListBox,int> itemChosen; /*< if itmidx==-1, many items were
						chosen at once */
    Notifier<uiListBox> doubleClicked;
    Notifier<uiListBox> rightButtonClicked;
    Notifier<uiListBox> leftButtonClicked;
    Notifier<uiListBox> deleteButtonPressed;
    Notifier<uiListBox> checkAllClicked;

    void		offerReadWriteSelection(const CallBack& readcb,
						const CallBack& writecb);

    void		resizeToContents(int minw=-1,int maxw=-1,
					 int minh=-1,int maxh=-1);
    void		resizeWidthToContents(int minw=-1,int maxw=-1);
    void		resizeHeightToContents(int minh=-1,int maxh=-1);

private:

    void		translateText() override;

    OD::ChoiceMode	choicemode_;
    Alignment::HPos	alignment_		= Alignment::Left;
    bool		allowduplicates_	= true;
    uiMenu&		rightclickmnu_;
    mutable BufferString rettxt_;
    OD::ButtonState	buttonstate_		= OD::NoButton;
    uiToolButton*	openbut_		= nullptr;
    uiToolButton*	savebut_		= nullptr;
    CallBack		opencb_;
    CallBack		savecb_;
    bool		scrollingblocked_	= false;
    bool		allshown_		= true;
    bool		bulkcheckchg_		= false;

    void		updateReadWriteButtonState();
    void		menuCB(CallBacker*);
    void		checkAllClickedCB(CallBacker*);
    void		invertSelectionCB(CallBacker*);
    void		showCheckedOnlyCB(CallBacker*);
    void		updateStateCB(CallBacker*);
    void		retrieveCB(CallBacker*);
    void		saveCB(CallBacker*);
    void		handleCheckChange(mQtclass(QListWidgetItem*));
    void		usrChooseAll(bool yn=true);

    bool		isNone() const	{ return choicemode_ == OD::ChooseNone;}
    int			optimumFieldWidth(int minwdth=20,int maxwdth=40) const;
    static int		cDefNrLines();		//!< == 7

    void		updateFields2ChoiceMode();
    void		initNewItem(int);
    void		setItemCheckable(int,bool);

    void		setItemsCheckable( bool yn )	{ setMultiChoice(yn); }
    void		setAllItemsChecked(bool);
    void		setItemChecked(int,bool);
    void		setItemChecked(const char*,bool);
    bool		isItemChecked(const char*) const;
    bool		hasCheckedItems() const;
    int			nrChecked() const;
    void		setCheckedItems(const BufferStringSet&);
    void		setCheckedItems(const TypeSet<int>&);
    void		getCheckedItems(BufferStringSet&) const;
    void		getCheckedItems(TypeSet<int>&) const;
    void		setMarked(int,bool);
    BufferString	getUnmarkedText(int) const;
			//!> Gives clean text of marked object
    DecorationType	getDecorationType(int) const;
    void		removePixmap(int);

protected:
    uiListBoxObj*	lb_;
    ObjectSet<uiLabel>	lbls_;
    uiGroup*		checkgrp_;
    uiCheckBox*		cb_;

    void		mkLabel(const uiString&,LblPos);
    void		mkCheckGroup();
    void		checkCB(CallBacker*);
    void		updateCheckState();
    void		addItemNoUpdate(const uiString&,bool marked=false,
								    int id=-1);

public:
			//!To be called by CmdDriver only, not for casual use.
    bool		isItemChecked(int) const;

// Deprecated. Don't use in new code
			uiListBox(uiParent*,const BufferStringSet&,
				  const char* nm=0);
			uiListBox(uiParent*,const BufferStringSet&,
				  const char* nm,OD::ChoiceMode cm,
				  int prefNrLines=0,int prefFieldWidth=0);
			uiListBox(uiParent*,const uiStringSet&,
				  const char* nm,OD::ChoiceMode cm,
				  int prefNrLines=0,int prefFieldWidth=0);

    mDeprecated("Use primaryCheckBox()")
    uiCheckBox*		masterCheckBox()		{ return cb_; }
};


/*!\brief uiLabeledListBox.
 * Deprecated. Don't use in new code
*/
mExpClass(uiBase) uiLabeledListBox : public uiListBox
{
public:

    enum LblPos		{ LeftTop, RightTop, LeftMid, RightMid,
			  AboveLeft, AboveMid, AboveRight,
			  BelowLeft, BelowMid, BelowRight };

mDeprecated("Use uiListBox")
			uiLabeledListBox(uiParent*,const uiString& lbltxt);
mDeprecated("Use uiListBox")
			uiLabeledListBox(uiParent*,const uiString& lbltxt,
				     OD::ChoiceMode,LblPos p=LeftMid);
mDeprecated("Use uiListBox")
			uiLabeledListBox(uiParent*,const BufferStringSet&,
				     const uiString& lbltxt,
				     OD::ChoiceMode,LblPos p=LeftMid);
			~uiLabeledListBox();

    uiListBox*		box()				{ return this; }

protected:

};
