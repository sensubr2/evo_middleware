/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_MANAGED_H_
#define _MDE_MANAGED_H_

#include <mde/system/object.h>

namespace MDE
{
	/**
		Ensures proper reference counting and object monitoring of an MDE::Object.
		Encapsulating an MDE::Object pointer into this class makes sure that your 
		object is properly released when the Managed object leaves scope.
		If one Managed object is assigned to another Managed object, the contained
		object is not released until all Managed objects are out of scope or deleted.
		@ingroup System
	*/
	template <class T> class Managed
	{
		/**
			Pointer to the object that is being managed
		*/
		T* object;
	public:

		/**
			Constructs a managed object around the given object.
			When this object is destructed, the contained object will have its reference counter decremented.
			@param object Pointer to the object we are going to manage.
		*/
		Managed(T* _object)
		{
			this->object = _object;
		}
		
		/**
			Creates a managed object around another managed object.
			@param managedObject reference to the Managed we are going to manage
		*/
		Managed(const Managed<T>& managedObject)
		{
			this->object = managedObject.object;
			this->object->addRef();
		}
		
		/**
			Destructor - Decreases the reference counter of the contained object.
		*/
		~Managed()
		{
			object->release();
		}
		
		/**
			Enables access to the contained object as a pointer.
			@return pointer to the contained object
		*/
		T* operator ->()
		{
			return object;
		}
		
		/**
			Returns a pointer to the contained object
			@return Pointer to the contained object
		*/
		operator T*()
		{
			return object;
		}
	};
}


#endif //_MDE_MANAGED_H_
