#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "draw.h"
#include "factory.h"
#include "visnodestate.h"

namespace visBase
{

class DataObject;

/*!\brief Point size, line width and line style. Create with the backend key. */

mExpClass(visBase) DrawStyle : public virtual NodeState
{
public:

    static RefMan<DrawStyle> create(const char* backendkey);
			mDefineFactory1ParamInClass(DrawStyle,const char*,
						    factory)

    const char*		backendKey() const;
    virtual void	attach(DataObject*)			= 0;
    virtual void	detach(DataObject*)			= 0;

    enum Style		{ Filled, Lines, Points, Invisible };

    void		setDrawStyle(Style);
    Style		getDrawStyle() const;

    void		setPointSize(float);
    float		getPointSize() const;

    void		setLineStyle(const OD::LineStyle&);
			/*!< Color in Linestyle is ignored, must be
			 set separately.
			 */
    void		setLineWidth(int);
    const OD::LineStyle& lineStyle() const		{ return linestyle_; }

protected:
			explicit DrawStyle(const char* backendkey);
			~DrawStyle();

    virtual void	updatePointSize()			= 0;
    virtual void	updateLineStyle()			= 0;

    OD::LineStyle	linestyle_;
    float		pointsize_	= 0.f;

private:
    BufferString	backendkey_;
};

} // namespace visBase
