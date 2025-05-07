/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#include "armlinux_system.h"

#include "../linux_compatible/linux_timer.h"
#include "../inputdevice_modules/linuxconsole_keyboard/linuxconsole_keyboard.h"
#include <mde/exceptions/exceptions.h>

#include "../../graphics/opengl2.0/opengl20_context.h"
#include "../libc_compatible/libc_file_system.h"
#include "platform_context.h"


namespace MDEImpl
{

	MDE::Context* ARMLinuxSystem::createContext(unsigned int width, unsigned int height)
	{
		return new OpenGL20Context(width, height);
	}

	MDE::Context* ARMLinuxSystem::createContext(void* window)
	{
		MDE_GENERAL_ERROR("Can not create context from a window on a window-less system (arm-linux)");
		return NULL;
	}

	MDE::FileSystem* ARMLinuxSystem::createFileSystem(MDE::String root)
	{
		return new LIBCFileSystem(root);
	}
	
	MDE::Timer* ARMLinuxSystem::createTimer()
	{
		return new LinuxTimer();
	}

	MDE::InputDevice* ARMLinuxSystem::createInputDevice()
	{
		return new LinuxConsoleKeyboard();
	}
	
	MDE::InputDevice* ARMLinuxSystem::createInputDevice(MDE::Context* context)
	{
		return new LinuxConsoleKeyboard();
	}

	MDE::Joystick* ARMLinuxSystem::createJoystick()
	{
		return NULL;
	}

	MDE::Keyboard* ARMLinuxSystem::createKeyboard()
	{
		return new LinuxConsoleKeyboard();
	}

	MDE::Keyboard* ARMLinuxSystem::createKeyboard(MDE::Context* context)
	{
		return new LinuxConsoleKeyboard();
	}

	MDE::Mouse* ARMLinuxSystem::createMouse()
	{
		return NULL;
	}
	

	MDE::String ARMLinuxSystem::getClassName()
	{
		return "System (ARMLinuxSystem)";
	}
}

namespace MDE
{
	System* create_system_backend()
	{
		return new MDEImpl::ARMLinuxSystem;
	}
}

