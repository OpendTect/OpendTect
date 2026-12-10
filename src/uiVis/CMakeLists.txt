#________________________________________________________________________
#
# Copyright:	(C) 1995-2022 dGB Beheer B.V.
# License:	https://dgbes.com/licensing
#________________________________________________________________________
#

set( OD_MODULE_DEPS uiVisBase visSurvey uiMPE )
set( OD_FOLDER "Visualization (3D)" )

# Commented out: not converted to the backend design yet. Uncomment a
# group (tag at the end) once converted.
set( OD_MODULE_SOURCES
	inituivis.cc
	uiarrowdlg.cc
	uiattribtransdlg.cc
#	uidatapointsetpickdlg.cc	# Draggers
#	uifltdispoptgrp.cc	# Textures
#	uigridlinesdlg.cc	# Textures
	uimarkerstyledlg.cc
	uimaterialdlg.cc
#	uimpeman.cc	# Horizon
#	uipickpropdlg.cc	# Draggers
	uiscenecolorbarmgr.cc
	uistereodlg.cc
	uiscenepropdlg.cc
	uiseedpropdlg.cc
#	uisurvtopbotimg.cc	# Shapes
	uiviscoltabed.cc
#	uivisdatapointsetdisplaymgr.cc	# Shapes
	uivisdirlightdlg.cc
#	uivisemobj.cc	# Horizon
#	uivisisosurface.cc	# Textures
	uivismenuitemhandler.cc
	uivispartserv.cc
	uivispickretriever.cc
#	uivisplanedatadisplaydragprop.cc	# Textures
#	uivispolygonsurfbezierdlg.cc	# Textures
#	uivisslicepos3d.cc	# Textures
	uiviszstretchdlg.cc
)

OD_INIT_MODULE()
