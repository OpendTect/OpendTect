#________________________________________________________________________
#
# Copyright:	(C) 1995-2026 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS visBase visSurvey )
set( OD_IS_PLUGIN yes )
set( OD_FOLDER "Visualization (3D)" )
set( OD_USEOSG TRUE )
list( APPEND OD_MODULE_INCLUDEPATH ${CMAKE_SOURCE_DIR}/include/visOSG )
set( OD_MODULE_SOURCES
	visosgpi.cc
	osgcamera.cc
	osgcoord.cc
	osgmaterial.cc
	osg.cc
	osgannot.cc
	osgaxes.cc
	osgboxdragger.cc
	osgdatagroup.cc
	osgdataobject.cc
	osgdataman.cc
	osgdepthtabplanedragger.cc
	osgdragger.cc
	osgdrawstyle.cc
	osgevent.cc
	osggeomindexedshape.cc
	osghorizonsection.cc
	osghorizonsectiontile.cc
	osghorizonsectiontileglue.cc
	osghorizontexturehandler.cc
	osghorthreadworks.cc
	osghortileresolutiondata.cc
	osghortilescreatorandupdator.cc
	osgimagerect.cc
	osglight.cc
	osgmarkerset.cc
	osgnodestate.cc
	osgnormals.cc
	osgobject.cc
	osgpolygonoffset.cc
	osgpolygonselection.cc
	osgpolyline.cc
	osgrandomtrackdragger.cc
	osgrgbatexturechannel2rgba.cc
	osgscene.cc
	osgsurvscene.cc
	osgscenecoltab.cc
	osgshape.cc
	osgtext.cc
	osgtexturechannel2rgba.cc
	osgtexturechannels.cc
	osgtexturecoords.cc
	osgtexturepanelstrip.cc
	osgtexturerect.cc
	osgthumbwheel.cc
	osgtopbotimage.cc
	osgtransform.cc
	osgvolorthoslice.cc
	osgvolrenscalarfield.cc
	osgwell.cc
)

OD_INIT_MODULE()
if ( OD_ENABLE_BREAKPAD AND EXISTS "${BREAKPAD_DUMPSYMS_EXECUTABLE}" )
    OD_OSGGEO_COPYSYMBOLS( ${OD_MODULE_NAME} )
endif()
