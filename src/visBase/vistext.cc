/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vistext.h"

#include "stringview.h"
#include "texttranslator.h"
#include "visdata.h"
#include "visdataman.h"


#define cObjectSizeToScreenSizeFactor 10 // experience const

mImplFactory( visBase::Text2, visBase::Text2::factory )


RefMan<visBase::Text2> visBase::Text2::create( const char* backendkey )
{
    DataObject* created = createInternal( backendkey );
    return RefMan<Text2>( dynamic_cast<Text2*>(created) );
}


visBase::DataObject* visBase::Text2::createInternal( const char* backendkey )
{
    if ( StringView(backendkey).isEmpty() )
	return nullptr;

    RefMan<Text2> ret = factory().create( backendkey );
    if ( !ret )
	return nullptr;

    ret.setNoDelete( true );
    return ret.ptr();
}


const char* visBase::Text2::getStaticClassName()
{
    return "visBase::Text2";
}


const char* visBase::Text2::getClassName() const
{
    return getStaticClassName();
}


const char* visBase::Text2::sFactoryKeyword()
{
    return getStaticClassName();
}


void visBase::Text2::initClass()
{
    DataManager::factory().addCreator( createInternal, getStaticClassName() );
}


namespace visBase
{

Text::Text()
{
}


Text::~Text()
{
}


void Text::setPosition( const Coord3& pos, bool scenespace )
{
    if ( scenespace )
	scenepos_ = pos;
    else
	Transformation::transform( displaytrans_.ptr(), pos, scenepos_ );

    applyPosition( scenepos_ );
}


Coord3 Text::getPosition() const
{
    Coord3 pos;
    Transformation::transformBack( displaytrans_.ptr(), scenepos_, pos );
    return pos;
}


void Text::setDisplayTransformation( const mVisTrans* newtrans )
{
    const Coord3 oldpos = getPosition();
    displaytrans_ = newtrans;
    setPosition( oldpos );
}


void Text::setFontData( const FontData& fd, float pixeldens )
{
    fontdata_ = fd;
    if ( sizemode_ == Object )
    {
	fontdata_.setPointSize(
	    fontdata_.pointSize()*cObjectSizeToScreenSizeFactor );
    }

    applyFont( fontdata_ );
    updateFontSize( pixeldens );
}


void Text::updateFontSize( float pixeldensity )
{
    const float sizefactor =
	pixeldensity / DataObject::getDefaultPixelDensity();
    charsize_ = fontdata_.pointSize() * sizefactor;
    applyCharacterSize( charsize_ );
}


void Text::setText( const uiString& newtext )
{
    text_ = newtext;
    applyText( text_ );
}


void Text::setRotation( float radangle, const Coord3& axis )
{
    applyRotation( radangle, axis );
}


void Text::setColor( const OD::Color& col )
{
    color_ = col;
    applyColor( color_ );
}


OD::Color Text::getColor() const
{
    return color_;
}


void Text::setJustification( Justification just )
{
    justification_ = just;
    applyJustification( justification_ );
}


int Text::getJustification() const
{
    return justification_;
}


void Text::setCharacterSizeMode( CharacterSizeMode mode )
{
    const CharacterSizeMode old = sizemode_;
    sizemode_ = mode;
    applyCharacterSizeMode( sizemode_ );
    if ( mode == old )
	return;

    if ( mode == Object && old == Screen )
    {
	charsize_ *= cObjectSizeToScreenSizeFactor;
	applyCharacterSize( charsize_ );
    }
    else if ( mode == Screen && old == Object )
    {
	charsize_ /= cObjectSizeToScreenSizeFactor;
	applyCharacterSize( charsize_ );
    }
}


void Text::setAxisAlignment( AxisAlignment axis )
{
    axisalign_ = axis;
    applyAxisAlignment( axisalign_ );
}


Text2::Text2( const char* backendkey )
    : VisualObjectImpl(backendkey,false)
    , pixeldensity_(getDefaultPixelDensity())
{
    ref();
    mAttachCB( TrMgr().languageChange, Text2::translationChangeCB );
    unRefNoDelete();
}


Text2::~Text2()
{
    detachAllNotifiers();
}


int Text2::addText()
{
    Text* newtext = createText();
    newtext->setDisplayTransformation( displaytransform_.ptr() );
    texts_ += newtext;
    attachText( *newtext );
    return texts_.size()-1;
}


void Text2::removeText( const Text* txt )
{
    const int idx = texts_.indexOf( txt );
    if ( idx<0 )
	return;

    detachText( *texts_[idx] );
    texts_.removeSingle( idx );
}


void Text2::removeAll()
{
    detachAllTexts();
    texts_.erase();
}


const Text* Text2::text( int idx ) const
{
    return texts_.validIdx( idx ) ? texts_[idx] : nullptr;
}


Text* Text2::text( int idx )
{
    if ( !idx && !texts_.size() )
	addText();

    return texts_.validIdx( idx ) ? texts_[idx] : nullptr;
}


void Text2::setFontData( const FontData& fd )
{
    for ( int idx=0; idx<texts_.size(); idx++ )
	texts_[idx]->setFontData( fd, pixeldensity_ );
}


void Text2::setDisplayTransformation( const mVisTrans* newtr )
{
    displaytransform_ = newtr;
    for ( int idx=0; idx<texts_.size(); idx++ )
	texts_[idx]->setDisplayTransformation( newtr );
}


void Text2::setPixelDensity( float dpi )
{
    if ( mIsEqual(pixeldensity_,dpi,0.1f) )
	return;

    pixeldensity_ = dpi;

    for ( int idx=0; idx<texts_.size(); idx++ )
	texts_[idx]->updateFontSize( pixeldensity_ );
}


void Text2::translationChangeCB( CallBacker* )
{
    for ( int idx=0; idx<texts_.size(); idx++ )
	texts_[idx]->setText( texts_[idx]->getText() );
}

} // namespace visBase
