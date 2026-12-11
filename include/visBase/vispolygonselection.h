#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "draw.h"
#include "factory.h"
#include "selector.h"
#include "thread.h"
#include "viscamera.h"
#include "visdrawstyle.h"
#include "visobject.h"
#include "vistransform.h"


template <class T> class ODPolygon;

namespace visBase
{
class Material;
class DrawStyle;
class Camera;

/*!
Paints a polygon or a rectangle just in front of near-clipping plane driven
by mouse- movement. Once drawn, queries can be made whether points are
inside or outside the polygon.
*/

mExpClass(visBase) PolygonSelection : public VisualObjectImpl
{
public:

    static RefMan<PolygonSelection>	create(const char* backendkey);
    static void			initClass();
    static const char*		getStaticClassName();
    static const char*		sFactoryKeyword();
				mDefineFactoryInClass(PolygonSelection,factory)

    const char*			getClassName() const override;

    enum			SelectionType { Off, Rectangle, Polygon };
    void			setSelectionType(SelectionType);
    SelectionType		getSelectionType() const;

    void			setLineStyle(const OD::LineStyle&);
    const OD::LineStyle&	getLineStyle() const;

    void			clear();
    bool			hasPolygon() const;
    bool			singleSelection() const;
    bool			isSelfIntersecting() const;
    bool			isInside(const Coord3&,
					 bool displayspace=false) const;

    char			includesRange(const Coord3& start,
					      const Coord3& stop,
					      bool displayspace ) const;
				/*!< 0: projected box fully outside polygon
				     1: projected box partially outside polygon
				     2: projected box fully inside polygon
				     3: all box points behind projection plane
				     4: some box points behind projection plane
				*/


    void			setUTMCoordinateTransform(const mVisTrans*);
				/*!< This is a special function to set transform
				     for computing real-world coordinates from
				     screen coordinates.
				*/

    static Notifier<PolygonSelection>& polygonFinished();

    bool			rayPickThrough(const Coord3& worldpos,
					       TypeSet<int>& pickedobjids,
					       int depthidx=0) const;
    void			setPrimaryCamera(Camera*);
    void			setHUDCamera(Camera*);
    PolygonSelection*		copy() const;

protected:
				explicit PolygonSelection(
						const char* backendkey);
				~PolygonSelection();

    virtual void		applySelectionType(SelectionType)	= 0;
    virtual void		clearShape()				= 0;
    virtual int			nrShapePoints() const			= 0;
    virtual void		getShapePoints(TypeSet<Coord>&) const	= 0;
    virtual Coord		projectToScreen(const Coord3&) const	= 0;
    virtual bool		applyPrimaryCamera(Camera*)		= 0;
    virtual void		applyHUDCamera(Camera*)			= 0;
    virtual void		copyShapeFrom(const PolygonSelection&)	= 0;

    void			polygonChangeCB(CallBacker*);

    ConstRefMan<mVisTrans>		utm2disptransform_;

    RefMan<DrawStyle>			drawstyle_;
    mutable ODPolygon<double>*		polygon_ = nullptr;
    mutable Threads::ReadWriteLock	polygonlock_;

    RefMan<Camera>			primarycamera_;
    SelectionType			seltype_	= Polygon;

private:
				mOD_DisableCopy(PolygonSelection)
    static DataObject*		createInternal(const char*);

public:
    mDeprecated("Use setPrimaryCamera")
    void			setMasterCamera(Camera*);
};


mExpClass(visBase) PolygonCoord3Selector : public Selector<Coord3>
{
public:
				PolygonCoord3Selector(const PolygonSelection&);
				~PolygonCoord3Selector();

    Selector<Coord3>*		clone() const override;
    const char*			selectorType() const override;
    bool			isOK() const override;
    bool			hasPolygon() const;
    bool			includes(const Coord3&) const override;
    bool			canDoRange() const override	{ return true; }
    char			includesRange(const Coord3& start,
					     const Coord3& stop) const override;
    void			copySelection(const PolygonSelection&);

protected:
    bool			isEq(const Selector<Coord3>&) const override;

    ConstRefMan<PolygonSelection> vissel_;
};

} // namespace visBase
