#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS Geometry )
set( OD_FOLDER "Visualization (3D)" )

set( OD_MODULE_SOURCES
	initvisbase.cc
	visannot.cc
	visaxes.cc
	visbackend.cc
	visboxdragger.cc
	viscamera.cc
	viscoord.cc
	visdata.cc
	visdatagroup.cc
	visdataman.cc
	visdepthtabplanedragger.cc
	visdragger.cc
	visdrawstyle.cc
	visevent.cc
	visflatviewer.cc
	visgeomindexedshape.cc
	visgridlines.cc
	vishordatahandler.cc
	vishorizonsection.cc
	visimagerect.cc
	vislight.cc
	vislines.cc
	vismarchingcubessurface.cc
	vismarkerset.cc
	vismaterial.cc
	visnodestate.cc
	visnormals.cc
	visobject.cc
	vispointset.cc
	vispolygonoffset.cc
	vispolygonselection.cc
	vispolyline.cc
	visrandompos2body.cc
	visrandomtrackdragger.cc
	visrgbatexturechannel2rgba.cc
	visscalebar.cc
	visscene.cc
	visscenecoltab.cc
	visselman.cc
	visshape.cc
	vistext.cc
	vistexturechannel2rgba.cc
	vistexturechannel2voldata.cc
	vistexturecoords.cc
	vistexturepanelstrip.cc
	vistexturerect.cc
	vistopbotimage.cc
	vistransform.cc
	vistristripset.cc
	visvolorthoslice.cc
	visvolrenscalarfield.cc
	viswell.cc
)

OD_INIT_MODULE()
