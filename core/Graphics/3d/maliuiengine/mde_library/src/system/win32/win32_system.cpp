/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "win32_system.h"

#include "../../graphics/opengl2.0/opengl20_context.h"
#include "../libc_compatible/libc_file_system.h"
#include "win32_input_devices.h"
#include "win32_timer.h"


namespace MDEImpl
{
	MDE::FileSystem* Win32System::createFileSystem(MDE::String root)
	{
		return new LIBCFileSystem(root);
	}

	MDE::Context* Win32System::createContext(unsigned int width, unsigned int height)
	{
		return new OpenGL20Context(width, height);
	}

	MDE::Context* Win32System::createContext(void* window)
	{
		return new OpenGL20Context(window);
	}
	
	MDE::Timer* Win32System::createTimer()
	{
		return new Win32Timer();
	}

	MDE::InputDevice* Win32System::createInputDevice()
	{
		return new MDEImpl::Win32Keyboard();
	}
	
	MDE::InputDevice* Win32System::createInputDevice(MDE::Context* context)
	{
		return new MDEImpl::Win32Keyboard();
	}

	MDE::Joystick* Win32System::createJoystick()
	{
		return NULL; /* No joystick support yet */
	}

	MDE::Keyboard* Win32System::createKeyboard()
	{
		return new MDEImpl::Win32Keyboard();
	}

	MDE::Keyboard* Win32System::createKeyboard(MDE::Context* context)
	{
		return new MDEImpl::Win32Keyboard();
	}

	MDE::Mouse* Win32System::createMouse()
	{
		return new MDEImpl::Win32Mouse(); /* No mouse support yet */
	}

	MDE::String Win32System::getClassName()
	{
		return "System (Win32System)";
	}
}

namespace MDE
{
	System* create_system_backend()
	{
		return new MDEImpl::Win32System();
	}
}


