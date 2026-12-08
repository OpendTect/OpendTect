#________________________________________________________________________
#
# Copyright:	(C) 1995-2026 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS visBase ) # visSurvey: back with group Other
set( OD_IS_PLUGIN yes )
set( OD_FOLDER "Visualization (3D)" )
set( OD_USEOSG TRUE )
list( APPEND OD_MODULE_INCLUDEPATH ${CMAKE_SOURCE_DIR}/include/visOSG )
# Commented out: not converted to the backend design yet. Uncomment a
# group (tag at the end) once converted, also in visOSG/visosgpi.cc and
# src/visBase/tests/visbackendfactory.cc.
set( OD_MODULE_SOURCES
	visosgpi.cc
	osgcamera.cc
	osgcoord.cc
	osgmaterial.cc
	osg.cc
#	osgannot.cc	# Leaves
#	osgaxes.cc	# SimpleNodes
#	osgboxdragger.cc	# Draggers
	osgnodebundle.cc
	osgdataman.cc
#	osgdepthtabplanedragger.cc	# Draggers
#	osgdragger.cc	# Draggers
	osgdrawstyle.cc
	osgevent.cc
#	osggeomindexedshape.cc	# Leaves
#	osghorizonsection.cc	# Leaves
#	osghorizonsectiontile.cc	# Leaves
#	osghorizonsectiontileglue.cc	# Leaves
#	osghorizontexturehandler.cc	# Leaves
#	osghorthreadworks.cc	# Leaves
#	osghortileresolutiondata.cc	# Leaves
#	osghortilescreatorandupdator.cc	# Leaves
#	osgimagerect.cc	# SimpleNodes
	osglight.cc
#	osgmarkerset.cc	# SimpleNodes
	osgnodestate.cc
#	osgnormals.cc	# Arrays
#	osgobject.cc	# Visuals
	osgpolygonoffset.cc
#	osgpolygonselection.cc	# Leaves
#	osgpolyline.cc	# Shapes
#	osgrandomtrackdragger.cc	# Draggers
#	osgrgbatexturechannel2rgba.cc	# Textures
	osgscene.cc
#	osgsurvscene.cc	# Other
#	osgscenecoltab.cc	# Textures
#	osgshape.cc	# Shapes
#	osgtext.cc	# SimpleNodes
#	osgtexturechannel2rgba.cc	# Textures
#	osgtexturechannels.cc	# Textures
#	osgtexturecoords.cc	# Arrays
#	osgtexturepanelstrip.cc	# Textures
#	osgtexturerect.cc	# SimpleNodes
#	osgthumbwheel.cc	# SimpleNodes
#	osgtopbotimage.cc	# Textures
	osgtransform.cc
#	osgvolorthoslice.cc	# Other
#	osgvolrenscalarfield.cc	# Leaves
#	osgwell.cc	# Leaves
)

set( OD_TEST_PROGS visosgscene.cc )
set( OD_MODULE_PROGS od_osgemptyscene.cc )

OD_INIT_MODULE()
if ( OD_ENABLE_BREAKPAD AND EXISTS "${BREAKPAD_DUMPSYMS_EXECUTABLE}" )
    OD_OSGGEO_COPYSYMBOLS( ${OD_MODULE_NAME} )
endif()
