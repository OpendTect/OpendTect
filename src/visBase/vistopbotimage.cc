/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistopbotimage.h"
#include "filespec.h"
#include "imagedeftr.h"
#include "ioman.h"
#include "iopar.h"
#include "keystrs.h"
#include "odimage.h"
#include "vismaterial.h"

mCreateBackendFactoryEntry( visBase::TopBotImage )

namespace visBase
{
const char* TopBotImage::sKeyTopLeftCoord()		{ return "TopLeft"; }
const char*	TopBotImage::sKeyBottomRightCoord()	{ return "BotRight"; }


TopBotImage::TopBotImage( const char* backendkey )
    : VisualObjectImpl(backendkey,true)
{
}


TopBotImage::~TopBotImage()
{
}

void TopBotImage::setImageID( const MultiID& id )
{
    odimageid_ = id;
    PtrMan<IOObj> ioobj = IOM().get( id );
    if ( !ioobj )
	return;

    imagedef_.setBaseDir( IOM().rootDir().fullPath() );
    ODImageDefTranslator::readDef( imagedef_, *ioobj );
    setRGBImageFromFile( getImageFilename() );
    const Coord3 tlcrd( imagedef_.tlcoord_.coord(), topLeft().z_ );
    const Coord3 brcrd( imagedef_.brcoord_.coord(), bottomRight().z_ );
    setPos( tlcrd, brcrd );
}


void TopBotImage::setPos( const Coord3& c1, const Coord3& c2 )
{
    pos0_ = c1;
    pos1_ = c2;
    updateCoords();
}


void TopBotImage::updateCoords()
{
    Coord3 pos0, pos1;
    Transformation::transform( trans_.ptr(), pos0_, pos0 );
    Transformation::transform( trans_.ptr(), pos1_, pos1 );

    const Coord3 dif = pos1 - pos0;
    const Coord3 avg = 0.5 * (pos0+pos1);
    applyPlane( Coord3(dif.x_,-dif.y_,0.0), avg );
}


void TopBotImage::setDisplayTransformation( const mVisTrans* trans )
{
    trans_ = trans;
    updateCoords();
}


const mVisTrans* TopBotImage::getDisplayTransformation() const
{
    return trans_.ptr();
}


void TopBotImage::setTransparency( float val )
{ getMaterial()->setTransparency( val ); }


bool TopBotImage::turnOn( bool yn )
{
    return VisualObjectImpl::turnOn( yn );
}


bool TopBotImage::isOn() const
{
    return VisualObjectImpl::isOn();
}


float TopBotImage::getTransparency() const
{ return getMaterial()->getTransparency(); }


void TopBotImage::setImageFilename( const char* fnm )
{
    imagedef_.setFileName( fnm );
    applyImageFile( fnm );
}


const char* TopBotImage::getImageFilename() const
{
    return imagedef_.getFileName();
}


void TopBotImage::setRGBImageFromFile( const char* fnm )
{
    uiString errmsg;
    PtrMan<OD::RGBImage> rgbimg =
			 OD::RGBImageLoader::loadRGBImage( fnm, errmsg );
    if ( !rgbimg )
    {
	pErrMsg( errmsg.getFullString() );
	return;
    }

    setRGBImage( *rgbimg );
}


void TopBotImage::fillPar( IOPar& iopar ) const
{
    VisualObjectImpl::fillPar( iopar );

    if ( odimageid_.isUdf() ) // Legacy
	imagedef_.fillPar( iopar );
    else
	iopar.set( sKey::ID(), odimageid_ );

    iopar.set( sKeyTopLeftCoord(), pos0_ );
    iopar.set( sKeyBottomRightCoord(), pos1_ );
    iopar.set( sKey::Transparency(), getTransparency() );
}


bool TopBotImage::usePar( const IOPar& iopar )
{
    VisualObjectImpl::usePar( iopar );

    MultiID odimageid;
    if ( iopar.get(sKey::ID(),odimageid) && !odimageid.isUdf() )
	setImageID( odimageid );
    else
    {
	imagedef_.usePar( iopar );
	setRGBImageFromFile( imagedef_.getFileName() );
    }

    Coord3 ltpos;
    Coord3 brpos;
    iopar.get( sKeyTopLeftCoord(), ltpos );
    iopar.get( sKeyBottomRightCoord(), brpos );
    setPos( ltpos, brpos );

    float transparency = 0.f;
    if ( iopar.get(sKey::Transparency(),transparency) )
	setTransparency( transparency );

    return true;
}

} // namespace visBase
