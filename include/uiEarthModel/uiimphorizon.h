#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "uiearthmodelmod.h"
#include "uidialog.h"
#include "uigroup.h"

#include "factory.h"

#include "emhorizon3d.h"

class Array2DInterpol;
class BinIDValueSet;
class BufferStringSet;
class HorizonScanner;

class uiCheckBox;
class uiColorInput;
class uiFileInput;
class uiGenInput;
class uiIOObjSel;
class uiListBox;
class uiPosSubSel;
class uiPushButton;
class uiScaler;
class uiStratLevelSel;
class uiTableImpDataSel;
class uiUnitSel;
namespace Coords { class uiCoordSystemSel; }
namespace Table { class FormatDesc; }
namespace ZDomain { class Info; }


/*! \brief Base class for 3D Horizon Import GUI */

mExpClass(uiEarthModel) uiHorizon3DImportGroup : public uiGroup
{
mODTextTranslationClass(uiImpHorizon3DGroup)
public:
			mDefineFactory1ParamInClass(uiHorizon3DImportGroup,
						    uiParent*,factory);

			~uiHorizon3DImportGroup();

    virtual bool	init();

    virtual bool	doImport(bool dodisplay)			= 0;
    virtual bool	triggerImportReady() const			= 0;
    virtual TypeSet<MultiID> storedIDs() const				= 0;

protected:
			uiHorizon3DImportGroup(uiParent*);

    bool		importready_					= false;
};


/*! \brief Dialog for Horizon Import */

mExpClass(uiEarthModel) uiImportHorizon : public uiDialog
{ mODTextTranslationClass(uiImportHorizon);
public:
			uiImportHorizon(uiParent*,bool);
			~uiImportHorizon();

    MultiID		getSelID(bool noerror=false) const;

    Notifier<uiImportHorizon>	importReady;

protected:

    uiFileInput*	inpfld_;
    uiPushButton*	scanbut_;
    uiListBox*		attrlistfld_;
    uiPosSubSel*	subselfld_;
    uiGenInput*		filludffld_			= nullptr;
    uiPushButton*	interpolparbut_;
    Array2DInterpol*	interpol_			= nullptr;
    uiTableImpDataSel*	dataselfld_;
    uiColorInput*	colbut_				= nullptr;
    uiStratLevelSel*	stratlvlfld_			= nullptr;
    uiIOObjSel*		outputfld_;

    uiGenInput*		zdomainfld_				= nullptr;

    bool		acceptOK(CallBacker*) override;
    void		descChg(CallBacker*);
    void		inputChgd(CallBacker*);
    void		addAttribCB(CallBacker*);
    void		rmAttribCB(CallBacker*);
    void		clearListCB(CallBacker*);
    void		scanPush(CallBacker*);
    void		fillUdfSel(CallBacker*);
    void		stratLvlChg(CallBacker*);
    void		interpolSettingsCB(CallBacker*);
    void		zDomainCB(CallBacker*);

    bool		getFileNames(BufferStringSet&) const;
    bool		checkInpFlds();
    bool		doScan();
    bool		fillUdfs(ObjectSet<BinIDValueSet>&);

    RefMan<EM::Horizon3D>	doImport();
    RefMan<EM::Horizon3D>	createHor() const;
    RefMan<EM::Horizon3D>	loadHor();


    Table::FormatDesc&	fd_;
    HorizonScanner*	scanner_			= nullptr;
    bool		isgeom_;

private:
    uiString			goOnMsg();
    const ZDomain::Info&	zDomain() const;

};


mExpClass(uiEarthModel) uiImpHorFromZMap final : public uiDialog
{ mODTextTranslationClass(uiImpHorFromZMap);
public:
				uiImpHorFromZMap(uiParent*);
				~uiImpHorFromZMap();

    MultiID			getSelID(bool noerror=false) const;

    Notifier<uiImpHorFromZMap>	importReady;

protected:

    uiFileInput*		inpfld_;
    Coords::uiCoordSystemSel*	crsfld_		    = nullptr;
    uiUnitSel*			unitfld_;
    uiIOObjSel*			outputfld_;

    bool			acceptOK(CallBacker*) override;
    void			inputChgd(CallBacker*);
    RefMan<EM::Horizon3D>	createHor() const;
};
