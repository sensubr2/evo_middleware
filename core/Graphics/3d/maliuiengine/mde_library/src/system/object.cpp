/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/system/object.h>
#include <mde/system/object_monitor.h>
#include <mde/system/membase.h>
#include <stdio.h>

namespace MDE
{
	Object::Object()
	{
		refCount = 1;
#ifdef MDE_ENABLE_OBJECT_MONITOR
		ObjectMonitor::aliveObjects.add(this);
#endif
		ObjectMonitor::objectsCreated++;
	}

	Object::~Object()
	{
#ifdef MDE_ENABLE_OBJECT_MONITOR
		int i = ObjectMonitor::aliveObjects.indexOf(this);
		ObjectMonitor::aliveObjects.removeAt(i);
#endif
		ObjectMonitor::objectsDeleted++;
	}

	unsigned int Object::getRefCount()
	{
		return refCount;
	}

	void Object::dispose()
	{
		delete this;
	}

	void Object::addRef()
	{
		refCount++;
	}

	void Object::release()
	{
#ifdef MDE_ENABLE_OBJECT_MONITOR
		MDE_DEBUG_ASSERT((refCount>0) && (ObjectMonitor::aliveObjects.indexOf(this) != -1), String("Object::release(): Attempting to release a ") + ObjectMonitor::classNames[this] + " which is already deleted.");
		ObjectMonitor::classNames[this] = getClassName();
#endif
		refCount--;
		if (refCount < 1) dispose();
	}
}
