/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#ifndef _MDE_IntelLINUX_SYSTEM_H_
#define _MDE_IntelLINUX_SYSTEM_H_

#include <mde/mde.h>

namespace MDEImpl
{
	class IntelLinuxSystem: public MDE::System
	{
	public:
		
		/**
			Creates an OpenGL rendering context for the current platform.
			@param width Width of the back buffer, in pixels.
			@param height Height of the back buffer, in pixels.
			@return Pointer to a Context interface.
			@throws Throws an Exception object if the creation failed.
		*/
		virtual MDE::Context* createContext(unsigned int width, unsigned int height);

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
		virtual MDE::Context* createContext(void* window);
		
		virtual MDE::Timer* createTimer();
		virtual MDE::InputDevice* createInputDevice();
		virtual MDE::Joystick* createJoystick();
		virtual MDE::InputDevice* createInputDevice(MDE::Context* context);
		virtual MDE::Keyboard* createKeyboard();
		virtual MDE::Mouse* createMouse();
		virtual MDE::Keyboard* createKeyboard(MDE::Context* context);
		virtual MDE::FileSystem* createFileSystem(MDE::String root);
		virtual MDE::String getClassName();
	};
}

#endif //_MDE_IntelLINUX_SYSTEM_H_
