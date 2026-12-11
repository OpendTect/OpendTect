/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "moddepmgr.h"

//#include "visfaultdisplay.h"	// Horizon
//#include "visfaultsetdisplay.h"	// Horizon
//#include "visfaultsticksetdisplay.h"	// Horizon
//#include "vishorizon2ddisplay.h"	// Textures
//#include "vishorizondisplay.h"	// Horizon
//#include "vismarchingcubessurfacedisplay.h"	// Textures
//#include "vismpeeditor.h"	// Draggers
//#include "vismpeseedcatcher.h"	// Textures
//#include "vispicksetdisplay.h"	// Textures
//#include "visplanedatadisplay.h"	// Textures
//#include "vispolygonbodydisplay.h"	// Textures
//#include "vispolylinedisplay.h"	// Geometry
//#include "visprestackdisplay.h"	// Textures
//#include "vispseventdisplay.h"	// Textures
//#include "visrandomposbodydisplay.h"	// Shapes
//#include "visrandomtrackdisplay.h"	// Horizon
//#include "visseis2ddisplay.h"	// Textures
#include "vissurvscene.h"
//#include "visvolumedisplay.h"	// Textures
//#include "viswelldisplay.h"	// Shapes


mDefModInitFn(visSurvey)
{
    mIfNotFirstTime( return );

    // visSurvey::FaultDisplay::initClass();	// Horizon
    // visSurvey::FaultSetDisplay::initClass();	// Horizon
    // visSurvey::FaultStickSetDisplay::initClass();	// Horizon
    // visSurvey::Horizon2DDisplay::initClass();	// Textures
    // visSurvey::HorizonDisplay::initClass();	// Horizon
    // visSurvey::MarchingCubesDisplay::initClass();	// Textures
    // visSurvey::MPEEditor::initClass();	// Draggers
    // visSurvey::MPEClickCatcher::initClass();	// Textures
    // visSurvey::PickSetDisplay::initClass();	// Textures
    // visSurvey::RandomPosBodyDisplay::initClass();	// Shapes
    // visSurvey::PlaneDataDisplay::initClass();	// Textures
    // visSurvey::PolygonBodyDisplay::initClass();	// Textures
    // visSurvey::PolyLineDisplay::initClass();	// Geometry
    // visSurvey::PreStackDisplay::initClass();	// Textures
    // visSurvey::PSEventDisplay::initClass();	// Textures
    // visSurvey::RandomTrackDisplay::initClass();	// Horizon
    // visSurvey::Seis2DDisplay::initClass();	// Textures
    visSurvey::Scene::initClass();
    // visSurvey::VolumeDisplay::initClass();	// Textures
    // visSurvey::WellDisplay::initClass();	// Shapes
}
