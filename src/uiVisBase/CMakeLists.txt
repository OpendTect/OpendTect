#________________________________________________________________________
#
# Copyright:	(C) 1995-2026 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS uiBase visBase )
set( OD_FOLDER "Visualization (3D)" )
set( OD_USEQT Widgets )

set( OD_MODULE_SOURCES
	inituivisbase.cc
	ui3dviewerbase.cc
	uivisbackend.cc
)

OD_INIT_MODULE()
