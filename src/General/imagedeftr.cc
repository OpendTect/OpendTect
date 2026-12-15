/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "imagedeftr.h"

#include "file.h"
#include "keystrs.h"
#include "uistrings.h"


ImageDef::ImageDef()
{}


ImageDef::~ImageDef()
{}


bool ImageDef::isOK() const
{
    const BufferString fnm( fs_.absFileName() );
    return File::exists( fnm.buf() ) && hasCorners();
}


ImageDef& ImageDef::setBaseDir( const char* basedir )
{
    fs_.setBaseDir( basedir );
    return *this;
}


ImageDef& ImageDef::setFileName( const char* fnm, bool makerelative )
{
    fs_.setFileName( fnm );
    if ( makerelative )
	fs_.makePathsRelative();

    return *this;
}


const char* ImageDef::getFileName( bool absolute ) const
{
    return absolute ? fs_.absFileName() : fs_.fileName();
}


bool ImageDef::hasCorners() const
{
    return tlcoord_.coord().isDefined() && brcoord_.coord().isDefined();
}


bool ImageDef::isNorthUp() const
{
    return mIsZero( rotation(), 1e-4f );
}


bool ImageDef::hasFourCorners() const
{
    return hasCorners() &&
	   trcoord_.coord().isDefined() && blcoord_.coord().isDefined();
}


Coord ImageDef::topLeft() const
{
    return tlcoord_.coord();
}


Coord ImageDef::topRight() const
{
    if ( trcoord_.coord().isDefined() )
	return trcoord_.coord();

    return Coord( brcoord_.x_, tlcoord_.y_ );
}


Coord ImageDef::bottomRight() const
{
    return brcoord_.coord();
}


Coord ImageDef::bottomLeft() const
{
    if ( blcoord_.coord().isDefined() )
	return blcoord_.coord();

    return Coord( tlcoord_.x_, brcoord_.y_ );
}


Coord ImageDef::center() const
{
    return ( topLeft() + topRight() + bottomRight() + bottomLeft() ) * 0.25;
}


float ImageDef::rotation() const
{
    if ( !hasFourCorners() )
	return 0.f;

    const Coord tl = topLeft();
    const Coord tr = topRight();
    const double ang = Math::Atan2( tl.y_ - tr.y_, tr.x_ - tl.x_ );
    return sCast( float, Math::toDegrees(ang) );
}


bool ImageDef::fillPar( IOPar& par ) const
{
    fs_.fillPar( par );
    if ( tlcoord_.coord().isDefined() )
	par.set( IOPar::compKey(sKey::Position(),0), tlcoord_ );

    if ( brcoord_.coord().isDefined() )
	par.set( IOPar::compKey(sKey::Position(),1), brcoord_ );

    if ( trcoord_.coord().isDefined() )
	par.set( IOPar::compKey(sKey::Position(),2), trcoord_ );

    if ( blcoord_.coord().isDefined() )
	par.set( IOPar::compKey(sKey::Position(),3), blcoord_ );

    return true;
}


bool ImageDef::usePar( const IOPar& par )
{
    mSetUdf( tlcoord_ );
    mSetUdf( brcoord_ );
    mSetUdf( trcoord_ );
    mSetUdf( blcoord_ );

    par.get( IOPar::compKey(sKey::Position(),0), tlcoord_ );
    par.get( IOPar::compKey(sKey::Position(),1), brcoord_ );
    par.get( IOPar::compKey(sKey::Position(),2), trcoord_ );
    par.get( IOPar::compKey(sKey::Position(),3), blcoord_ );
    return fs_.usePar( par );
}


defineTranslatorGroup(ImageDef,"Image")
mDefSimpleTranslatorSelector(ImageDef)
mDefSimpleTranslatorioContext(ImageDef,Misc)
defineTranslator(OD,ImageDef,"Image")


const char* ImageDefTranslator::sKeyImageSpecs()
{
    return "Image Specifications";
}


uiString ImageDefTranslatorGroup::sTypeName( int num )
{
    return uiStrings::sImage(num);
}


bool ODImageDefTranslator::read( ImageDef& def, const IOObj& ioobj )
{
    const BufferString specsfnm = ioobj.fullUserExpr();
    IOPar specs;
    if ( !specs.read(specsfnm,sKeyImageSpecs()) )
    {
	errmsg_ = tr("Cannot read Image metadata.");
	return false;
    }

    def.usePar( specs );
    if ( !def.isOK() )
    {
	errmsg_ = tr("Image file '%1' does not exist.").arg(def.getFileName() );
	return false;
    }

    return true;
}


bool ODImageDefTranslator::write( const ImageDef& def, const IOObj& ioobj )
{
    const BufferString specsfnm = ioobj.fullUserExpr();
    IOPar specs;
    def.fillPar( specs );
    return specs.write( specsfnm, sKeyImageSpecs() );
}


bool ODImageDefTranslator::implRename( const IOObj* ioobj,
				       const char* newnm) const
{
    return Translator::implRename( ioobj, newnm );
}


bool ODImageDefTranslator::implRemove( const IOObj* ioobj, bool deep ) const
{
    return Translator::implRemove( ioobj, deep );
}


bool ODImageDefTranslator::readDef( ImageDef& def, const IOObj& ioobj )
{
    PtrMan<Translator> translator = ioobj.createTranslator();
    mDynamicCastGet(ODImageDefTranslator*,imgtr,translator.ptr())
    return imgtr ? imgtr->read( def, ioobj ) : false;
}


bool ODImageDefTranslator::writeDef( const ImageDef& def, const IOObj& ioobj )
{
    PtrMan<Translator> translator = ioobj.createTranslator();
    mDynamicCastGet(ODImageDefTranslator*,imgtr,translator.ptr())
    return imgtr ? imgtr->write( def, ioobj ) : false;
}
