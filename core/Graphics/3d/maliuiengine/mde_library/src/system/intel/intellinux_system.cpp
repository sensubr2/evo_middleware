/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#include "intellinux_system.h"

#include "../linux_compatible/linux_timer.h"

#include <mde/exceptions/exceptions.h>

#include "../../graphics/opengl2.0/opengl20_context.h"
#include "../libc_compatible/libc_file_system.h"


namespace MDEImpl
{
	MDE::Context* IntelLinuxSystem::createContext(unsigned int width, unsigned int height)
	{
		
		return new OpenGL20Context(width, height);
		
	}

	MDE::Context* IntelLinuxSystem::createContext(void* window)
	{
		MDE_GENERAL_ERROR("Can not create context from a window on linux since the context should have been created before the window)");
		return NULL;
	}
	
	MDE::FileSystem* IntelLinuxSystem::createFileSystem(MDE::String root)
	{
		return new LIBCFileSystem(root);
	}

	MDE::Timer* IntelLinuxSystem::createTimer()
	{
		return new LinuxTimer();
	}

	MDE::InputDevice* IntelLinuxSystem::createInputDevice()
	{
		MDE_GENERAL_ERROR("Can not create Input Device with out a context: Use createInputDevice(Context) to create a device )");
		return NULL;
	}

	MDE::InputDevice* IntelLinuxSystem::createInputDevice(MDE::Context* context)
	{
		MDE_NOT_IMPLEMENTED
		return NULL;
	}

	MDE::Joystick* IntelLinuxSystem::createJoystick()
	{
		MDE_NOT_IMPLEMENTED
		return NULL;
	}

	MDE::Keyboard* IntelLinuxSystem::createKeyboard()
	{
		MDE_GENERAL_ERROR("Can not create Key Board with out a context: Use createKeyboard(Context) to create a keyboard device )");
		return NULL;
	}

	MDE::Keyboard* IntelLinuxSystem::createKeyboard(MDE::Context* context)
	{
		return NULL;
	}

	MDE::Mouse* IntelLinuxSystem::createMouse()
	{
		MDE_NOT_IMPLEMENTED
		return NULL;
	}	

	MDE::String IntelLinuxSystem::getClassName()
	{
		return "System (IntelLinuxSystem)";
	}
}

namespace MDE
{
	System* create_system_backend()
	{
		return new MDEImpl::IntelLinuxSystem;
	}
}

