/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_OBJECT_H_
#define _MDE_OBJECT_H_

#include <mde/system/membase.h>
#include <mde/platform.h>
#include <mde/templates/map.h>
#include <mde/templates/string.h>

namespace MDE
{
	/**
		Base class for all library objects.
		@ingroup System
	*/
	class Object : public MemBase
	{
		/**
			Allows created objects to register with the object monitor.
		*/
		friend class ObjectMonitor;
		
		/**
			Number of existing references to this object.
			Modify using addRef() and release().
		*/
		int refCount;

	protected:
		/**
			Virtual destructor.
			This notifies the object monitor that the object is being deleted.	
		*/
		virtual ~Object();

		/**
			Deletes the object.
			This function should be overriden by user-implemented classes, and
			implemented as
			@code
				delete this;
			@endcode
			This is in order to make objects instantiated by the user also deleted
			by the user. This function is protected and should never be called
			directly. Use release() to release an ownership to an object.
		*/
		virtual void dispose();

		/**
			Default constructor, not meant to be called directly.
		*/
		Object();

	public:
		/**	
			Releases an ownership of the object.
			This function decrements the reference (ownership) count of the object.
			If the reference count reaches zero, dispose() is called to self-destruct
			the object.
		*/
		void release();

		/**
			Acquires an ownership of the object.
			This function increments the refrence (ownership) count of the object.
			Use release() to remove the ownership once you are done with the object.
		*/
		void addRef();

		/**
			Returns the name of the class of the object.
			@return The String name of the class of the object.
		*/
		virtual String getClassName() = 0;

		/**
			Returns the number of references left on the object.
			@return The number of references left on the object.
		*/
		unsigned int getRefCount();
	};
}

#endif //_MDE_OBJECT_H_
