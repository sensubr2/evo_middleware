/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_WIN32_SYSTEM_H_
#define _MDE_WIN32_SYSTEM_H_

#include <mde/mde.h>

namespace MDEImpl
{
	class Win32System: public MDE::System
	{
	public:
		virtual MDE::Context* createContext(unsigned int width, unsigned int height);
		virtual MDE::Context* createContext(void* window);
		virtual MDE::Timer* createTimer();
		virtual MDE::InputDevice* createInputDevice();
		virtual MDE::InputDevice* createInputDevice(MDE::Context* context);
		virtual MDE::Joystick* createJoystick();
		virtual MDE::Keyboard* createKeyboard();
		virtual MDE::Keyboard* createKeyboard(MDE::Context* context);
		virtual MDE::Mouse* createMouse();
		virtual MDE::FileSystem* createFileSystem(MDE::String root);
		virtual MDE::String getClassName();
	};
}

#endif //_MDE_WIN32_SYSTEM_H_
