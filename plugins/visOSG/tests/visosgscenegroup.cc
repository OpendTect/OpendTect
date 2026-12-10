/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

 visBase::OSGNodeBundleGroup raw-node statics, ThumbWheel, Axes and Text2.
 Checks the OSG graph they produce. No viewer, no GPU.

-*/

#include "testprog.h"

#include "osgfontcreator.h"
#include "osgnodebundle.h"
#include "osgthumbwheel.h"
#include "visaxes.h"
#include "visbackend.h"
#include "viscamera.h"
#include "visdata.h"
#include "visobject.h"
#include "vistext.h"
#include "visthumbwheel.h"
#include "vistransform.h"

#include "moddepmgr.h"
#include "notify.h"
#include "thread.h"

#include <osg/Geode>
#include <osg/Group>
#include <osg/StateSet>
#include <osgGeo/AxesNode>
#include <osgGeo/Text>
#include <osgGeo/ThumbWheel>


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


int mTestMainFnName( int argc, char** argv )
{
    mInitTestProg();

    // Runs the visBase init, which loads the backend plugins
    OD::ModDeps().ensureLoaded( "visBase" );
    visBase::DataObject::setVisualizationThread( Threads::currentThread() );

    if ( !testRawNodeStatics() || !testThumbWheel() || !testAxes() ||
	 !testText2() )
	return 1;

    return 0;
}
