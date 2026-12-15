/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgsurvscene.h"

#include "filepath.h"
#include "vistopbotimage.h"
#include "vsgnodebundle.h"

#include <vsg/io/write.h>
#include <vsg/nodes/Group.h>


namespace visSurvey
{

VSGScene::VSGScene()
    : visBase::Scene(visBase::sKeyVSGBackend())
    , Scene(visBase::sKeyVSGBackend())
    , visBase::VSGScene()
{
}


VSGScene::~VSGScene()
{
}


void VSGScene::createTopBotImage( bool istop )
{
    if ( getTopBotImage(istop) )
	return;

    RefMan<visBase::TopBotImage> img =
			visBase::TopBotImage::create( backendKey() );
    if ( !img )
	return;

    img->setUiName( istop ? toUiString("TopImage")
			  : toUiString("BottomImage") );
    img->setDisplayTransformation( utm2disptransform_.ptr() );
    img->turnOn( false );
    ( istop ? topimg_ : botimg_ ) = img;
    if ( vsg::Group* root = sceneRoot() )
    {
	if ( vsg::Node* node = visBase::VSGNodeBundle::node(*img) )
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
