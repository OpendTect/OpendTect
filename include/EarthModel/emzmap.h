#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "earthmodelmod.h"

#include "coordsystem.h"
#include "executor.h"
#include "trckeysampling.h"

class UnitOfMeasure;
template<class T> class Array2D;
namespace PosInfo { class Detector; }

namespace EM
{

mExpClass(EarthModel) ZMapImporter : public Executor
{ mODTextTranslationClass(ZMapImporter)
public:
			ZMapImporter(const char* fnm);
			~ZMapImporter();

    void		setUseForSIP(bool);

    od_int64		nrDone() const override		{ return nrdone_; }
    od_int64		totalNr() const override	{ return totalnr_; }
    uiString		uiMessage() const override	{ return msg_; }
    uiString		uiNrDoneText() const override	{ return nrdonetxt_; }

    void		setCoordSystem(const Coords::CoordSystem*);
    void		setUOM(const UnitOfMeasure*);
    void		setToUOM(const UnitOfMeasure*);

    const Array2D<float>* data() const			{ return data_; }
    Array2D<float>*	data()				{ return data_; }

    Coord		minCoord() const;
    Coord		maxCoord() const;
    Coord		step() const;
    TrcKeySampling	sampling() const;

    int			nrRows() const			{ return nrrows_; }
    int			nrCols() const			{ return nrcols_; }

    const PosInfo::Detector& detector() const		{ return *posdetector_;}

protected:

    bool		initHeader();
    void		applyCRS();
    int			nextStep() override;

    od_int64		nrdone_		= 0;
    od_int64		totalnr_	= 0;
    uiString		msg_;
    uiString		nrdonetxt_;

    Array2D<float>*	data_		= nullptr;
    BufferString	fnm_;
    bool		initdone_	= false;
    od_istream*		istrm_		= nullptr;
    ConstRefMan<Coords::CoordSystem> coordsystem_;
    UnitOfMeasure*	uom_		= nullptr;
    PosInfo::Detector*	posdetector_;

    // header line 1
    int			nrnodesperline_	= 0;

    // header line 2
    int			nrchars_	= 0;
    float		undefval_	= -999.f;
    BufferString	undeftxt_;
    int			nrdec_		= 0;
    int			firstcol_	= 0;

    // header line 3
    int			nrrows_		= 0;
    int			nrcols_		= 0;
    double		xmin_		= 0.;
    double		xmax_		= 0.;
    double		ymin_		= 0.;
    double		ymax_		= 0.;

    // derived
    double		dx_		= 0.;
    double		dy_		= 0.;

    // Coords in survey's CRS
    Coord		mincrd_;
    Coord		maxcrd_;
};

} // namespace EM
