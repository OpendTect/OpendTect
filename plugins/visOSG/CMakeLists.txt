#________________________________________________________________________
#
# Copyright:	(C) 1995-2026 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS visBase ) # visSurvey: back with group Composition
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
	osgfontcreator.cc
#	osggeomindexedshape.cc	# Shapes
#	osghorizonsection.cc	# Horizon
#	osghorizonsectiontile.cc	# Horizon
#	osghorizonsectiontileglue.cc	# Horizon
#	osghorizontexturehandler.cc	# Horizon
#	osghorthreadworks.cc	# Horizon
#	osghortileresolutiondata.cc	# Horizon
#	osghortilescreatorandupdator.cc	# Horizon
#	osgimagerect.cc	# Shapes
	osglight.cc
#	osgmarkerset.cc	# Shapes
	osgnodestate.cc
#	osgnormals.cc	# Arrays
	osgpolygonoffset.cc
#	osgpolygonselection.cc	# Leaves
#	osgpolyline.cc	# Shapes
#	osgrandomtrackdragger.cc	# Draggers
#	osgrgbatexturechannel2rgba.cc	# Textures
	osgscene.cc
#	osgsurvscene.cc	# Composition
#	osgscenecoltab.cc	# Textures
#	osgshape.cc	# Shapes
#	osgtext.cc	# SimpleNodes
#	osgtexturechannel2rgba.cc	# Textures
#	osgtexturechannels.cc	# Textures
#	osgtexturecoords.cc	# Arrays
#	osgtexturepanelstrip.cc	# Textures
#	osgtexturerect.cc	# Textures
#	osgthumbwheel.cc	# SimpleNodes
#	osgtopbotimage.cc	# Shapes
	osgtransform.cc
#	osgvolorthoslice.cc	# Textures
#	osgvolrenscalarfield.cc	# Textures
#	osgwell.cc	# Shapes
)

set( OD_TEST_PROGS visosgscene.cc visosgvisual.cc visosgscenegroup.cc )
set( OD_MODULE_PROGS od_osgemptyscene.cc )

OD_INIT_MODULE()
if ( OD_ENABLE_BREAKPAD AND EXISTS "${BREAKPAD_DUMPSYMS_EXECUTABLE}" )
    OD_OSGGEO_COPYSYMBOLS( ${OD_MODULE_NAME} )
endif()
