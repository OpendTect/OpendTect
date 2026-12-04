/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgsurvscene.h"

#include "filepath.h"
#include "visvsgtopbotimage.h"
#include "visvsgtransform.h"

#include <vsg/io/write.h>
#include <vsg/nodes/Group.h>


namespace visSurvey
{

VSGScene::VSGScene()
    : visBase::DataObject(visBase::sKeyVSGBackend())
    , visBase::DataObjectGroup(visBase::sKeyVSGBackend())
    , visBase::Scene(visBase::sKeyVSGBackend())
    , Scene(visBase::sKeyVSGBackend())
    , visBase::VSGScene()
{
}


VSGScene::~VSGScene()
{
}


void VSGScene::createTopBotImage( bool istop )
{
    if ( getTopBotImageBase(istop) )
	return;

    RefMan<ODVsg::TopBotImage> img = ODVsg::TopBotImage::create();
    if ( !img )
	return;

    img->setUiName( istop ? toUiString("TopImage")
			  : toUiString("BottomImage") );
    if ( utm2disptransform_ )
    {
	RefMan<ODVsg::Transformation> disp =
					ODVsg::Transformation::create();
	disp->setTranslation( utm2disptransform_->getTranslation() );
	disp->setScale( utm2disptransform_->getScale() );
	Coord3 axis;
	double angle = 0.;
	utm2disptransform_->getRotation( axis, angle );
	disp->setRotation( axis, angle );
	img->setDisplayTransformation( disp.ptr() );
    }

    img->turnOn( false );
    setTopBotImage( istop, img.ptr() );
    if ( vsg::Group* root = sceneRoot() )
    {
	if ( vsg::Node* node = img->vsgNode() )
	    root->addChild( vsg::ref_ptr<vsg::Node>(node) );
    }
}


bool VSGScene::serialize( const char* filename, bool )
{
    vsg::Group* root = sceneRoot();
    if ( !root )
	return true;

    FilePath fp( filename );
    fp.setExtension( serializeExtension(), true );
    return vsg::write( vsg::ref_ptr<vsg::Node>(root),
		       vsg::Path(fp.fullPath().buf()) );
}

} // namespace visSurvey
