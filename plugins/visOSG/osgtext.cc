/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgtext.h"

#include "osgfontcreator.h"
#include "osgnodebundle.h"
#include "ptrman.h"
#include "visdata.h"
#include "visosg.h"

#include <osg/Quat>
#include <osgText/Font>
#include <osgText/TextBase>


namespace visBase
{

static const wchar_t emptystring[] = { 0 };

OSGText::OSGText()
{
    osgtext_ = new osgGeo::Text;
    osgtext_->setAxisAlignment( osgText::TextBase::SCREEN );
    osgtext_->setCharacterSizeMode( osgText::TextBase::SCREEN_COORDS );
    osgtext_->setDataVariance( osg::Object::DYNAMIC );
    setFontData( fontdata_, DataObject::getDefaultPixelDensity() );
}


OSGText::~OSGText()
{
}


osg::Drawable& OSGText::drawable()
{
    return *osgtext_;
}


const osg::Drawable& OSGText::drawable() const
{
    return *osgtext_;
}


void OSGText::applyPosition( const Coord3& pos )
{
    if ( osgtext_ )
	osgtext_->setPosition( Conv::to<osg::Vec3>(pos) );
}


void OSGText::applyFont( const FontData& fd )
{
    if ( !osgtext_ )
	return;

    osg::ref_ptr<osgText::Font> osgfont = OsgFontCreator::create( fd );
    if ( osgfont )
	osgtext_->setFont( osgfont );
}


void OSGText::applyCharacterSize( float sz )
{
    if ( osgtext_ )
	osgtext_->setCharacterSize( sz );
}


void OSGText::applyText( const uiString& newtext )
{
    if ( !osgtext_ )
	return;

    ArrPtrMan<wchar_t> wcharbuf = newtext.createWCharString();
    if ( wcharbuf )
	osgtext_->setText( wcharbuf.ptr() );
    else
	osgtext_->setText( emptystring );
}


void OSGText::applyRotation( float radangle, const Coord3& axis )
{
    if ( !osgtext_ )
	return;

    osg::Quat rotation;
    rotation.makeRotate( radangle, osg::Vec3d(axis.x_,axis.y_,axis.z_) );
    osgtext_->setRotation( rotation );
}


void OSGText::applyColor( const OD::Color& col )
{
    if ( osgtext_ )
	osgtext_->setColor( Conv::to<osg::Vec4>(col) );
}


void OSGText::applyJustification( Justification just )
{
    if ( !osgtext_ )
	return;

    osgText::TextBase::AlignmentType align =
				osgText::TextBase::CENTER_CENTER;
    switch ( just )
    {
    case Left:
	align = osgText::TextBase::LEFT_CENTER;
	break;
    case Right:
	align = osgText::TextBase::RIGHT_CENTER;
	break;
    case Top:
	align = osgText::TextBase::CENTER_TOP;
	break;
    case Bottom:
	align = osgText::TextBase::CENTER_BOTTOM;
	break;
    case TopLeft:
	align = osgText::TextBase::LEFT_TOP;
	break;
    case TopRight:
	align = osgText::TextBase::RIGHT_TOP;
	break;
    case BottomLeft:
	align = osgText::TextBase::LEFT_BOTTOM;
	break;
    case BottomRight:
	align = osgText::TextBase::RIGHT_BOTTOM;
	break;
    case Center:
	align = osgText::TextBase::CENTER_CENTER;
	break;
    default:
	return;
    }

    osgtext_->setAlignment( align );
}


void OSGText::applyCharacterSizeMode( CharacterSizeMode mode )
{
    if ( !osgtext_ )
	return;

    osgText::TextBase::CharacterSizeMode osgmode =
				osgText::TextBase::SCREEN_COORDS;
    switch ( mode )
    {
    case Object:
	osgmode = osgText::TextBase::OBJECT_COORDS;
	break;
    case ObjectWithScreenMaximum:
	osgmode = osgText::TextBase::
		OBJECT_COORDS_WITH_MAXIMUM_SCREEN_SIZE_CAPPED_BY_FONT_HEIGHT;
	break;
    case Screen:
	osgmode = osgText::TextBase::SCREEN_COORDS;
	break;
    default:
	return;
    }

    osgtext_->setCharacterSizeMode( osgmode );
}


void OSGText::applyAxisAlignment( AxisAlignment axis )
{
    if ( !osgtext_ )
	return;

    osgText::TextBase::AxisAlignment osgaxis = osgText::TextBase::SCREEN;
    switch ( axis )
    {
    case XY:
	osgaxis = osgText::TextBase::XY_PLANE;
	break;
    case ReversedXY:
	osgaxis = osgText::TextBase::REVERSED_XY_PLANE;
	break;
    case XZ:
	osgaxis = osgText::TextBase::XZ_PLANE;
	break;
    case ReversedXZ:
	osgaxis = osgText::TextBase::REVERSED_XZ_PLANE;
	break;
    case YZ:
	osgaxis = osgText::TextBase::YZ_PLANE;
	break;
    case ReversedYZ:
	osgaxis = osgText::TextBase::REVERSED_YZ_PLANE;
	break;
    case User:
	osgaxis = osgText::TextBase::USER_DEFINED_ROTATION;
	break;
    case OnScreen:
	osgaxis = osgText::TextBase::SCREEN;
	break;
    default:
	return;
    }

    osgtext_->setAxisAlignment( osgaxis );
}


OSGText2::OSGText2()
    : Text2(sKeyOSGBackend())
{
    ref();
    geode_ = new osg::Geode;
    geode_->setNodeMask( ~cBBoxTraversalMask() );
    OSGNodeBundleGroup::addChildNode( *this, geode_ );
    geode_->setCullingActive( false );
    setPickable( false, false );
    unRefNoDelete();
}


OSGText2::~OSGText2()
{
}


Text* OSGText2::createText()
{
    return new OSGText;
}


void OSGText2::attachText( Text& txt )
{
    auto* osgtext = dCast(OSGText*,&txt);
    if ( geode_ && osgtext )
	geode_->addDrawable( &osgtext->drawable() );
}


void OSGText2::detachText( Text& txt )
{
    auto* osgtext = dCast(OSGText*,&txt);
    if ( geode_ && osgtext )
	geode_->removeDrawable( &osgtext->drawable() );
}


void OSGText2::detachAllTexts()
{
    if ( geode_ )
	geode_->removeDrawables( 0, geode_->getNumDrawables() );
}

} // namespace visBase
