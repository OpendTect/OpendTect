#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "uistring.h"
#include "visbackend.h"
#include "vistext.h"

#include <osg/Geode>
#include <osg/ref_ptr>
#include <osgGeo/Text>


namespace visBase
{

mExpClass(visOSG) OSGText : public Text
{
public:
				OSGText();
    osg::Drawable&		drawable();
    const osg::Drawable&	drawable() const;

protected:
				~OSGText();

    void			applyPosition(const Coord3&) override;
    void			applyFont(const FontData&) override;
    void			applyCharacterSize(float) override;
    void			applyText(const uiString&) override;
    void			applyRotation(float,const Coord3&) override;
    void			applyColor(const OD::Color&) override;
    void			applyJustification(Justification) override;
    void			applyCharacterSizeMode(CharacterSizeMode)
								      override;
    void			applyAxisAlignment(AxisAlignment) override;

    osg::ref_ptr<osgGeo::Text>	osgtext_;
};


mExpClass(visOSG) OSGText2 : public Text2
{
public:
			mDefaultFactoryInstantiation( Text2,
				OSGText2, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

protected:
			OSGText2();
			~OSGText2();

    Text*		createText() override;
    void		attachText(Text&) override;
    void		detachText(Text&) override;
    void		detachAllTexts() override;

    osg::ref_ptr<osg::Geode>	geode_;
};

} // namespace visBase
