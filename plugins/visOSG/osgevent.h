#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visosgmod.h"

#include "osgnodebundle.h"
#include "visbackend.h"
#include "visevent.h"

namespace osg { class Node; }


namespace visBase
{

class EventCatchHandler;

mExpClass(visOSG) OSGEventCatcher : public EventCatcher
{
public:
			mDefaultFactoryInstantiation( EventCatcher,
				OSGEventCatcher, sKeyOSGBackend(),
				::toUiString("OSG") )

    const char*		backendKey() const override
			{ return sFactoryKeyword(); }

protected:
			OSGEventCatcher();
			~OSGEventCatcher();

private:
    osg::Node*		osgnode_		= nullptr;
    EventCatchHandler*	eventcatchhandler_	= nullptr;
};

} // namespace visBase
