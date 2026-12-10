/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/


#include "visscenecoltab.h"
#include "coltabindex.h"
#include "coltabmapper.h"
#include "coltabsequence.h"
#include "fontdata.h"
#include "osgfontcreator.h"
#include <osg/Geode>
#include <osg/Geometry>
#include <osg/Version>
#include <osgGeo/ScalarBar>
#include <osgSim/ColorRange>

mCreateFactoryEntry( visBase::SceneColTab );
constexpr int cMinLabels = 5;

namespace visBase
{
SceneColTab::SceneColTab( const char* backendkey )
    : VisualObjectImpl( backendkey, false )
    , osgcolorbar_(new osgGeo::ScalarBar)
    , pixeldensity_(getDefaultPixelDensity())
{
    ref();
    addChild( osgcolorbar_ );

    //Set it to something to avoid osg to look for own font
    setAnnotFont( FontData() );

    osgcolorbar_->setOrientation( osgGeo::ScalarBar::VERTICAL );
    osgcolorbar_->setTitle( "" );
    setColTabSequence( ColTab::Sequence("") );

    setSize( width_, height_ );

    unRefNoDelete();
}


SceneColTab::~SceneColTab()
{
    removeChild( osgcolorbar_ );
}


void SceneColTab::setLegendColor( const OD::Color& col )
{
#define col2f(rgb) float(col.rgb())/255

    osgGeo::ScalarBar::TextProperties tp = osgcolorbar_->getTextProperties();
    tp._color = osg::Vec4( col2f(r), col2f(g), col2f(b), 1.0f );
    osgcolorbar_->setTextProperties( tp );
}


void SceneColTab::setAnnotFont( const FontData& fd )
{
    osgGeo::ScalarBar::TextProperties tp = osgcolorbar_->getTextProperties();
    const float sizefactor = pixeldensity_/getDefaultPixelDensity();
    tp._font = OsgFontCreator::create( fd );
    tp._characterSize = fd.pointSize()*sizefactor;
    osgcolorbar_->setTextProperties( tp );
    fontsize_ = fd.pointSize();
}


void SceneColTab::setOrientation( bool horizontal )
{
    horizontal_ = horizontal;
    osgcolorbar_->setOrientation( horizontal_ ? osgGeo::ScalarBar::HORIZONTAL
					      : osgGeo::ScalarBar::VERTICAL );
}


void SceneColTab::setSize( int width, int height )
{
    width_ = horizontal_ ? std::clamp( width, ColorBarBounds::minHorWidth(),
					      ColorBarBounds::maxHorWidth() )
			 : std::clamp( height, ColorBarBounds::minVertHeight(),
					      ColorBarBounds::maxVertHeight() );
    height_ = horizontal_ ? std::clamp( height, ColorBarBounds::minHorHeight(),
						ColorBarBounds::maxHorHeight() )
			  : std::clamp( width, ColorBarBounds::minVertWidth(),
					       ColorBarBounds::maxVertWidth() );

    aspratio_ = sCast(float,height_) / sCast(float,width_);
    osgcolorbar_->setAspectRatio( aspratio_ );
    osgcolorbar_->setWidth( width_ );
    setPos( getPos() );

    setNumLabels( sequence_.nrSegments()+1 );
}


void SceneColTab::setPos( float x, float y )
{
    osgcolorbar_->setPosition( osg::Vec3( horizontal_? x : x+height_,y,0.0f) );
}


void SceneColTab::setNumLabels( int num )
{
    if ( horizontal_ )
    {
	if ( getMinLabelWidth() <= width_ )
	{
	    const int minlabels = sequence_.hasEqualSegments() ?
				  sequence_.nrSegments()+1 : cMinLabels;
	    osgcolorbar_->setNumLabels( std::max(num,minlabels) );
	}
	else
	    osgcolorbar_->setNumLabels( cMinLabels );
    }
    else
    {
	if ( getMinLabelHeight() <= width_ )
	{
	    const int minlabels = sequence_.hasEqualSegments() ?
				  sequence_.nrSegments()+1 : cMinLabels;
	    osgcolorbar_->setNumLabels( std::max(num,minlabels) );
	}
	else
	    osgcolorbar_->setNumLabels( cMinLabels );
    }
}


int SceneColTab::getLabelCharSize()
{
    return osgcolorbar_->getTextProperties()._characterSize;
}


int SceneColTab::getNumLabels()
{
    return osgcolorbar_->getNumLabels();
}


int SceneColTab::getMinLabelWidth()
{
    float nrlabels = sequence_.nrSegments()+1;
    if ( nrlabels < cMinLabels )
	nrlabels = cMinLabels;

    const float start = rg_.start_;
    const float stop =	mIsZero(rg_.width(false),mDefEps) ? 1 : rg_.stop_;
    const float interval = stop - start;
    const float dist = interval / ( nrlabels - 1 );
    const float lbl = start + dist;
    const BufferString lblstring( lbl );
    const int lblwidth = lblstring.size()*
	    (osgcolorbar_->getTextProperties()._characterSize/mGoldenRatioF);
    const int totalwidth = lblwidth * ( horizontal_ ? nrlabels : 1 );
    return totalwidth;
}


int SceneColTab::getMinLabelHeight()
{
    const int numlabels = sequence_.hasEqualSegments() ? sequence_.nrSegments()
						       : cMinLabels;
    return osgcolorbar_->getTextProperties()._characterSize *
						(horizontal_ ? 1 : numlabels);
}


void SceneColTab::updateSequence()
{
    if ( !isOn() )
	return;

    const int nrcols = 256;
    ColTab::IndexedLookUpTable table( sequence_, nrcols );
    std::vector<osg::Vec4> colors(nrcols);

    mDefParallelCalc4Pars( ColorUpdator, tr("Color update"),
			   std::vector<osg::Vec4>&, colors,
			   const ColTab::IndexedLookUpTable&,table,
			   bool, flipseq,
			   const int&, nrcols )
    mDefParallelCalcBody
    (
	,
	OD::Color col = table_.colorForIndex( flipseq_ ? nrcols_-idx-1 : idx );
	colors_[idx] = osg::Vec4( col2f(r), col2f(g), col2f(b), 1-col2f(t) )
	,
    )

    ColorUpdator colorupdator( nrcols, colors, table, flipseq_, nrcols );
    colorupdator.execute();

    auto* osgcolorrange = new osgSim::ColorRange( rg_.start_,
					   mIsZero(rg_.width(false),mDefEps) ? 1
							  : rg_.stop_, colors );

    osgcolorbar_->setScalarsToColors( osgcolorrange );

    if ( horizontal_ )
	setSize( width_, height_ );
    else
	setSize( height_, width_ );

    const int segments = sequence_.nrSegments();
    setNumLabels( segments+1 );
    requestSingleRedraw();
}


} // namespace visBase
