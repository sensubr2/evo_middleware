/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_OBJECT_MONITOR_H_
#define _MDE_OBJECT_MONITOR_H_

#include <mde/platform.h>
#include <mde/templates/map.h>
#include <mde/templates/string.h>

namespace MDE
{
	class Object;

	/**
		Contains static methods for debugging memory leaks (unreleased objects).
		In order to enable full functionality of the object monitor, the library and user application
		must be compiled with the MDE_ENABLE_OBJECT_MONITOR flag.
		This class is intended for debuging purposes only. When compiling for release and deployment, it
		is reccomended to turn the object monitor off. Proper use of Managed<> and addRef()/release()
		eliminates the need for the object monitor. However, this class is usefull for detecting
		addRef()/release() mismatches while debugging.
		@ingroup System
	*/
	class ObjectMonitor
	{
		/**
			Allows created objects to register with the object monitor, and 
			also allows the object monitor to dispose an object directly.
		*/
		friend class Object;

		/**
			Number of total created objects in the object monitor lifetime
		*/
		static unsigned int objectsCreated;

		/**
			Number of total deleted objects in the object monitor lifetime
		*/
		static unsigned int objectsDeleted;

#ifdef MDE_ENABLE_OBJECT_MONITOR
		/**
			Array containing pointers to all alive objects known to the object monitor
		*/
		static Array<Object*> aliveObjects;

		/**
			Map containing the class names of all objects known to the object monitor
			@see Object::getClassName()
		*/
		static Map<Object*, String> classNames;
#endif
	public:
		/**
			Gets the number of object instances created since the program started.
			@return The number of object instances created since the program started.
		*/
		static unsigned int getCreatedObjectCount();
		
		/**
			Gets the number of object instances disposed since the program started.
			@return The number of object instances disposed since the program started.
		*/
		static unsigned int getDeletedObjectCount();

		/**
			Gets a log string listing all objects still alive.
			In order to enable full functionality of the object monitor, the library and user application
			must be compiled with the MDE_ENABLE_OBJECT_MONITOR flag.
			@return A log string.
		*/
		static String getStatusLog();

		/**
			Returns true if any objects are stil alive and needs to be disposed before the program closes.
			Use getStatusLog() to get a list of all the objects which are still alive (needs the
			MDE_ENABLE_OBJECT_MONITOR preprocessor flag).
			@return Wether or not any objects are still alive.
		*/
		static bool anyAlive();

#ifdef MDE_ENABLE_OBJECT_MONITOR
		/**
			Retrives a list of all objects still alive. (Requires the MDE_ENABLE_OBJECT_MONITOR flag).
			@return A reference to an Array of object pointers.
		*/
		static Array<Object*>& getAliveObjects();
#endif
	};
}

#endif //_MDE_OBJECT_MONITOR_H_
