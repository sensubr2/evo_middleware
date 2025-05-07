/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_SYSTEM_H_
#define _MDE_SYSTEM_H_

#include <mde/templates/string.h>
#include <mde/system/object.h>
#include <mde/system/timer.h>
#include <mde/system/input_device.h>
#include <mde/system/keyboard.h>
#include <mde/system/mouse.h>
#include <mde/system/joystick.h>
#include <mde/system/file_system.h>
#include <mde/system/input_stream.h>

namespace MDE
{
	/**
		@defgroup System System Unit
		This module encapsulates all platform specific concepts through abstract interfaces.
	*/

	/* 
		Forward declaration of the Context class, which is in the Graphcis layer.
		The system layer should not include anything from the Graphics layer.
	*/
	class Context;

	/**
		The main interface for the Mali Demo Engine which encapsulates all platform specific concepts.
		Retrieve a System interface for your platform using the create_system_backend() function.
		@ingroup System
	*/
	class System: public Object
	{
	public:
		/**
			Creates an OpenGL rendering context for the current platform.
			@param width Width of the back buffer, in pixels.
			@param height Height of the back buffer, in pixels.
			@return Pointer to a Context interface.
			@throws Throws an Exception object if the creation failed.
		*/
		virtual Context* createContext(unsigned int width, unsigned int height) = 0;
		
		/**
			Creates am OpenGL rendering context on a platform-specific window.
			This overload can be used to embed MDE-controlled OpenGL rendering contexts into other platform
			specific windows. This function will throw an exception if this feature is not implemented for
			the specific platform. On Win32, the window parameter is a HWND. On Linux/X the window parameter
			is a pointer to a Window variable. For other platforms, see the documentation of the specific
			implementation.
			@param window A value of undefined type representing the window (see remarks).
			@return Pointer to a Context in
		*/
		virtual Context* createContext(void* window) = 0;

		/**
			Creates a high resolution timer object.
			@return Pointer to a Timer interface, or NULL if none is available.
		*/
		virtual Timer* createTimer() = 0;

		/**
			Retrieves an input device, if at least one exists.
			The function chooses input devices by the following priority: joystick, 
			keyboard, mouse.
			@return Pointer to an InputDevice interface, or NULL if none is available.
		*/
		virtual InputDevice* createInputDevice() = 0;

		/**
			Retrieves an input device for a particular context, if at least one exists.
			The function chooses input devices by the following priority: joystick, 
			keyboard, mouse.
			@return Pointer to an InputDevice interface, or NULL if none is available.
		*/
		virtual InputDevice* createInputDevice(Context* context) = 0;
		
		/**
			Retrieves the first available joystick in the system.
			@return Pointer to a Joystick interface, or NULL if none is available.
		*/
		virtual Joystick* createJoystick() = 0;

		/**
			Retrieves the first available keyboard in the system.
			@return Pointer to a Keyboard interface, or NULL if none is available.
		*/
		virtual Keyboard* createKeyboard() = 0;

		/**
			Retrieves the first available keyboard in the system for a particular context(display and window).
			@return Pointer to a Keyboard interface, or NULL if none is available.
		*/
		virtual Keyboard* createKeyboard(Context* context) = 0;

		/**
			Retrieves the first available mouse in the system.
			@return Pointer to a Mouse interface, or NULL if none is available.
		*/
		virtual Mouse* createMouse() = 0;

		/**
			Retrieves an interface to the native file system with root as working directory.
			@param root The root of the file system.
			@return Pointer to a FileSystem interface, or NULL if none is available.
		*/
		virtual FileSystem* createFileSystem(String root) = 0;
	};

	/**
		Returns a pointer to a System interface through which all other interfaces can be retrieved.
		This function should typically be called once per application, and the returned interface
		should be released by the user when the application ending its 
		MDE session, by using System::release().
	*/
	System* create_system_backend();
}

#endif //_MDE_SYSTEM_H_
