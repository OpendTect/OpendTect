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
#include "fontdata.h"
#include "objectset.h"
#include "position.h"
#include "uistring.h"
#include "visobject.h"
#include "vistransform.h"


namespace visBase
{

class Text2;

mExpClass(visBase) Text
{
public:
    virtual			~Text();

    enum Justification		{ Left, Right, Center, Top, Bottom,
				  TopLeft, TopRight, BottomLeft, BottomRight };

    enum CharacterSizeMode	{ Object, Screen, ObjectWithScreenMaximum };

    enum AxisAlignment		{ XY, ReversedXY, XZ, ReversedXZ,
				  YZ, ReversedYZ, OnScreen, User };

    void			setPosition(const Coord3&,
					    bool scenespace=false);
    Coord3			getPosition() const;

    void			setRotation(float radangle,const Coord3& axis);

    void			setFontData(const FontData&,float pixeldens);
    const FontData&		getFontData() const	{ return fontdata_; }

    void			updateFontSize(float pixeldensity);

    void			setText(const uiString&);
    const uiString&		getText() const		{ return text_; }

    void			setColor(const OD::Color&);
    OD::Color			getColor() const;

    void			setJustification(Justification);
    int				getJustification() const;

    void			setDisplayTransformation(const mVisTrans*);
    void			setCharacterSizeMode(CharacterSizeMode);
    void			setAxisAlignment(AxisAlignment);

protected:
				Text();

    virtual void		applyPosition(const Coord3&)		= 0;
    virtual void		applyFont(const FontData&)		= 0;
    virtual void		applyCharacterSize(float)		= 0;
    virtual void		applyText(const uiString&)		= 0;
    virtual void		applyRotation(float,const Coord3&)	= 0;
    virtual void		applyColor(const OD::Color&)		= 0;
    virtual void		applyJustification(Justification)	= 0;
    virtual void		applyCharacterSizeMode(CharacterSizeMode) = 0;
    virtual void		applyAxisAlignment(AxisAlignment)	= 0;

    ConstRefMan<mVisTrans>	displaytrans_;
    uiString			text_;
    FontData			fontdata_;
    Coord3			scenepos_;
    CharacterSizeMode		sizemode_	= Screen;
    Justification		justification_	= Center;
    AxisAlignment		axisalign_	= OnScreen;
    OD::Color			color_		= OD::Color::White();
    float			charsize_	= 0.f;
};


mExpClass(visBase) Text2 : public VisualObjectImpl
{
public:

    static RefMan<Text2>	create(const char* backendkey);
    static void			initClass();
    static const char*		getStaticClassName();
    static const char*		sFactoryKeyword();
				mDefineFactoryInClass(Text2,factory)

    const char*			getClassName() const override;

    int				nrTexts() const		{return texts_.size();}
    int				addText();
    void			removeText(const Text*);
    void			removeAll();

    void			setFontData(const FontData&);

    const Text*			text(int idx=0) const;
    Text*			text(int idx=0);

    void			setDisplayTransformation(
						const mVisTrans*) override;
    void			setPixelDensity(float) override;
    float			getPixelDensity() const override
				{ return pixeldensity_; }

protected:
				explicit Text2(const char* backendkey);
				~Text2();

    virtual Text*		createText()				= 0;
    virtual void		attachText(Text&)			= 0;
    virtual void		detachText(Text&)			= 0;
    virtual void		detachAllTexts()			= 0;

    void			translationChangeCB(CallBacker*);

    ManagedObjectSet<Text>	texts_;
    float			pixeldensity_;
    ConstRefMan<mVisTrans>	displaytransform_;

private:
				mOD_DisableCopy(Text2)
    static DataObject*		createInternal(const char*);
};

} // namespace visBase
