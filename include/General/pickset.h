#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "generalmod.h"

#include "draw.h"
#include "enums.h"
#include "picklocation.h"
#include "sharedobject.h"
#include "tableascio.h"
#include "trckey.h"

template <class T> class ODPolygon;

class DataPointSet;
class TrcKeyZSampling;
class UnitOfMeasure;
class uiComboBox;


namespace Pick
{

/*!\brief Set of picks with something in common */

mExpClass(General) Set : public SharedObject
{
public:
    enum class Connection   { None, Open, Close };
			    mDeclareEnumUtils(Connection)

			Set(const char* nm=nullptr,bool ispolygon=false);
			Set(const Set&);

    Set&		operator =(const Set&);

    class PolyDisp;

    mExpClass(General) Disp
    {
    public:
			virtual ~Disp();

	virtual bool	operator==(const Disp&) const;
	virtual bool	operator!=(const Disp&) const;
	virtual bool	is2D() const				= 0;
	virtual OD::Color color() const				= 0;
	virtual int	size() const				= 0;
	virtual int	type() const				= 0;

	PolyDisp*	polyDisp();
	const PolyDisp* polyDisp() const;

    protected:
			Disp(bool ispolygon);

	PolyDisp*	polydisp_				= nullptr;
	bool		ispolygon_				= true;

    public:

	void		convertToPolygon();
	void		convertToPointSet();

	mDeprecated("Use PolyDisp")
	OD::Color	fillcolor_			= OD::Color::NoColor();
	mDeprecated("Use PolyDisp")
	bool		dofill_				= false;    //!< Fill?
	mDeprecated("Use PolyDisp")
	OD::LineStyle	linestyle_;				//!< line type
	mDeprecated("Use PolyDisp")
	Connection	connect_			= Connection::None;
	mDeprecated("Use markerstyle_")
	OD::Color	color_		= OD::Color::NoColor();
	mDeprecated("Use markerstyle_")
	int		pixsize_	= 3;		//!< size in pixels
	mDeprecated("Use markerstyle_")
	int		markertype_	= 3;

    };

    mExpClass(General) Disp3D : public Disp
    {
    public:
			Disp3D(bool ispolygon);
			~Disp3D();

	MarkerStyle3D	markerstyle_;

	bool		operator=(const Disp3D&);
	bool		operator==(const Disp&) const override;
	bool		operator!=(const Disp&) const override;
	OD::Color	color() const override	{ return markerstyle_.color_; }
	int		size() const override	{ return markerstyle_.size_; }
	int		type() const override;
	bool		is2D() const override	{ return false; }
    };

    mExpClass(General) Disp2D : public Disp
    {
    public:
			Disp2D(bool ispolygon);
			~Disp2D();

	MarkerStyle2D	markerstyle_;

	bool		operator=(const Disp2D&);
	bool		operator==(const Disp&) const override;
	bool		operator!=(const Disp&) const override;
	OD::Color	color() const override	{ return markerstyle_.color_; }
	int		size() const override	{ return markerstyle_.size_; }
	int		type() const override;
	bool		is2D() const override	{ return true; }
    };

    mExpClass(General) PolyDisp
    {
    public:
	OD::LineStyle	linestyle_;				//!< line type
	Connection	connect_			= Connection::None;
	//!< surface color
	OD::Color	fillcolor_			= OD::Color::NoColor();
	bool		dofill_				= false;    //!< Fill?
    };

    int			add(const Location&);
    int			add(const Coord3&);
    int			add(const Coord&,float z);
    void		set(int idx,const Location&);
    void		setPos(int idx,const Coord&);
    void		setPos(int idx,const Coord3&);
    void		setZ(int idx,float z);
    void		setDir(int idx,const Sphere&);
    void		setDip(int idx,float inldip,float crldip);
    void		setKeyedText(int idx,const char* key,const char* txt);
    void		insert(int idx,const Location&);
    void		remove(int idx);
    const Location&	get(int idx) const;
    const Coord3&	getPos(int idx) const;
    float		getZ(int idx) const;
    int			size() const		{ return locations_.size(); }
    bool		isEmpty() const		{ return locations_.isEmpty(); }
    void		setEmpty();
    bool		validIdx(int idx) const;
    bool		setCapacity(int sz);
    bool		setSize(int,const Coord3& defval=Coord3::udf());
    bool		append(const Pick::Set&);
    const TypeSet<Location>& locations() const		{ return locations_; }
    void		getLocations(TypeSet<Coord3>&,int setidx=0) const;

    Disp3D&		disp3d();
    const Disp3D&	disp3d() const;
    Disp2D&		disp2d();
    const Disp2D&	disp2d() const;

    IOPar&		pars_;
    bool		is2D() const;
			//!< default is 3D
    OD::GeomSystem	geomSystem() const;
			//!< pre-6.0.1 sets will return the survID of first loc
    const ZDomain::Info& zDomain() const;
    bool		zIsTime() const;
    bool		zInMeter() const;
    bool		zInFeet() const;
    const UnitOfMeasure* zUnit() const;
    Set&		setZDomain(const ZDomain::Info&);

    bool		isPolygon() const;
    void		getPolygon(ODPolygon<double>&,int idx=0) const;
    float		getXYArea(int idx=0) const;
			//!<Only for closed polygons. Returns in (XYUnit)^2.
    int			find(const TrcKey&) const;
    int			nearestLocation(const Coord&) const;
    int			nearestLocation(const Coord3&,bool ignorez=false) const;
    void		getBoundingBox(TrcKeyZSampling&) const;
    bool		fillDataPointSet(DataPointSet&) const;

    static const char*	sKeyMarkerType()	{ return "Marker Type"; }
    static const char*	sKeyFillColor()		{ return "Surface Color"; }
    static const char*	sKeyFill()		{ return "Fill"; }
    static const char*	sKeyConnect()		{ return "Connect"; }

    void		fillPar(IOPar&) const;
    bool		usePar(const IOPar&);
    void		fillDisplayPars(IOPar&) const;
    bool		useDisplayPars(const IOPar&);
    bool		writeDisplayPars() const;
    void		setDefaultDispPars(bool ispolygon);

    void		removeSingleWithUndo(int);
    void		insertWithUndo(int,const Pick::Location&);
    void		appendWithUndo(const Pick::Location&);
    void		moveWithUndo(int,const Pick::Location&,
					const Pick::Location&);

    void		bulkAppendWithUndo(const TypeSet<Pick::Location>&,
					   const TypeSet<int>& indexes);
    void		bulkRemoveWithUndo(const TypeSet<Pick::Location>&,
					   const TypeSet<int>& indexes);

    void		setReadOnly( bool yn )		{ readonly_ = yn; }
    bool		isReadOnly() const		{ return readonly_; }

    void		addStartIdx(int locidx);
    void		setStartIdx(int setidx,int locidx);
    int			nrSets() const;
    void		getStartStopIdx(int setidx,int& start,int&stop) const;
    const TypeSet<int>&	startIndexs() const { return startidxs_; }
    void		findStartIdxs();

    bool		isSizeLargerThanThreshold() const;
    static const char*	sKeyThresholdSize()
			{ return "PointSet Size Threshold";}
    static const char*	sKeyUseThreshold()
			{ return "Use PointSet Size Threshold";}
    static int		getSizeThreshold();

protected:
			~Set();

private:

    enum EventType	{ Insert, PolygonClose, Remove, Move };
    void		addUndoEvent(EventType,int,const Pick::Location&);
    void		addBulkUndoEvent(EventType,const TypeSet<int>&,
					 const TypeSet<Pick::Location>&);
    void		setDefaultDispPars2D(bool ispolygon);
    void		setDefaultDispPars3D(bool ispolygon);

    void		fillDisplayPars3D(IOPar&) const;
    void		fillDisplayPars2D(IOPar&) const;
    void		fillDispPars(const Disp&,IOPar&) const;

    bool		useDisplayPars3D(const IOPar&,Disp3D&);
    bool		useDisplayPars2D(const IOPar&,Disp2D&);

    TypeSet<int>	startidxs_;
    bool		readonly_ = false;

    TypeSet<Location>	locations_;
    const ZDomain::Info* zdomaininfo_;

    Disp3D&		disp3d_;
    Disp2D&		disp2d_;

    void		refNotify() const override;
    void		unRefNotify() const override;

public:

    void		convertToPointSet();
    void		convertToPolygon();

    mDeprecated("use geomSystem")
    OD::GeomSystem	getSurvID() const	{ return geomSystem(); }

    mDeprecated("use disp(bool) function")
    Disp&		disp_;

};
/*!\brief ObjectSet of Pick::Location's. Does not manage. */

/*
mExpClass(General) List : public ObjectSet<Location>
{
public:
    typedef idx_type	LocID;

			List()				{}
			List( const Pick::Set& ps )	{ addAll( ps ); }

    List&		add(const Pick::Location&,bool mkcopy=false);
    inline void		addAll( const Pick::Set& ps )
			{ const_cast<Pick::Set&>(ps).getLocations(*this); }

    inline bool		is2D() const;
    inline OD::GeomSystem geomSystem() const;
    LocID		find(const TrcKey&) const;
    LocID		nearestLocation(const Coord&) const;
    LocID		nearestLocation(const Coord3&,bool ignorez=false) const;

    Location&		get(LocID);
    const Location&	get(LocID) const;

};*/


template <class PicksType>
inline bool is2D( const PicksType& picks )
{
    return ::is2D( picks.geomSystem() );
}

template <class PicksType>
mDeprecated("use geomSystem")
inline OD::GeomSystem getSurvID( const PicksType& picks )
{
    return geomSystem( picks );
}


template <class PicksType>
inline OD::GeomSystem geomSystem( const PicksType& picks )
{
    return picks.isEmpty() ? OD::GeomSynth
			   : picks.get(0).trcKey().geomSystem();
}
/*
inline bool Pick::List::is2D() const		{ return Pick::is2D( *this ); }
inline OD::GeomSystem Pick::List::geomSystem() const
{ return Pick::geomSystem( *this ); }
*/

} // namespace Pick


mExpClass(General) PickSetAscIO : public Table::AscIO
{
public:
				PickSetAscIO( const Table::FormatDesc& fd )
				    : Table::AscIO(fd)          {}

    static Table::FormatDesc*	getDesc(bool iszreq,bool withnamecol=false);
    static void			updateDesc(Table::FormatDesc&,bool iszreq,
					   bool withnamecol=false);
    static void			createDescBody(Table::FormatDesc*,bool iszreq,
					       bool withnamecol=false);

    bool			isXY() const;
    bool			get(od_istream&,Pick::Set&,bool iszreq,
				    float zval) const;
    bool			get(od_istream&,ObjectSet<Pick::Set>&,
				    bool iszreq,float zval) const;
};


/* This include will go away after 6.0 */
#include "picksetmgr.h"
