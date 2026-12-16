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
	measuretoolman.cc
	odsession.cc
	uiodannottreeitem.cc
	uiodannotarrowtreeitem.cc
	uiodannotimagetreeitem.cc
	uiodannotscalebaritem.cc
	uiodapplmgr.cc
	uiodapplmgraux.cc
	uiodapplmgrattrvis.cc
	uiodattribtreeitem.cc
	uiodbodydisplaytreeitem.cc
#	uiodcontourtreeitem.cc	# Horizon
	uioddatatreeitem.cc
	uioddisplaytreeitem.cc
#	uiodfaultsettreeitem.cc	# Horizon
#	uiodfaulttoolman.cc	# Horizon
#	uiodfaulttreeitem.cc	# Horizon
	uiodeditattribcolordlg.cc
	uiodhelpmenumgr.cc
	uiodmain.cc
	uiodmenumgr.cc
	uiodscenemgr.cc
	uiodtreeitem.cc
#	uiodemsurftreeitem.cc	# Horizon
#	uiodhortreeitem.cc	# Horizon
	uiodpicksettreeitem.cc
	uiodplanedatatreeitem.cc
	uiodpseventstreeitem.cc
	uiodrandlinetreeitem.cc
	uiodseis2dtreeitem.cc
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
	uiodvw2dpicksettreeitem.cc
	uiodvw2dwigglevararea.cc
	uiodvw2dvariabledensity.cc
	uiodvolrentreeitem.cc
	uiodvolproctreeitem.cc
	uiodwelltreeitem.cc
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
