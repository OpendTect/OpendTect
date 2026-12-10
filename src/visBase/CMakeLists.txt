#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS Geometry )
set( OD_FOLDER "Visualization (3D)" )

# Commented out: not converted to the backend design yet. Uncomment a
# group (tag at the end) once converted, also in visOSG/visosgpi.cc and
# src/visBase/tests/visbackendfactory.cc.
set( OD_MODULE_SOURCES
	initvisbase.cc
#	visannot.cc	# Leaves
	visaxes.cc
	visaxespart.cc
	visbackend.cc
#	visboxdragger.cc	# Draggers
	viscamera.cc
	viscoord.cc
	visdata.cc
	visdatagroup.cc
	visdataman.cc
#	visdepthtabplanedragger.cc	# Draggers
#	visdragger.cc	# Draggers
	visdrawstyle.cc
	visevent.cc
#	visflatviewer.cc	# Textures
#	visgeomindexedshape.cc	# Shapes
#	visgridlines.cc	# Shapes
#	vishordatahandler.cc	# Horizon
#	vishorizonsection.cc	# Horizon
#	visimagerect.cc	# Shapes
	vislight.cc
#	vislines.cc	# Shapes
#	vismarchingcubessurface.cc	# Shapes
#	vismarkerset.cc	# Shapes
	vismaterial.cc
	visnodebundle.cc
	visnodestate.cc
#	visnormals.cc	# Arrays
	visobject.cc
#	vispointset.cc	# Shapes
	vispolygonoffset.cc
#	vispolygonselection.cc	# Leaves
#	vispolyline.cc	# Shapes
#	visrandompos2body.cc	# Shapes
#	visrandomtrackdragger.cc	# Draggers
#	visrgbatexturechannel2rgba.cc	# Textures
#	visscalebar.cc	# Shapes
	visscene.cc
#	visscenecoltab.cc	# Textures
	visselman.cc
#	visshape.cc	# Shapes
#	vistext.cc	# SimpleNodes
#	vistexturechannel2rgba.cc	# Textures
#	vistexturechannel2voldata.cc	# Textures
#	vistexturecoords.cc	# Arrays
#	vistexturepanelstrip.cc	# Textures
#	vistexturerect.cc	# Textures
	visthumbwheel.cc
#	vistopbotimage.cc	# Shapes
	vistransform.cc
#	vistristripset.cc	# Shapes
#	visvolorthoslice.cc	# Textures
#	visvolrenscalarfield.cc	# Textures
#	viswell.cc	# Shapes
)

set( OD_TEST_PROGS visbackendfactory.cc )

OD_INIT_MODULE()
