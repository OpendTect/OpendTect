#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS uiVisBase visSurvey uiTools )
set( OD_IS_PLUGIN TRUE )
set( OD_FOLDER "Visualization (3D)" )
set( OD_USEQT OpenGL )
set( OD_USEOSG TRUE )
list( APPEND OD_MODULE_INCLUDEPATH ${CMAKE_SOURCE_DIR}/include/visOSG )

set( OD_MODULE_SOURCES
	inituiosg.cc
	keybindings.cc
	uiosgpi.cc
	odfontimplementation.cc
	ui3dviewer.cc
	uiglinfo.cc
	uiosgfont.cc
	uiprintscenedlg.cc
)

if ( OD_USE_QOPENGL AND QT_VERSION VERSION_GREATER_EQUAL 6 )
    list( APPEND OD_USEQT OpenGLWidgets )
    list( APPEND OD_MODULE_SOURCES
	odopenglwidget.cc
	odosgviewer.cc
	od3dviewer.cc
    )
    list( APPEND OD_MODULE_COMPILE_DEFINITIONS "OD_USE_QOPENGL" )
    set( OD_MODULE_PROGS od_osgtestapp.cc )
else()
    list( APPEND OD_MODULE_SOURCES
	odgraphicswindow.cc
	ui3dviewerbody.cc
    )

    set( OD_MODULE_PROGS od_osgfileviewer.cc )
endif()

list( APPEND OD_MODULE_INCLUDEPATH ${CMAKE_SOURCE_DIR}/include/uiOSG )

OD_INIT_MODULE()
