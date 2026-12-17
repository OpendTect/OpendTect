/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "odplugin.h"
#include "bufstring.h"
#include "envvars.h"
#include "indexedshape.h"
#include "legal.h"
#include "osgannot.h"
#include "osgaxes.h"
#include "osgboxdragger.h"
#include "osgcamera.h"
#include "osgcoord.h"
#include "osgdepthtabplanedragger.h"
#include "osgrandomtrackdragger.h"
#include "osgrgbatexturechannel2rgba.h"
#include "osgdragger.h"
#include "osgdrawstyle.h"
#include "osgscene.h"
#include "osgscenecoltab.h"
#include "osgshape.h"
#include "osgevent.h"
#include "osghorizonsection.h"
#include "osgimagerect.h"
#include "osglight.h"
#include "osgmarkerset.h"
#include "osgmaterial.h"
#include "osgnormals.h"
#include "osgpolygonoffset.h"
#include "osgpolygonselection.h"
#include "osgsurvscene.h"	// Composition
#include "osgtext.h"
#include "osgtexturechannel2rgba.h"
#include "osgtexturechannels.h"
#include "osgtexturepanelstrip.h"
#include "osgtexturerect.h"
#include "osgtexturecoords.h"
#include "osgthumbwheel.h"
#include "osgtopbotimage.h"
#include "osgtransform.h"
#include "osgvolorthoslice.h"
#include "osgvolrenscalarfield.h"
#include "osgwell.h"
#include "settings.h"
#include "uistring.h"
#include "osgnodebundle.h"
#include "osgpolyline.h"
#include "visrgbatexturechannel2rgba.h"
#include "vistexturechannel2rgba.h"

#include <osgGeo/LayeredTexture>
#include <osg/DisplaySettings>
#include <osg/Notify>
#include <osg/Version>


static uiString* osgLegalText()
{
    uiString* res = new uiString;
    *res = toUiString(
"Copyright (C) 2015  Robert Osfield\n"
"\n"
"This library is free software; you can redistribute it and/or\n"
"modify it under the terms of the GNU Lesser General Public\n"
"License as published by the Free Software Foundation; either\n"
"version 2.1 of the License, or (at your option) any later version.\n"
"\n"
"This library is distributed in the hope that it will be useful,\n"
"but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
"MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU\n"
"Lesser General Public License for more details.\n"
"\n"
"%1"
).arg( lgplV3Text() );
    return res;
}


static uiString* openGLLegalText()
{
    uiString* res = new uiString;
    *res = toUiString(
   "Copyright (c) 2013-2016 The Khronos Group Inc.\n"
   "\n"
   "Permission is hereby granted, free of charge, to any person obtaining a\n"
   "copy of this software and/or associated documentation files (the\n"
   "\"Materials\"), to deal in the Materials without restriction, including\n"
   "without limitation the rights to use, copy, modify, merge, publish,\n"
   "distribute, sublicense, and/or sell copies of the Materials, and to\n"
   "permit persons to whom the Materials are furnished to do so, subject to\n"
   "the following conditions:\n"
   "\n"
   "The above copyright notice and this permission notice shall be included\n"
   "in all copies or substantial portions of the Materials.\n");
    return res;
}


static void initOSGRuntime()
{
    const BufferString osgnotif( GetEnvVar("OSG_NOTIFY_LEVEL") );
    const BufferString osgnotif2( GetEnvVar("OSGNOTIFYLEVEL") );
    if ( osgnotif.isEmpty() && osgnotif2.isEmpty() )
#ifdef __debug__
	setNotifyLevel( osg::WARN );
#else
	setNotifyLevel( osg::ALWAYS );
#endif

    int maxsize = -1;
    mSettUse( get, "dTect", "Max texture size override", maxsize );
    osgGeo::LayeredTexture::overrideGraphicsContextMaxTextureSize( maxsize );

#if OSG_MIN_VERSION_REQUIRED(3,6,3)
    const char* textshader = GetEnvVar( "OD_TEXT_SHADER" );
    if ( textshader )
	osg::DisplaySettings::instance()->setTextShaderTechnique( textshader );
#endif
}


mDefODPluginEarlyLoad(visOSG)
mDefODPluginInfo(visOSG)
{
    static PluginInfo retpi( "OpenSceneGraph visuals",
			     "Scene-graph implementation (OSG)" );
    return &retpi;
}


mDefODInitPlugin(visOSG)
{
    visBase::registerBackend( visBase::sKeyOSGBackend() );

    visBase::OSGNodeBundle::initClass();
    visBase::OSGAnnotation::initClass();
    visBase::OSGAxesPart::initClass();
    visBase::OSGBoxDragger::initClass();
    visBase::OSGColTabTextureChannel2RGBA::initClass();
    visBase::OSGCamera::initClass();
    visBase::OSGCoordinates::initClass();
    visBase::OSGDepthTabPlaneDragger::initClass();
    visBase::OSGRandomTrackDragger::initClass();
    visBase::OSGRGBATextureChannel2RGBA::initClass();
    visBase::OSGDragger::initClass();
    visBase::OSGDrawStyle::initClass();
    visBase::OSGEventCatcher::initClass();
    visBase::OSGHorizonSection::initClass();
    visBase::OSGImageRect::initClass();
    visBase::OSGLight::initClass();
    visBase::OSGMarkerSet::initClass();
    visBase::OSGMaterial::initClass();
    visBase::OSGNormals::initClass();
    visBase::OSGPolyLine3DPart::initClass();
    visBase::OSGOrthogonalSlice::initClass();
    visBase::OSGPolygonOffset::initClass();
    visBase::OSGPolygonSelection::initClass();
    visBase::OSGScene::initClass();
    visSurvey::OSGScene::initClass();	// Composition
    visBase::OSGSceneColTab::initClass();
    visBase::OSGShapePart::initClass();
    visBase::OSGText2::initClass();
    visBase::OSGTexturePanelStrip::initClass();
    visBase::OSGTextureRectangle::initClass();
    visBase::OSGTextureChannels::initClass();
    visBase::OSGTextureCoords::initClass();
    visBase::OSGThumbWheel::initClass();
    visBase::OSGTopBotImage::initClass();
    visBase::OSGTransformation::initClass();
    visBase::OSGVolumeRenderScalarField::initClass();
    visBase::OSGVolumeRenderScalarField::registerShadingQuery();
    visBase::OSGWell::initClass();
    initOSGRuntime();

    Geometry::PrimitiveSetCreator::setCreator(
				new visBase::OSGPrimitiveSetCreator );
    visBase::ColTabTextureChannel2RGBA::initClass();
    visBase::RGBATextureChannel2RGBA::initClass();

    legalInformation().addCreator( osgLegalText, "OpenSceneGraph" );
    legalInformation().addCreator( openGLLegalText, "OpenGL" );
    return nullptr;
}
