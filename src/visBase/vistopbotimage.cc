/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "vistopbotimage.h"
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

    const double zval = topLeft().isDefined() ? topLeft().z_
					      : bottomRight().z_;
    const Coord3 tlcrd( imagedef_.topLeft(), zval );
    const Coord3 trcrd( imagedef_.topRight(), zval );
    const Coord3 brcrd( imagedef_.bottomRight(), zval );
    const Coord3 blcrd( imagedef_.bottomLeft(), zval );
    setPos( tlcrd, trcrd, brcrd, blcrd );
}


void TopBotImage::setPos( const Coord3& tl, const Coord3& br )
{
    setPos( tl, Coord3(br.x_,tl.y_,tl.z_), br, Coord3(tl.x_,br.y_,tl.z_) );
}


void TopBotImage::setPos( const Coord3& tl, const Coord3& tr,
			  const Coord3& br, const Coord3& bl )
{
    pos0_ = tl;
    pos2_ = tr;
    pos1_ = br;
    pos3_ = bl;
    updateCoords();
}


void TopBotImage::updateCoords()
{
    if ( !pos0_.isDefined() || !pos1_.isDefined() ||
	 !pos2_.isDefined() || !pos3_.isDefined() )
	return;

    Coord3 tl, tr, br, bl;
    Transformation::transform( trans_.ptr(), pos0_, tl );
    Transformation::transform( trans_.ptr(), pos2_, tr );
    Transformation::transform( trans_.ptr(), pos1_, br );
    Transformation::transform( trans_.ptr(), pos3_, bl );
    applyCorners( tl, tr, br, bl );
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
{
    getMaterial()->setTransparency( val );
}


float TopBotImage::getTransparency() const
{
    return getMaterial()->getTransparency();
}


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
    const double zval = ltpos.isDefined() ? ltpos.z_
			: (brpos.isDefined() ? brpos.z_ : topLeft().z_);
    if ( imagedef_.hasCorners() )
    {
	setPos( Coord3(imagedef_.topLeft(),zval),
		Coord3(imagedef_.topRight(),zval),
		Coord3(imagedef_.bottomRight(),zval),
		Coord3(imagedef_.bottomLeft(),zval) );
    }
    else
	setPos( ltpos, brpos );

    float transparency = 0.f;
    if ( iopar.get(sKey::Transparency(),transparency) )
	setTransparency( transparency );

    return true;
}

} // namespace visBase
