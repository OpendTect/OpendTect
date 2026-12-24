#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uisegycommon.h"
#include "uisegyimptype.h"

class DataClipSampler;
class uiTable;
class uiSpinBox;
class uiLineEdit;
class uiComboBox;
class uiFileInput;
class uiSEGYByteNr;
class uiSEGYImpType;
class uiHistogramDisplay;

namespace SEGY
{
    class HdrEntryKeyData;
    class ImpType;
    class LoadDef;
    class ScanInfoSet;
}


/*!\brief Displays and edits info for the read start process. */

mExpClass(uiSEGYTools) uiSEGYReadStartInfo : public uiGroup
{ mODTextTranslationClass(uiSEGYReadStartInfo);
public:

			uiSEGYReadStartInfo(uiParent*,SEGY::LoadDef&,
					const SEGY::ImpType* fixedimptyp=0);
			~uiSEGYReadStartInfo();

    void		setImpTypIdx(int,bool updnow=true);
    void		setScanInfo(const SEGY::ScanInfoSet&,int nrfiles=1);
    void		showNrSamplesSetting(bool);
    void		showZSamplingSetting(bool);
    void		setRev1Values();

    void		setLoadDefCache(const SEGY::LoadDef&);
    void		useLoadDef(); //!< when you have changed the loaddef
    void		fillLoadDef();

    void		updateZRange(const SamplingData<float>&,
				     int nrsamples,const ZDomain::Info&);

    Notifier<uiSEGYReadStartInfo> loaddefChanged;
    Notifier<uiSEGYReadStartInfo> revChanged; //!< implies loaddefChanged

    void		clearInfo();

protected:

    uiTable*		tbl_;
    uiComboBox*		revfld_;
    uiComboBox*		fmtfld_;
    uiSpinBox*		nsfld_;
    uiLineEdit*		zstartfld_;
    uiLineEdit*		srfld_;
    uiSEGYByteNr*	xcoordbytefld_			= nullptr;
    uiSEGYByteNr*	ycoordbytefld_			= nullptr;
    uiSEGYByteNr*	inlbytefld_			= nullptr;
    uiSEGYByteNr*	crlbytefld_			= nullptr;
    uiSEGYByteNr*	trcnrbytefld_			= nullptr;
    uiSEGYByteNr*	refnrbytefld_			= nullptr;
    uiSEGYByteNr*	offsetbytefld_			= nullptr;
    uiSEGYByteNr*	azimuthbytefld_			= nullptr;

    uiComboBox*		nrsampsrcfld_;
    uiComboBox*		zsampsrcfld_;
    uiComboBox*		trcnrsrcfld_			= nullptr;
    uiGroup*		trcnrgengrp_			= nullptr;
    uiLineEdit*		trcnrgenstartfld_		= nullptr;
    uiLineEdit*		trcnrgenstepfld_		= nullptr;
    uiComboBox*		psoffsrcfld_			= nullptr;
    uiGroup*		offsgengrp_			= nullptr;
    uiLineEdit*		offsgenstartfld_		= nullptr;
    uiLineEdit*		offsgenstepfld_			= nullptr;

    SEGY::LoadDef&	loaddef_;
    const SEGY::LoadDef& loaddefcache_;
    SEGY::ImpType	imptype_;
    const bool		inptypfixed_;
    int			nrrows_;
    bool		parsbeingset_			= false;
    short		nrunswappedfmts_		= 5;
    const uiString	sBytePos;

    uiString		xinfotxt_;
    uiString		yinfotxt_;
    uiString		inlinfotxt_;
    uiString		crlinfotxt_;
    uiString		trcnrinfotxt_;
    uiString		refnrinfotxt_;
    uiString		offsetinfotxt_;
    uiString		azimuthinfotxt_;

    void		mkBasicInfoFlds();
    void		manNonBasicRows();
    void		manCoordDefFlds();
    void		man2DDefFlds();
    void		man3DDefFlds();
    void		manPSDefFlds();
    void		remove2DDefFlds();
    void		remove3DDefFlds();
    void		setScanInfoTexts(const SEGY::ScanInfoSet&);
    void		updateCellTexts();
    void		setByteFldContents(const SEGY::HdrEntryKeyData&);
    bool		hasRev1Value(const uiSEGYByteNr*) const;
    bool		isRevItem(int revfldidx) const;
    void		updateByteFldModes();
    void		parChanged(bool);

    void		clearTable();
    void		removeFromTable(uiObject*);
    void		removeFromTable(uiGroup*);

    bool		isVSP() const		{ return imptype_.isVSP(); }
    void		setCellTxt(int col,int row,const uiString&);

    void		revChg(CallBacker*);
    void		parChg(CallBacker*);

};
