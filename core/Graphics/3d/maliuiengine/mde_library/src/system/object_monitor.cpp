/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/system/object_monitor.h>
#include <mde/system/object.h>
#include <mde/platform.h>
#include <stdio.h>

namespace MDE
{
	unsigned int ObjectMonitor::objectsCreated = 0;
	unsigned int ObjectMonitor::objectsDeleted = 0;
#ifdef MDE_ENABLE_OBJECT_MONITOR
	Array<Object*> ObjectMonitor::aliveObjects;
	Map<Object*, String> ObjectMonitor::classNames;
#endif

	String ObjectMonitor::getStatusLog()
	{
		String report = "";
		report += String("Objects created: ") + String((int)objectsCreated) + "\n";
		report += String("Objects deleted: ") + String((int)objectsDeleted) + "\n";
		report += String("Objects still alive: ") + String((int)objectsCreated-(int)objectsDeleted) + "\n\n";

#ifdef  MDE_ENABLE_OBJECT_MONITOR
		for (unsigned int i = 0; i < aliveObjects.getSize(); i++)
		{
			char buf[256];
			sprintf(buf, "0x%08x", (unsigned int)(long long)aliveObjects[i]);
			report += aliveObjects[i]->getClassName() + " at address " + buf + ", " + String((int)aliveObjects[i]->getRefCount()) + " references remains.\n";
		}
#else
		report += "[Object list not available]\nCompile with the MDE_ENABLE_OBJECT_MONITOR flag to get a list of the objects still alive.\n";
#endif

		return report;
	}

	bool ObjectMonitor::anyAlive()
	{
		return (objectsCreated-objectsDeleted) > 0;
	}

#ifdef MDE_ENABLE_OBJECT_MONITOR
	Array<Object*>& ObjectMonitor::getAliveObjects()
	{
		return aliveObjects;
	}
#endif

	unsigned int ObjectMonitor::getCreatedObjectCount()
	{
		return objectsCreated;
	}

	unsigned int ObjectMonitor::getDeletedObjectCount()
	{
		return objectsDeleted;
	}
}

