/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 visBase::OSGNodeBundleGroup raw-node statics, ThumbWheel, Axes, Text2,
 Annotation, SceneColTab and PolygonSelection. Checks the OSG graph they
 produce. No viewer, no GPU.

-*/

#include "testprog.h"

#include "osgfontcreator.h"
#include "osgnodebundle.h"
#include "osgscenecoltab.h"
#include "osgthumbwheel.h"
#include "visannot.h"
#include "visaxes.h"
#include "visbackend.h"
#include "viscamera.h"
#include "visdata.h"
#include "visobject.h"
#include "vispolygonselection.h"
#include "vistext.h"
#include "visthumbwheel.h"
#include "vistransform.h"

#include "coltabmapper.h"
#include "coltabsequence.h"
#include "fontdata.h"
#include "iopar.h"
#include "moddepmgr.h"
#include "notify.h"
#include "thread.h"
#include "trckeyzsampling.h"

#include <osg/Geode>
#include <osg/Geometry>
#include <osg/Group>
#include <osg/StateAttribute>
#include <osg/StateSet>
#include <osgGeo/AxesNode>
#include <osgGeo/OneSideRender>
#include <osgGeo/PolygonSelection>
#include <osgGeo/ScalarBar>
#include <osgGeo/Text>
#include <osgGeo/ThumbWheel>
#include <osgSim/ColorRange>


namespace
{

class TestVisual : public visBase::VisualObjectImpl
{
public:
			TestVisual( const char* key )
			    : visBase::VisualObjectImpl(key,false)
			{}
};


struct TestAxes : public visBase::Axes
{
			TestAxes( const char* key )
			    : visBase::Axes(key)
			{}
    bool		hasPart() const		{ return part_; }
};


struct TestPolygonSelection : public visBase::PolygonSelection
{
			TestPolygonSelection()
			    : visBase::PolygonSelection(
					visBase::sKeyOSGBackend())
			{}

    TypeSet<Coord>	pts_;
    void		resetCache()		{ polygonChangeCB(nullptr); }

protected:
    void		applySelectionType(SelectionType) override {}
    void		clearShape() override		{ pts_.erase(); }
    int			nrShapePoints() const override	{ return pts_.size(); }
    void		getShapePoints( TypeSet<Coord>& pts ) const override
			{ pts = pts_; }
    Coord		projectToScreen( const Coord3& c ) const override
			{
			    if ( c.z_ < 0. )
				return Coord::udf();
			    return Coord( c.x_, c.y_ );
			}
    bool		applyPrimaryCamera(visBase::Camera*) override
							{ return true; }
    void		applyHUDCamera(visBase::Camera*) override {}
    void		copyShapeFrom(
			    const visBase::PolygonSelection& ) override {}
};


class WheelWatch : public CallBacker
{
public:
    void		rotCB( CallBacker* cb )
			{
			    mCBCapsuleUnpack(float,ang,cb);
			    last_ = ang;
			    nrcalls_++;
			}

    float		last_	= -1.f;
    int			nrcalls_ = 0;
};


const osg::Node* parentOf( const osg::Node* node )
{
    return node && node->getNumParents()==1 ? node->getParent(0) : nullptr;
}


//! The node of the visual object's children group
const osg::Node* childGroupNode( const visBase::VisualObjectImpl& vis )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( vis, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    return grp && grp->getNumChildren()==1 ? grp->getChild(0) : nullptr;
}

} // namespace


static bool testRawNodeStatics()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<TestVisual> vis = new TestVisual( key );
    const osg::Node* groupnode = visBase::OSGNodeBundle::node( *vis, true );
    const osg::Group* group = groupnode ? groupnode->asGroup() : nullptr;
    const osg::Node* childgrp = childGroupNode( *vis );
    mRunStandardTest( group && childgrp,
		      "The visual has a group with a children group" );

    osg::ref_ptr<osg::Node> raw = new osg::Group;
    mRunStandardTest(
	visBase::OSGNodeBundleGroup::addChildNode(*vis,raw.get()),
	"addChildNode adds the node" );
    mRunStandardTest( parentOf(raw.get())==groupnode &&
		      group->getNumChildren()==2 &&
		      group->getChild(0)==childgrp &&
		      group->getChild(1)==raw.get(),
		      "The raw node sits in the visual's group next to the "
		      "children group" );
    mRunStandardTest(
	visBase::OSGNodeBundleGroup::childNodeIndex(*vis,raw.get())==1,
	"childNodeIndex finds the raw node" );

    vis->getMaterial();
    const osg::StateSet* ss = visBase::OSGNodeBundle::stateSet( *vis );
    mRunStandardTest( ss && ss==group->getStateSet() &&
		      ss->getAttribute(osg::StateAttribute::MATERIAL),
		      "Node states on the group reach the raw node" );

    mRunStandardTest(
	visBase::OSGNodeBundleGroup::removeChildNode(*vis,raw.get()),
	"removeChildNode removes the node" );
    mRunStandardTest(
	visBase::OSGNodeBundleGroup::childNodeIndex(*vis,raw.get())==-1 &&
	raw->getNumParents()==0,
	"childNodeIndex is -1 after removeChildNode" );

    RefMan<visBase::Camera> cam = visBase::Camera::create( key );
    mRunStandardTest( cam.ptr() &&
	!visBase::OSGNodeBundleGroup::addChildNode(*cam,raw.get()) &&
	visBase::OSGNodeBundleGroup::childNodeIndex(*cam,raw.get())==-1 &&
	!visBase::OSGNodeBundleGroup::removeChildNode(*cam,raw.get()),
	"On a non-group object the statics return false/-1" );
    return true;
}


static bool testThumbWheel()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::ThumbWheel> tw = visBase::ThumbWheel::create( key );
    const osg::Node* node = visBase::OSGNodeBundle::node( *tw, true );
    mRunStandardTest( tw && dCast(const osgGeo::ThumbWheel*,node),
		      "ThumbWheel's node is an osgGeo::ThumbWheel" );

    tw->setAngle( 0.25f );
    mRunStandardTest( mIsEqual(tw->getAngle(),0.25f,1e-5f),
		      "ThumbWheel setAngle/getAngle round trip" );

    tw->enableFadeInOut( true );
    mRunStandardTest( tw->isFadeInOutEnabled(),
		      "ThumbWheel enableFadeInOut/isFadeInOutEnabled" );

    WheelWatch watch;
    tw->rotation.notify( mCB(&watch,WheelWatch,rotCB) );
    osg::ref_ptr<visBase::ThumbWheelMessenger> msg =
			new visBase::ThumbWheelMessenger( tw.ptr() );
    osgGeo::ThumbWheelEventNodeVisitor nv( 0.5f );
    (*msg)( nullptr, &nv );
    mRunStandardTest( watch.nrcalls_==1 &&
		      mIsEqual(watch.last_,0.5f,1e-5f),
		      "ThumbWheelMessenger with a 0.5 visitor triggers "
		      "rotation with 0.5" );

    tw = nullptr;
    watch.nrcalls_ = 0;
    osgGeo::ThumbWheelEventNodeVisitor nv2( 0.25f );
    (*msg)( nullptr, &nv2 );
    mRunStandardTest( watch.nrcalls_==0,
		      "After the wheel is deleted the messenger does nothing" );
    return true;
}


static bool testAxes()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Axes> axes = visBase::Axes::create( key );
    const osg::Node* node = visBase::OSGNodeBundle::node( *axes, true );
    const auto* axesnode = dCast(const osgGeo::AxesNode*,node);
    mRunStandardTest( axes && axesnode,
		      "Axes' node is an osgGeo::AxesNode" );

    axes->setRadius( 2.f );
    mRunStandardTest( mIsEqual(axes->getRadius(),2.f,1e-5f),
		      "Axes radius round trip" );
    axes->setLength( 3.f );
    mRunStandardTest( mIsEqual(axes->getLength(),3.f,1e-5f),
		      "Axes length round trip" );
    axes->setSize( 4.f, 5.f );
    mRunStandardTest( mIsEqual(axes->getRadius(),4.f,1e-5f) &&
		      mIsEqual(axes->getLength(),5.f,1e-5f),
		      "Axes size round trip" );

    const float defdpi = visBase::DataObject::getDefaultPixelDensity();
    axes->setPixelDensity( 2.f*defdpi );
    axes->setAnnotationTextSize( 10 );
    mRunStandardTest( mIsEqual(axesnode->getAnnotationTextSize(),20.f,1e-4f),
		      "setAnnotationTextSize after double pixel density "
		      "doubles the node text size" );

    RefMan<TestAxes> testaxes = new TestAxes( key );
    mRunStandardTest( testaxes && testaxes->hasPart() &&
		      testaxes->nodeBundle(),
		      "A TestAxes subclass builds and has a part" );
    return true;
}


static const osg::Geode* textGeode( const visBase::Text2& t2 )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( t2, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    if ( !grp )
	return nullptr;

    for ( unsigned int idx=0; idx<grp->getNumChildren(); idx++ )
    {
	if ( const osg::Geode* geode = grp->getChild(idx)->asGeode() )
	    return geode;
    }

    return nullptr;
}


static bool testText2()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Text2> t2 = visBase::Text2::create( key );
    const osg::Geode* geode = textGeode( *t2 );
    mRunStandardTest( t2 && geode &&
		      geode->getNodeMask()==~visBase::cBBoxTraversalMask() &&
		      !geode->getCullingActive(),
		      "Text2's node is a group holding a Geode with mask "
		      "~cBBoxTraversalMask()" );

    const int idx = t2->addText();
    visBase::Text* txt = t2->text( idx );
    mRunStandardTest( txt && geode->getNumDrawables()==1 &&
		      dCast(const osgGeo::Text*,geode->getDrawable(0)),
		      "addText adds an osgGeo::Text drawable" );

    txt->setText( toUiString("Hello") );
    mRunStandardTest( txt->getText()==toUiString("Hello"),
		      "Text round trip" );

    const OD::Color red( 255, 0, 0 );
    txt->setColor( red );
    mRunStandardTest( txt->getColor()==red, "Colour round trip" );

    const visBase::Text::Justification justs[] = {
	visBase::Text::Left, visBase::Text::Right, visBase::Text::Center,
	visBase::Text::Top, visBase::Text::Bottom, visBase::Text::TopLeft,
	visBase::Text::TopRight, visBase::Text::BottomLeft,
	visBase::Text::BottomRight };
    bool justok = true;
    for ( int j=0; j<9; j++ )
    {
	txt->setJustification( justs[j] );
	if ( txt->getJustification()!=justs[j] )
	    justok = false;
    }

    mRunStandardTest( justok, "All nine justifications round trip" );

    const auto* osgtext = dCast(const osgGeo::Text*,geode->getDrawable(0));
    txt->setCharacterSizeMode( visBase::Text::Screen );
    const float h0 = osgtext->getCharacterHeight();
    txt->setCharacterSizeMode( visBase::Text::Object );
    mRunStandardTest( mIsEqual(osgtext->getCharacterHeight(),h0*10.f,1e-3f),
		      "Screen -> Object multiplies the OSG character height "
		      "by 10" );
    txt->setCharacterSizeMode( visBase::Text::Screen );
    mRunStandardTest( mIsEqual(osgtext->getCharacterHeight(),h0,1e-4f),
		      "Screen -> Object -> Screen restores the OSG "
		      "character size" );

    RefMan<visBase::Transformation> tr =
			visBase::Transformation::create( key );
    tr->setScale( Coord3(2.,2.,2.) );
    txt->setDisplayTransformation( tr.ptr() );
    const Coord3 p( 1., 2., 3. );
    txt->setPosition( p );
    mRunStandardTest( txt->getPosition().sqDistTo(p)<1e-6,
		      "setPosition with a scaling Transformation reads back "
		      "the original" );

    txt->setPosition( p, true );
    const osg::Vec3 osgpos = osgtext->getPosition();
    mRunStandardTest( mIsEqual(osgpos.x(),sCast(float,p.x_),1e-4f) &&
		      mIsEqual(osgpos.y(),sCast(float,p.y_),1e-4f) &&
		      mIsEqual(osgpos.z(),sCast(float,p.z_),1e-4f),
		      "setPosition(p,true) puts p in the OSG text" );

    t2->removeText( txt );
    mRunStandardTest( t2->nrTexts()==0 && geode->getNumDrawables()==0,
		      "removeText empties the geode" );

    t2->addText();
    t2->addText();
    t2->removeAll();
    mRunStandardTest( t2->nrTexts()==0 && geode->getNumDrawables()==0,
		      "removeAll empties the geode" );

    FontData fd;
    mRunStandardTest( !visBase::OsgFontCreator::create(fd) && t2->text(0),
		      "OsgFontCreator::create is null without a creator "
		      "and text still works" );
    return true;
}


static const osg::Geometry* boxGeometry( const visBase::Annotation& annot )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( annot, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    if ( !grp )
	return nullptr;

    for ( unsigned int idx=0; idx<grp->getNumChildren(); idx++ )
    {
	const osg::Geode* geode = grp->getChild(idx)->asGeode();
	if ( !geode || !geode->getNumDrawables() )
	    continue;

	const auto* geom = dCast(const osg::Geometry*,geode->getDrawable(0));
	if ( geom && geom->getName()=="Box" )
	    return geom;
    }

    return nullptr;
}


static const osgGeo::OneSideRender* gridNode(
					const visBase::Annotation& annot )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( annot, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    if ( !grp )
	return nullptr;

    for ( unsigned int idx=0; idx<grp->getNumChildren(); idx++ )
    {
	if ( const auto* osr =
		dCast(const osgGeo::OneSideRender*,grp->getChild(idx)) )
	    return osr;
    }

    return nullptr;
}


static bool vertsMatch( const osg::Vec3Array& verts, const Coord3* exp )
{
    if ( verts.size()!=8 )
	return false;

    for ( int idx=0; idx<8; idx++ )
    {
	if ( !mIsEqual(verts[idx].x(),sCast(float,exp[idx].x_),1e-4f) ||
	     !mIsEqual(verts[idx].y(),sCast(float,exp[idx].y_),1e-4f) ||
	     !mIsEqual(verts[idx].z(),sCast(float,exp[idx].z_),1e-4f) )
	    return false;
    }

    return true;
}


static bool testAnnotation()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::Annotation> annot = visBase::Annotation::create( key );
    const osg::Geometry* box = boxGeometry( *annot );
    const osg::StateSet* ss = visBase::OSGNodeBundle::stateSet( *annot );
    mRunStandardTest( annot && box && ss &&
		      ss->getMode(GL_LIGHTING)==osg::StateAttribute::OFF,
		      "Annotation has a box geometry and GL_LIGHTING off" );

    TrcKeyZSampling tkzs( false );
    tkzs.hsamp_.start_ = BinID( 0, 0 );
    tkzs.hsamp_.stop_ = BinID( 10, 10 );
    tkzs.hsamp_.step_ = BinID( 10, 10 );
    tkzs.zsamp_.set( 0.f, 10.f, 10.f );
    annot->setTrcKeyZSampling( tkzs );

    const Coord3 exp[] = {
	Coord3( 0., 0., 0. ), Coord3( 10., 0., 0. ),
	Coord3( 10., 10., 0. ), Coord3( 0., 10., 0. ),
	Coord3( 0., 0., 10. ), Coord3( 10., 0., 10. ),
	Coord3( 10., 10., 10. ), Coord3( 0., 10., 10. ) };
    const auto* verts = dCast(const osg::Vec3Array*,box->getVertexArray());
    mRunStandardTest( verts && vertsMatch(*verts,exp),
		      "Box geometry has 8 vertices at the TrcKeyZSampling "
		      "corners" );

    RefMan<visBase::Transformation> tr =
			visBase::Transformation::create( key );
    tr->setTranslation( Coord3( 10., 20., 30. ) );
    annot->setDisplayTransformation( tr.ptr() );
    const Coord3 exptr[] = {
	Coord3( 10., 20., 30. ), Coord3( 20., 20., 30. ),
	Coord3( 20., 30., 30. ), Coord3( 10., 30., 30. ),
	Coord3( 10., 20., 40. ), Coord3( 20., 20., 40. ),
	Coord3( 20., 30., 40. ), Coord3( 10., 30., 40. ) };
    mRunStandardTest( vertsMatch(*verts,exptr),
		      "Box vertices follow the display transformation" );

    annot->setDisplayTransformation( nullptr );
    annot->setTrcKeyZSampling( tkzs );

    const visBase::Text2* scaletext = annot->getAnnotTexts();
    const osg::Node* scalenode = scaletext
		? visBase::OSGNodeBundle::node( *scaletext, true ) : nullptr;
    mRunStandardTest( annot->isTextShown() && annot->isScaleShown() &&
		      scalenode && parentOf(scalenode),
		      "The two Text2 nodes are children" );

    annot->showText( false );
    mRunStandardTest( !annot->isTextShown() && annot->isScaleShown() &&
		      parentOf(scalenode),
		      "showText(false) removes the names and isTextShown "
		      "follows" );
    annot->showScale( false );
    mRunStandardTest( !annot->isScaleShown() && !parentOf(scalenode),
		      "showScale(false) removes the scale and isScaleShown "
		      "follows" );
    annot->showText( true );
    annot->showScale( true );

    annot->showGridLines( true );
    const osgGeo::OneSideRender* osr = gridNode( *annot );
    mRunStandardTest( annot->isGridLinesShown() && osr &&
		      osr->getNumDrawables()==6,
		      "showGridLines(true) adds a OneSideRender with 6 "
		      "geometries" );

    // One-side render lines: origin and direction of the box planes, as
    // set after the six drawables were (re)created.
    const osg::Vec3 explpos[] = {
	osg::Vec3(0,0,0), osg::Vec3(10,0,0), osg::Vec3(0,0,0),
	osg::Vec3(0,10,0), osg::Vec3(0,0,0), osg::Vec3(0,0,10) };
    const osg::Vec3 expldir[] = {
	osg::Vec3(1,0,0), osg::Vec3(-1,0,0), osg::Vec3(0,1,0),
	osg::Vec3(0,-1,0), osg::Vec3(0,0,1), osg::Vec3(0,0,-1) };
    bool linesok = osr && osr->getNumDrawables()==6;
    for ( int idx=0; linesok && idx<6; idx++ )
    {
	const osgGeo::Line3 line = osr->getLine( idx );
	if ( (line._pos-explpos[idx]).length()>1e-4f ||
	     (line._dir-expldir[idx]).length()>1e-4f )
	    linesok = false;
    }

    mRunStandardTest( linesok,
		      "OneSideRender lines match the box planes after "
		      "setTrcKeyZSampling" );

    // AxisLayout of 0-10: inl/crl step 2 (5 ticks after skipping start),
    // z step 2.5 (4 ticks). Each tick adds 2 indices to 4 faces.
    const unsigned int expidx[] = { 18, 18, 18, 18, 20, 20 };
    bool idxok = true;
    for ( int idx=0; idx<6; idx++ )
    {
	const auto* geom =
	    dCast(const osg::Geometry*,osr->getDrawable(idx));
	const osg::PrimitiveSet* ps =
	    geom && geom->getNumPrimitiveSets() ? geom->getPrimitiveSet(0)
						: nullptr;
	if ( !ps || ps->getNumIndices()!=expidx[idx] )
	    idxok = false;
    }

    mRunStandardTest( idxok,
		      "Grid-line index counts match a hand count for a "
		      "small survey" );

    IOPar par;
    annot->fillPar( par );
    RefMan<visBase::Annotation> annot2 = visBase::Annotation::create( key );
    mRunStandardTest( annot2 && annot2->usePar(par),
		      "usePar accepts fillPar of the corners" );
    IOPar par2;
    annot2->fillPar( par2 );
    bool cornersok = true;
    for ( int idx=0; idx<8; idx++ )
    {
	BufferString keystr( "Corner " );
	keystr.add( idx );
	double x1, y1, z1, x2, y2, z2;
	if ( !par.get(keystr,x1,y1,z1) || !par2.get(keystr,x2,y2,z2) ||
	     !mIsEqual(x1,x2,1e-4) || !mIsEqual(y1,y2,1e-4) ||
	     !mIsEqual(z1,z2,1e-4) )
	    cornersok = false;
    }

    mRunStandardTest( cornersok,
		      "fillPar/usePar round trip of the corners" );
    return true;
}


static const osgGeo::ScalarBar* scalarBar(
					const visBase::OSGSceneColTab& coltab )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( coltab, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    if ( !grp )
	return nullptr;

    for ( unsigned int idx=0; idx<grp->getNumChildren(); idx++ )
    {
	if ( const auto* bar =
		dCast(const osgGeo::ScalarBar*,grp->getChild(idx)) )
	    return bar;
    }

    return nullptr;
}


static bool testSceneColTab()
{
    RefMan<visBase::SceneColTab> basecoltab =
	visBase::SceneColTab::create( visBase::sKeyOSGBackend() );
    RefMan<visBase::OSGSceneColTab> coltab =
	dCast( visBase::OSGSceneColTab*, basecoltab.ptr() );
    const osgGeo::ScalarBar* bar = scalarBar( *coltab );
    mRunStandardTest( coltab && bar,
		      "OSGSceneColTab's node holds an osgGeo::ScalarBar" );

    coltab->setPos( visBase::SceneColTab::Left );
    mRunStandardTest( !coltab->getOrientation() &&
		      bar->getOrientation()==osgGeo::ScalarBar::VERTICAL,
		      "Left is vertical" );
    coltab->setPos( visBase::SceneColTab::Right );
    mRunStandardTest( !coltab->getOrientation() &&
		      bar->getOrientation()==osgGeo::ScalarBar::VERTICAL,
		      "Right is vertical" );
    coltab->setPos( visBase::SceneColTab::Top );
    mRunStandardTest( coltab->getOrientation() &&
		      bar->getOrientation()==osgGeo::ScalarBar::HORIZONTAL,
		      "Top is horizontal" );
    coltab->setPos( visBase::SceneColTab::Bottom );
    mRunStandardTest( coltab->getOrientation() &&
		      bar->getOrientation()==osgGeo::ScalarBar::HORIZONTAL,
		      "Bottom is horizontal" );

    coltab->setSize( 10, 5 );
    const Geom::Size2D<int> sz = coltab->getSize();
    mRunStandardTest( sz.width()==ColorBarBounds::minHorWidth() &&
		      sz.height()==ColorBarBounds::minHorHeight(),
		      "setSize clamps to ColorBarBounds" );

    FontData fd;
    fd.setPointSize( 12 );
    coltab->setAnnotFont( fd );
    mRunStandardTest( coltab->getLabelCharSize()==12,
		      "getLabelCharSize follows setAnnotFont" );
    const float defdpi = visBase::DataObject::getDefaultPixelDensity();
    coltab->setPixelDensity( 2.f*defdpi );
    mRunStandardTest( coltab->getLabelCharSize()==24,
		      "getLabelCharSize follows pixel density" );

    ColTab::Sequence seq;
    seq.setColor( 0.f, 255, 0, 0 );
    seq.setColor( 1.f, 0, 0, 255 );
    coltab->setColTabSequence( seq );
    ColTab::MapperSetup ms;
    ms.range_ = Interval<float>( 0.f, 1.f );
    coltab->setColTabMapperSetup( ms );
    const auto* range =
	dCast(const osgSim::ColorRange*,bar->getScalarsToColors());
    mRunStandardTest( range && range->getColors().size()==256,
		      "A two-colour sequence gives 256 colours in the "
		      "ColorRange" );
    const osg::Vec4 first = range->getColors().front();
    const osg::Vec4 last = range->getColors().back();
    mRunStandardTest( first.x()>0.9f && last.z()>0.9f,
		      "Unflipped sequence runs red to blue" );

    ms.flipseq_ = true;
    coltab->setColTabMapperSetup( ms );
    range = dCast(const osgSim::ColorRange*,bar->getScalarsToColors());
    mRunStandardTest( range && range->getColors().front().z()>0.9f &&
		      range->getColors().back().x()>0.9f,
		      "Flipped sequence runs blue to red" );

    const osg::Vec4 kept = range->getColors().front();
    coltab->turnOn( false );
    ColTab::Sequence other;
    other.setColor( 0.f, 0, 255, 0 );
    other.setColor( 1.f, 0, 255, 0 );
    coltab->setColTabSequence( other );
    range = dCast(const osgSim::ColorRange*,bar->getScalarsToColors());
    mRunStandardTest( range &&
		      mIsEqual(range->getColors().front().x(),kept.x(),1e-4f) &&
		      mIsEqual(range->getColors().front().y(),kept.y(),1e-4f) &&
		      mIsEqual(range->getColors().front().z(),kept.z(),1e-4f),
		      "turnOn(false) skips updates" );
    return true;
}


static const osgGeo::PolygonSelection* osgPolySel(
				const visBase::PolygonSelection& polsel )
{
    const osg::Node* node = visBase::OSGNodeBundle::node( polsel, true );
    const osg::Group* grp = node ? node->asGroup() : nullptr;
    if ( !grp )
	return nullptr;

    for ( unsigned int idx=0; idx<grp->getNumChildren(); idx++ )
    {
	if ( const auto* sel =
		dCast(const osgGeo::PolygonSelection*,grp->getChild(idx)) )
	    return sel;
    }

    return nullptr;
}


static bool testPolygonSelection()
{
    const char* key = visBase::sKeyOSGBackend();
    RefMan<visBase::PolygonSelection> polsel =
			visBase::PolygonSelection::create( key );
    const osgGeo::PolygonSelection* sel = osgPolySel( *polsel );
    mRunStandardTest( polsel && sel,
		      "PolygonSelection's node holds an "
		      "osgGeo::PolygonSelection" );

    mRunStandardTest( polsel->getSelectionType()==
				visBase::PolygonSelection::Polygon &&
		      sel->getShapeType()==osgGeo::PolygonSelection::Polygon,
		      "Default selection type is Polygon, as the osgGeo node" );

    polsel->setSelectionType( visBase::PolygonSelection::Off );
    mRunStandardTest( polsel->getSelectionType()==
				visBase::PolygonSelection::Off &&
		      sel->getShapeType()==osgGeo::PolygonSelection::Off,
		      "Selection type Off" );
    polsel->setSelectionType( visBase::PolygonSelection::Rectangle );
    mRunStandardTest( polsel->getSelectionType()==
				visBase::PolygonSelection::Rectangle &&
		      sel->getShapeType()==osgGeo::PolygonSelection::Rectangle,
		      "Selection type Rectangle" );
    polsel->setSelectionType( visBase::PolygonSelection::Polygon );
    mRunStandardTest( polsel->getSelectionType()==
				visBase::PolygonSelection::Polygon &&
		      sel->getShapeType()==osgGeo::PolygonSelection::Polygon,
		      "Selection type Polygon" );

    mRunStandardTest( !polsel->hasPolygon() && !polsel->singleSelection() &&
		      !polsel->isInside(Coord3(0.,0.,0.)) &&
		      polsel->includesRange(Coord3(0.,0.,0.),
					    Coord3(1.,1.,1.),false)==0,
		      "hasPolygon, singleSelection, isInside and "
		      "includesRange with no points return false/0" );

    mRunStandardTest( !polsel->copy(),
		      "copy() without a polygon is null" );

    RefMan<TestPolygonSelection> test = new TestPolygonSelection;
    test->pts_ += Coord( 0., 0. );
    test->pts_ += Coord( 4., 0. );
    test->pts_ += Coord( 2., 4. );
    mRunStandardTest( test->hasPolygon() &&
		      test->isInside(Coord3(2.,1.,0.),true) &&
		      !test->isInside(Coord3(10.,10.,0.),true) &&
		      !test->isSelfIntersecting(),
		      "isInside on a TestPolygonSelection triangle" );

    mRunStandardTest( test->includesRange(Coord3(1.5,0.5,0.),
					  Coord3(2.5,1.5,0.),true)==2 &&
		      test->includesRange(Coord3(20.,20.,0.),
					  Coord3(21.,21.,0.),true)==0,
		      "includesRange fully inside and fully outside" );

    mRunStandardTest( test->includesRange(Coord3(1.,1.,-1.),
					  Coord3(2.,2.,-1.),true)==3,
		      "includesRange all box points behind projection" );
    mRunStandardTest( test->includesRange(Coord3(1.5,0.5,-1.),
					  Coord3(2.5,1.5,0.),true)==4,
		      "includesRange some box points behind projection" );

    test->setSelectionType( visBase::PolygonSelection::Off );
    mRunStandardTest( !test->isInside(Coord3(2.,1.,0.),true) &&
		      test->includesRange(Coord3(1.5,0.5,0.),
					  Coord3(2.5,1.5,0.),true)==0,
		      "Selection type Off: isInside false, includesRange 0" );
    test->setSelectionType( visBase::PolygonSelection::Polygon );

    test->isInside( Coord3(2.,1.,0.), true );	// Fills the cache
    test->pts_.erase();
    test->pts_ += Coord( 10., 10. );
    test->pts_ += Coord( 14., 10. );
    test->pts_ += Coord( 12., 14. );
    mRunStandardTest( !test->isInside(Coord3(12.,11.,0.),true),
		      "The polygon cache is kept until polygonFinished" );
    visBase::PolygonSelection::polygonFinished().trigger();
    mRunStandardTest( test->isInside(Coord3(12.,11.,0.),true) &&
		      !test->isInside(Coord3(2.,1.,0.),true),
		      "polygonFinished clears the polygon cache" );

    test->pts_.erase();
    test->pts_ += Coord( 0., 0. );
    test->pts_ += Coord( 2., 2. );
    test->pts_ += Coord( 0., 2. );
    test->pts_ += Coord( 2., 0. );
    test->resetCache();
    mRunStandardTest( test->isSelfIntersecting(),
		      "isSelfIntersecting on a crossing polygon" );
    return true;
}


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    if ( !testRawNodeStatics() || !testThumbWheel() || !testAxes() ||
	 !testText2() || !testAnnotation() || !testSceneColTab() ||
	 !testPolygonSelection() )
	return 1;

    return 0;
}
