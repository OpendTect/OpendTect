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
#	visaxes.cc	# SimpleNodes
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
#	visflatviewer.cc	# Other
#	visgeomindexedshape.cc	# Leaves
#	visgridlines.cc	# Other
#	vishordatahandler.cc	# Leaves
#	vishorizonsection.cc	# Leaves
#	visimagerect.cc	# SimpleNodes
	vislight.cc
#	vislines.cc	# Shapes
#	vismarchingcubessurface.cc	# Other
#	vismarkerset.cc	# SimpleNodes
	vismaterial.cc
	visnodebundle.cc
	visnodestate.cc
#	visnormals.cc	# Arrays
#	visobject.cc	# Visuals
#	vispointset.cc	# Shapes
	vispolygonoffset.cc
#	vispolygonselection.cc	# Leaves
#	vispolyline.cc	# Shapes
#	visrandompos2body.cc	# Other
#	visrandomtrackdragger.cc	# Draggers
#	visrgbatexturechannel2rgba.cc	# Textures
#	visscalebar.cc	# Other
	visscene.cc
#	visscenecoltab.cc	# Textures
	visselman.cc
#	visshape.cc	# Shapes
#	vistext.cc	# SimpleNodes
#	vistexturechannel2rgba.cc	# Textures
#	vistexturechannel2voldata.cc	# Textures
#	vistexturecoords.cc	# Arrays
#	vistexturepanelstrip.cc	# Textures
#	vistexturerect.cc	# SimpleNodes
#	vistopbotimage.cc	# Textures
	vistransform.cc
#	vistristripset.cc	# Shapes
#	visvolorthoslice.cc	# Other
#	visvolrenscalarfield.cc	# Leaves
#	viswell.cc	# Leaves
)

set( OD_TEST_PROGS visbackendfactory.cc )

OD_INIT_MODULE()
