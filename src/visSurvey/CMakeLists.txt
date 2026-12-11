#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS visBase EarthModel MPEEngine Well PreStackProcessing )
set( OD_FOLDER "Visualization (3D)" )

# Commented out: not converted to the backend design yet. Uncomment a
# group (tag at the end) once converted.
set( OD_MODULE_SOURCES
	initvissurvey.cc
#	visarrowdisplay.cc	# Textures
	visaxisdisplay.cc
#	visemobjdisplay.cc	# Textures
#	visemsticksetdisplay.cc	# Textures
#	visfaultdisplay.cc	# Horizon
#	visfaultsetdisplay.cc	# Horizon
#	visfaultsticksetdisplay.cc	# Horizon
#	vishorizon2ddisplay.cc	# Textures
#	vishorizondisplay.cc	# Horizon
#	visimagedisplay.cc	# Shapes
#	vislocationdisplay.cc	# Textures
#	vismarchingcubessurfacedisplay.cc	# Textures
#	vismpeeditor.cc	# Draggers
#	vismpeseedcatcher.cc	# Textures
#	vismultiattribsurvobj.cc	# Textures
#	vispicksetdisplay.cc	# Textures
#	visplanedatadisplay.cc	# Textures
#	vispointsetdisplay.cc	# Geometry
#	vispolygonbodydisplay.cc	# Textures
#	vispolylinedisplay.cc	# Geometry
#	visprestackdisplay.cc	# Textures
#	vispseventdisplay.cc	# Textures
#	visrandomposbodydisplay.cc	# Shapes
#	visrandomtrackdisplay.cc	# Horizon
#	visscalebardisplay.cc	# Shapes
#	visseedpainter.cc	# Textures
#	visseis2ddisplay.cc	# Textures
#	vissower.cc	# Textures
	vissurvobj.cc
	vissurvscene.cc
	vistransmgr.cc
#	visvolumedisplay.cc	# Textures
#	viswelldisplay.cc	# Shapes
)

OD_INIT_MODULE()
