#________________________________________________________________________
#
# Copyright:	(C) 1995-2026 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS
	uiVis
	uiVolumeProcessing
	uiNLA
	uiWellAttrib
	uiEMAttrib
	uiViewer2D
)
set( OD_FOLDER "Base (GUI)" )

# Commented out: not converted to the backend design yet. Uncomment a
# group (tag at the end) once converted.
set( OD_MODULE_SOURCES
	inituiodmain.cc
#	measuretoolman.cc	# Draggers
	odsession.cc
#	uiodannottreeitem.cc	# Shapes
#	uiodannotarrowtreeitem.cc	# Shapes
#	uiodannotimagetreeitem.cc	# Shapes
#	uiodannotscalebaritem.cc	# Shapes
	uiodapplmgr.cc
	uiodapplmgraux.cc
	uiodapplmgrattrvis.cc
	uiodattribtreeitem.cc
#	uiodbodydisplaytreeitem.cc	# Textures
#	uiodcontourtreeitem.cc	# Horizon
	uioddatatreeitem.cc
	uioddisplaytreeitem.cc
#	uiodfaultsettreeitem.cc	# Textures
#	uiodfaulttoolman.cc	# Textures
#	uiodfaulttreeitem.cc	# Textures
	uiodeditattribcolordlg.cc
	uiodhelpmenumgr.cc
	uiodmain.cc
	uiodmenumgr.cc
	uiodscenemgr.cc
	uiodtreeitem.cc
#	uiodemsurftreeitem.cc	# Horizon
#	uiodhortreeitem.cc	# Horizon
#	uiodpicksettreeitem.cc	# Textures
#	uiodplanedatatreeitem.cc	# Textures
#	uiodpseventstreeitem.cc	# Shapes
#	uiodrandlinetreeitem.cc	# Textures
#	uiodseis2dtreeitem.cc	# Textures
	uiodviewer2d.cc
	uiodviewer2dmgr.cc
	uiodviewer2dserver.cc
	uiodviewer2dposgrp.cc
	uiodviewer2dposdlg.cc
	uiodvw2dtreeitem.cc
	uiodvw2dfaulttreeitem.cc
	uiodvw2dfaultsstreeitem.cc
	uiodvw2dfaultss2dtreeitem.cc
	uiodvw2dhor2dtreeitem.cc
	uiodvw2dhor3dtreeitem.cc
#	uiodvw2dpicksettreeitem.cc	# Draggers
	uiodvw2dwigglevararea.cc
	uiodvw2dvariabledensity.cc
#	uiodvolrentreeitem.cc	# Textures
	uiodvolproctreeitem.cc
#	uiodwelltreeitem.cc	# Shapes
	uiodlangmenumgr.cc
	uifirewallprocsetterdlg.cc
	uiserviceclientmgr.cc
)

set( OD_FIREWALL_EXCEPTION_EXEC od_main.cc )
set( OD_FIREWALL_EXECEP_DESC "OpendTect Main Window" )
set( OD_FIREWALL_TYPE OD )

set( OD_MODULE_GUI_PROGS ${OD_FIREWALL_EXCEPTION_EXEC} )
if ( UNIX AND NOT APPLE )
    # visBase method bodies are in the visOSG plugin, loaded at runtime.
    list( APPEND OD_MODULE_LINK_OPTIONS "-Wl,--allow-shlib-undefined" )
endif()
if ( WIN32 )
    # Same GetOSGVersion symbol; MSVC cannot leave it undefined.
    list( APPEND OD_MODULE_EXTERNAL_SYSLIBS
	"${CMAKE_BINARY_DIR}/bin/${OD_PLFSUBDIR}/$<CONFIG>/visOSG$<$<CONFIG:Debug>:d>.lib" )
endif()
if ( WIN32 )
    set( RC_od_main_DESC "OpendTect" )

    set( OD_MODULE_PROGS od_main_console.cc )
    list( APPEND OD_ELEVATED_PERMISSIONS_GUI_PROGS od_FirewallProcSetter.cc )
endif()

OD_INIT_MODULE()
