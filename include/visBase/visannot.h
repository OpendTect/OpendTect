#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "color.h"
#include "factory.h"
#include "position.h"
#include "trckeyzsampling.h"
#include "typeset.h"
#include "visobject.h"
#include "visscene.h"
#include "vistext.h"
#include "vistransform.h"

class FontData;
class uiString;

namespace visBase
{

/*!\brief
    Annotation is a simple wireframe box with text on its
    axis.
*/

mExpClass(visBase) Annotation : public VisualObjectImpl
{
public:

    static RefMan<Annotation>	create(const char* backendkey);
    static void			initClass();
    static const char*		getStaticClassName();
    static const char*		sFactoryKeyword();
				mDefineFactoryInClass(Annotation,factory)

    const char*			getClassName() const override;

    void		showText(bool yn);
    bool		isTextShown() const;

    void		showScale(bool yn);
    bool		isScaleShown() const;

    bool		canShowGridLines() const;
    void		showGridLines(bool yn);
    bool		isGridLinesShown() const;

    const FontData&	getFont() const;
    void		setFont(const FontData&);

    void		setTrcKeyZSampling(const TrcKeyZSampling&);
    const TrcKeyZSampling& getTrcKeyZSampling() const;
    void		setScale(const TrcKeyZSampling&,
				 const double* scalefacs=nullptr,int nrvals=0,
				 bool makescalenice=false);
			/*<! TrcKeyZSampling(false) as input takes default
			     axis scale of survey box instead */
    const TrcKeyZSampling& getScale(bool getdefault=true) const;

    void		setText(int dim,const uiString&);
    void		fillPar(IOPar&) const override;
    bool		usePar(const IOPar&) override;

    void		setDisplayTransformation(const mVisTrans*) override;
    const mVisTrans*	getDisplayTransformation() const override
			{ return displaytrans_.ptr(); }
    void		setPixelDensity(float) override;
    const Text2*	getAnnotTexts() const { return axisannot_.ptr(); }

    void		setScene(Scene*);
    void		allowShading(bool yn) { allowshading_=yn; }

protected:
			explicit Annotation(const char* backendkey);
			~Annotation();

    virtual void	applyBox(const Coord3* corners)			= 0;
    virtual void	applyGridLines(const TypeSet<Coord3>& coords,
				       const TypeSet<int>* faceidxs)	= 0;
    virtual void	applyGridLinePlane(int idx,const Coord3& origin,
					   const Coord3& dir)		= 0;
    virtual void	showGridLinesImpl(bool)			= 0;
    virtual bool	gridLinesShown() const				= 0;
    virtual void	enableShading()					= 0;

    Coord3		corners_[8];

private:
				mOD_DisableCopy(Annotation)
    static DataObject*	createInternal(const char*);

    void		firstTraversal(CallBacker*);
    void		initGridLines();
    void		updateAutoScale();
    void		updateGridLines();
    void		updateTextPos();
    void		updateTextColor(CallBacker*);
    void		getAxisCoords(int,Coord3&,Coord3&) const;
    void		setCorner(int,float,float,float);

    double		scalefactor_[3];

    TrcKeyZSampling		tkzs_;
    TrcKeyZSampling		tkzsdefaultscale_;
    TrcKeyZSampling		scale_;
    bool			autoscale_		= true;
    RefMan<Text2>		axisnames_;
    RefMan<Text2>		axisannot_;
    WeakPtr<DataObject>		scene_;

    ConstRefMan<mVisTrans>	displaytrans_;

    OD::Color			annotcolor_;
    bool			allowshading_	= true;

    static const char*		textprefixstr();
    static const char*		cornerprefixstr();
    static const char*		showtextstr();
    static const char*		showscalestr();
};

} // namespace visBase
