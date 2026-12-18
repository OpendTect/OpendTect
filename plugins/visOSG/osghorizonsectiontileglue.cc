/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "osghorizonsectiontileglue.h"
#include "osgcoord.h"
#include "viscoord.h"
#include "osghorizonsection.h"
#include "vishorizonsectiondef.h"
#include "osghorizonsectiontile.h"
#include "osghortileresolutiondata.h"
#include "visosg.h"
#include <osg/PrimitiveSet>
#include <osg/Geometry>
#include <osg/Geode>
#include <osgGeo/LayeredTexture>

namespace visBase
{
HorizonSectionTileGlue::HorizonSectionTileGlue( const char* backendkey )
    : gluegeode_(new osg::Geode)
    , gluegeom_(new osg::Geometry)
    , glueps_(new osg::DrawElementsUShort(osg::PrimitiveSet::TRIANGLE_STRIP,0))
{
    gluevtexarr_ = Coordinates::create( backendkey );
    gluenormalarr_ = Coordinates::create( backendkey );
    refOsgPtr( gluegeode_ );
    refOsgPtr( glueps_ );
    buildOsgGeometry();
}


HorizonSectionTileGlue::~HorizonSectionTileGlue()
{
    removeGlue();
    unRefOsgPtr( glueps_ );
    unRefOsgPtr( glueosgps_ );
    unRefOsgPtr( gluegeode_ );
    setNrTexCoordLayers( 0 );
}


void HorizonSectionTileGlue::removeGlue()
{
    if ( gluegeom_ )
	gluegeom_->removePrimitiveSet( 0,gluegeom_->getNumPrimitiveSets() );

    gluevtexarr_->setEmpty();
    gluenormalarr_->setEmpty();

    for ( int idx=0; idx<gluetxcoords_.size(); idx++ )
	mGetOsgVec2Arr( gluetxcoords_[idx] )->clear();

    if ( glueps_->size() )
	glueps_->clear();
}


void HorizonSectionTileGlue::setNrTexCoordLayers( int nrlayers )
{
    while ( nrlayers > gluetxcoords_.size() )
    {
	gluetxcoords_.push_back( new osg::Vec2Array );
	refOsgPtr( gluetxcoords_.back() );
    }

    while ( nrlayers < gluetxcoords_.size() )
    {
	unRefOsgPtr( gluetxcoords_.back() );
	gluetxcoords_.pop_back();
    }
}


void HorizonSectionTileGlue::buildOsgGeometry()
{
    gluegeode_->addDrawable( gluegeom_ );
    OSGCoordinates* osgcoords =
		dynamic_cast<OSGCoordinates*>( gluevtexarr_.ptr() );
    OSGCoordinates* osgnormals =
		dynamic_cast<OSGCoordinates*>( gluenormalarr_.ptr() );
    gluegeom_->setVertexArray( osgcoords ? osgcoords->osgArray() : nullptr );
    gluegeom_->setNormalArray( osgnormals ? osgnormals->osgArray() : nullptr );
    gluegeom_->setNormalBinding( osg::Geometry::BIND_PER_VERTEX );
    gluegeom_->setDataVariance( osg::Object::DYNAMIC );
    gluegeom_->removePrimitiveSet( 0 , gluegeom_->getNumPrimitiveSets() );
}


void HorizonSectionTileGlue::buildGlue( HorizonSectionTile* thistile,
		    HorizonSectionTile* neighbortile, bool rightneighbor )
{
    datalock_.lock();
    removeGlue();
    datalock_.unLock();

    if ( !neighbortile || !thistile ) return;

    const int cTriangleEndIdx = 3;

    const char thisres = thistile->getActualResolution();
    const char neighborres = neighbortile->getActualResolution();

    const HorizonSectionTile* gluetile =
			    thisres <= neighborres ? thistile : neighbortile;

    if ( gluetile->txunits_.isEmpty() )
	return;

    const char highestres = thisres <= neighborres ? thisres : neighborres;

    if ( thisres == neighborres ) return;

    if( highestres == cNoneResolution ) return;

    osg::StateSet* stateset = gluetile->stateset_;

    const OSGHorizonSection& hrsection = gluetile->hrsection_;
    const int spacing = hrsection.spacing_[highestres];
    const int nrblocks = spacing == 1 ?
			 (int)hrsection.nrcoordspertileside_/spacing :
			 (int)hrsection.nrcoordspertileside_/spacing + 1;

    HorizonSectionTile* tile = const_cast<HorizonSectionTile*>( gluetile );

    const osg::Vec3Array* vtxarr = mGetOsgVec3Arr( tile->getOsgVertexArray() );

    const osg::Vec3Array* normals = mGetOsgVec3Arr( tile->getNormals() );

    setNrTexCoordLayers( gluetile->txcoords_.size() );

    if ( vtxarr->size()<=0 || normals->size()<=0 || gluetxcoords_.size()<=0 )
	return;

    int coordidx = 0;
    int gluepsidx = 0;

    TypeSet<int> triangleidxs;
    TypeSet<Coord3> trianglecoords;
    TypeSet<Coord3> trianglenormals;

    for ( int idx=0; idx<nrblocks; idx++ )
    {
	if ( rightneighbor && gluetile==thistile )
	{
	    coordidx = ( idx+1 )*nrblocks-1;
	}
	else if ( rightneighbor && gluetile== neighbortile )
	{
	    coordidx = idx == 0 ? 0 : idx*nrblocks;
	}
	else if ( !rightneighbor && gluetile == thistile )
	{
	    const int baseidx = (nrblocks - 1)*nrblocks;
	    coordidx = baseidx + idx ;
	}
	else if ( !rightneighbor && gluetile==neighbortile )
	{
	    coordidx = idx;
	}

	if ( mIsOsgVec3Def((*vtxarr)[coordidx]) )
	{
	    Coord3 pos = Conv::to<Coord3>( (*vtxarr)[coordidx]);
	    gluevtexarr_->getDisplayTransformation()->transformBack( pos );

	    if ( vtxarr ) gluevtexarr_->addPos( pos );

	    for ( int tcidx=0; tcidx<gluetxcoords_.size(); tcidx++ )
	    {
		const osg::Vec2Array* tcoords = mGetOsgVec2Arr(
		gluetile->txcoords_[tcidx] );

		mGetOsgVec2Arr( gluetxcoords_[tcidx] )->push_back(
							(*tcoords)[coordidx] );
	    }

	    if ( normals  )
	    {
		const osg::Vec3f osgnmcrd = (*normals)[coordidx];
		Coord3 nmcrd = Conv::to<Coord3>( osgnmcrd );
		if ( transformation_ )
		    transformation_->transformBack( nmcrd );
		gluenormalarr_->addPos( nmcrd );
	    }

	    triangleidxs += gluepsidx;
	    gluepsidx++;

	    if( triangleidxs.size() == cTriangleEndIdx )
		addGlueTrianglePrimitiveSet( triangleidxs );
	}
    }

    if ( gluegeode_ && gluegeom_ && glueps_->size()>=3 )
    {
	datalock_.lock();
	unRefOsgPtr( glueosgps_ );
	glueosgps_ = new osg::DrawElementsUShort( *glueps_ );
	refOsgPtr( glueosgps_ );
	gluegeom_->addPrimitiveSet( glueosgps_ ) ;

	const int maxbuiltin =
		osgGeo::LayeredTexture::maxBuiltinTextureCoords();
	for ( int layeridx=0; layeridx<gluetile->txunits_.size(); layeridx++ )
	{
	    const int unit = gluetile->txunits_[layeridx];
	    if ( unit<0 || unit>=maxbuiltin )
		continue;

	    const int tcidx = mMIN( layeridx, (int)gluetxcoords_.size()-1 );
	    gluegeom_->setTexCoordArray( unit, gluetxcoords_[tcidx] );
	}

	if ( !gluetxcoords_.empty() )
	    gluegeom_->setTexCoordArray( 0, gluetxcoords_[0] );

	gluegeode_->setStateSet( stateset );
	datalock_.unLock();
    }
    else
    {
	removeGlue();
    }
}


void HorizonSectionTileGlue::addGlueTrianglePrimitiveSet(TypeSet<int>& idxs)
{
    if ( !glueps_ ) return;
    if ( idxs.size() !=3 ) return;

    const int pssize = glueps_->size();
    if ( pssize )
	glueps_->push_back( (*glueps_)[pssize-1] );

    for ( int idx = 0; idx<idxs.size(); idx++ )
	glueps_->push_back( idxs[idx] );

    idxs.setEmpty();
}

void HorizonSectionTileGlue::setDisplayTransformation( const mVisTrans* nt )
{
    transformation_ = nt;

    gluevtexarr_->setDisplayTransformation( nt );
    gluenormalarr_->setDisplayTransformation( nt );
    gluegeom_->dirtyBound();
    gluegeom_->dirtyGLObjects();
}

} // namespace visBase
