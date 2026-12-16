/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "osgwell.h"

#include "osgnodebundle.h"
#include "visosg.h"
#include "vispolyline.h"

#include <osg/Geometry>
#include <osg/Node>
#include <osgGeo/PlaneWellLog>
#include <osgGeo/TubeWellLog>
#include <osgGeo/WellLog>


namespace visBase
{

OSGWell::OSGWell()
    : Well(sKeyOSGBackend())
{
    ref();
    createLogDisplays();
    unRefNoDelete();
}


OSGWell::~OSGWell()
{
    if ( track_ && OSGNodeBundle::node(*track_) &&
	 OSGNodeBundle::node(*track_)->getNumParents() > 0 )
	removeChild( track_.ptr() );

    removeLogs();

    if ( leftlogdisplay_ && leftlogdisplay_->getNumParents() > 0 )
	OSGNodeBundleGroup::removeChildNode( *this, leftlogdisplay_ );

    if ( rightlogdisplay_ && rightlogdisplay_->getNumParents() > 0 )
	OSGNodeBundleGroup::removeChildNode( *this, rightlogdisplay_ );

    if ( centerlogdisplay_ && centerlogdisplay_->getNumParents() > 0 )
	OSGNodeBundleGroup::removeChildNode( *this, centerlogdisplay_ );

    unRefOsgPtr( leftlogdisplay_ );
    unRefOsgPtr( rightlogdisplay_ );
    unRefOsgPtr( centerlogdisplay_ );
}


osgGeo::WellLog*& OSGWell::getLogDisplay( Side side )
{
    return (side==Left) ? leftlogdisplay_ :
	   (side==Right) ? rightlogdisplay_ : centerlogdisplay_;
}


const osgGeo::WellLog* OSGWell::getLogDisplay( Side side ) const
{
    return (side==Left) ? leftlogdisplay_ :
	   (side==Right) ? rightlogdisplay_ : centerlogdisplay_;
}


void OSGWell::createLogDisplays()
{
    leftlogdisplay_ = new osgGeo::PlaneWellLog;
    rightlogdisplay_ = new osgGeo::PlaneWellLog;
    centerlogdisplay_ = new osgGeo::PlaneWellLog;

    refOsgPtr( leftlogdisplay_ );
    OSGNodeBundleGroup::addChildNode( *this, leftlogdisplay_ );

    refOsgPtr( centerlogdisplay_ );
    OSGNodeBundleGroup::addChildNode( *this, centerlogdisplay_ );

    refOsgPtr( rightlogdisplay_ );
    OSGNodeBundleGroup::addChildNode( *this, rightlogdisplay_ );
}


void OSGWell::replaceLogDisplay( Side side, bool tube )
{
    osgGeo::WellLog*& log = getLogDisplay( side );
    if ( log )
    {
	OSGNodeBundleGroup::removeChildNode( *this, log );
	unRefAndNullOsgPtr( log );
    }

    osgGeo::WellLog*& logdisplay = getLogDisplay( side );
    if ( tube )
	logdisplay = new osgGeo::TubeWellLog;
    else
	logdisplay = new osgGeo::PlaneWellLog;

    refOsgPtr( logdisplay );
    if ( getLogDisplay(side) )
	OSGNodeBundleGroup::addChildNode( *this, getLogDisplay(side) );
}


void OSGWell::attachLogs( bool yn )
{
    if ( yn )
    {
	OSGNodeBundleGroup::addChildNode( *this, leftlogdisplay_ );
	OSGNodeBundleGroup::addChildNode( *this, rightlogdisplay_ );
	OSGNodeBundleGroup::addChildNode( *this, centerlogdisplay_ );
    }
    else
    {
	OSGNodeBundleGroup::removeChildNode( *this, leftlogdisplay_ );
	OSGNodeBundleGroup::removeChildNode( *this, rightlogdisplay_ );
	OSGNodeBundleGroup::removeChildNode( *this, centerlogdisplay_ );
    }
}


bool OSGWell::logsAttached() const
{
    return ( OSGNodeBundleGroup::childNodeIndex(*this,leftlogdisplay_)!=-1
	|| OSGNodeBundleGroup::childNodeIndex(*this,rightlogdisplay_)!=-1
	|| OSGNodeBundleGroup::childNodeIndex(*this,centerlogdisplay_)!=-1 )
	? true : false;
}


void OSGWell::clearLogDisplay( Side side )
{
    getLogDisplay( side )->clearLog();
}


void OSGWell::clearAllLogDisplays()
{
    leftlogdisplay_->clearLog();
    rightlogdisplay_->clearLog();
    centerlogdisplay_->clearLog();
}


bool OSGWell::beginLogData( Side side, bool rev, bool fillrev,
			    bool fullfilled )
{
    osgGeo::WellLog* logdisplay = getLogDisplay( side );
    if ( !logdisplay )
	return false;

    logdisplay->setRevScale( rev );
    logdisplay->setFillRevScale( fillrev );
    logdisplay->setFullFilled( fullfilled );
    return true;
}


bool OSGWell::addLogPoint( Side side, const Coord3& pos, float val )
{
    osgGeo::WellLog* logdisplay = getLogDisplay( side );
    osg::Vec3Array* logpath = logdisplay->getPath();
    osg::FloatArray* shapelog = logdisplay->getShapeLog();
    if ( !logpath || !shapelog )
	return false;

    logpath->push_back( osg::Vec3d(sCast(float,pos.x_),
				   sCast(float,pos.y_),
				   sCast(float,pos.z_)) );
    shapelog->push_back( val );
    return true;
}


bool OSGWell::addFillPoint( Side side, float val, float depth )
{
    osgGeo::WellLog* logdisplay = getLogDisplay( side );
    osg::FloatArray* filllog = logdisplay->getFillLogValues();
    osg::FloatArray* filldepths = logdisplay->getFillLogDepths();
    if ( !filllog || !filldepths )
	return false;

    filllog->push_back( val );
    filldepths->push_back( depth );
    return true;
}


void OSGWell::endLogData( Side side, float minshape, float maxshape,
			  float minfill, float maxfill )
{
    osgGeo::WellLog* logdisplay = getLogDisplay( side );
    logdisplay->setMaxFillValue( maxfill );
    logdisplay->setMinFillValue( minfill );
    logdisplay->setMaxShapeValue( maxshape );
    logdisplay->setMinShapeValue( minshape );
}


void OSGWell::setLogLineColor( Side side, const OD::Color& col )
{
    osgGeo::WellLog* logdisplay = getLogDisplay( side );
    const osg::Vec4 osgcol = Conv::to<osg::Vec4>( col );
    logdisplay->setLineColor( osgcol );
}


const OD::Color& OSGWell::getLogLineColor( Side side ) const
{
    const osgGeo::WellLog* logdisplay = getLogDisplay( side );
    static OD::Color color;
    const osg::Vec4d& col = logdisplay->getLineColor();
    const int r = mNINT32(col[0]*255);
    const int g = mNINT32(col[1]*255);
    const int b = mNINT32(col[2]*255);
    color.set( sCast(unsigned char,r), sCast(unsigned char,g),
	       sCast(unsigned char,b) );
    return color;
}


void OSGWell::setLogFillColors( Side side, const TypeSet<OD::Color>& colors )
{
    osg::ref_ptr<osg::Vec4Array> clrtable = new osg::Vec4Array;
    for ( int idx=0; idx<colors.size(); idx++ )
    {
	const OD::Color& col = colors[idx];
	const float r = float(col.r()) / 255;
	const float g = float(col.g()) / 255;
	const float b = float(col.b()) / 255;
	clrtable->push_back( osg::Vec4(r,g,b,1.0) );
    }

    osgGeo::WellLog* logdisplay = getLogDisplay( side );
    logdisplay->setFillLogColorTab( clrtable );
}


void OSGWell::setLogDisplaySide( Side side )
{
    const osgGeo::PlaneWellLog::DisplaySide dispside =
	side==Left ? osgGeo::PlaneWellLog::Left :
	side==Right ? osgGeo::PlaneWellLog::Right :
		      osgGeo::PlaneWellLog::Center;

    osgGeo::WellLog* logdisplay = getLogDisplay( side );
    logdisplay->setDisplaySide( dispside );
}


bool OSGWell::getLogDisplayStatus( Side side ) const
{
    osgGeo::WellLog* logdisplay =
	    const_cast<osgGeo::WellLog*>( getLogDisplay(side) );
    return logdisplay->getDisplayStatus();
}


void OSGWell::setRepeatNumber( Side side, unsigned int repeat )
{
    getLogDisplay( side )->setRepeatNumber( repeat );
}


unsigned int OSGWell::getRepeatNumber( Side side ) const
{
    return getLogDisplay( side )->getRepeatNumber();
}


float OSGWell::getRepeatStepImpl( Side side ) const
{
    return getLogDisplay( side )->getRepeatStep();
}


void OSGWell::setRepeatGap( Side side, float gap )
{
    getLogDisplay( side )->setRepeatGap( gap );
}


void OSGWell::setLogFillOn( Side side, bool fill )
{
    getLogDisplay( side )->setLogFill( fill );
}


void OSGWell::setSeisStyle( Side side, bool yn )
{
    getLogDisplay( side )->setSeisLogStyle( yn );
}


bool OSGWell::getSeisStyle( Side side ) const
{
    return getLogDisplay( side )->getSeisLogStyle();
}


void OSGWell::setLogDisplayWidth( Side side, float width )
{
    getLogDisplay( side )->setLogWidth( width );
}


float OSGWell::getLogDisplayWidth( Side side ) const
{
    return getLogDisplay( side )->getLogWidth();
}


void OSGWell::setLogDisplayLineWidth( Side side, int width )
{
    getLogDisplay( side )->setLineWidth( width );
}


int OSGWell::getLogDisplayLineWidth() const
{
    return mNINT32( leftlogdisplay_->getLineWidth() );
}


void OSGWell::showLogDisplay( Side side, bool yn )
{
    getLogDisplay( side )->setShowLog( yn );
}


bool OSGWell::getLogGeometryData( LogStyle style, Side side,
	TypeSet<Coord3>& coords, TypeSet<OD::Color>& colors,
	TypeSet<TypeSet<int> >& pss, TypeSet<Coord3>& normals,
	bool path ) const
{
    const osgGeo::WellLog* logdisplay = getLogDisplay( side );
    if ( !logdisplay )
	return false;

    osg::ref_ptr<osg::Geometry> geom = nullptr;

    if ( style==Welllog || style==Seismic )
    {
	geom = path ? logdisplay->getLogPathGeometry()
		    : logdisplay->getLogGeometry();
    }
    else
	geom = logdisplay->getTubeGeometry();

    if ( !geom )
	return false;

    if ( geom->getNumPrimitiveSets()==0 ||
	 geom->getVertexArray()->getNumElements()==0 )
	return false;

    coords.erase();
    normals.erase();
    colors.erase();
    for ( int idx=0; idx<pss.size(); idx++ )
	pss[idx].erase();
    pss.erase();

    for ( int idx=0; idx<geom->getNumPrimitiveSets(); idx++ )
    {
	const osg::PrimitiveSet* osgps = geom->getPrimitiveSet( idx );
	if ( !osgps || osgps->getNumIndices()==0 )
	    continue;

	TypeSet<int> ps;
	for ( int idy=0; idy<osgps->getNumIndices(); idy++ )
	    ps += osgps->index( idy );

	pss += ps;
    }

    const osg::Vec3Array* vertices =
		mGetOsgVec3Arr( geom->getVertexArray() );
    const osg::Vec3Array* osgnormals =
		mGetOsgVec3Arr( geom->getNormalArray() );
    const osg::Vec4Array* clrarr =
		mGetOsgVec4Arr( geom->getColorArray() );

    for ( int idx=0; idx<vertices->size(); idx++ )
	coords += Conv::to<Coord3>( (*vertices)[idx] );

    for ( int idx=0; idx<osgnormals->size(); idx++ )
	normals += Conv::to<Coord3>( (*osgnormals)[idx] );

    for ( int idx=0; idx<clrarr->size(); idx++ )
	colors += Conv::to<::OD::Color>( (*clrarr)[idx] );

    return true;
}

} // namespace visBase
