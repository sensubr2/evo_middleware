/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_X11_KEYBOARD_H_
#define _MDE_X11_KEYBOARD_H_


#include <mde/system/keyboard.h>
#include <mde/templates/map.h>
#include <mde/templates/array.h>

#include <mde/system/managed.h>

#include <mde/system/file_system.h>
#include <mde/platform.h>

namespace MDEImpl
{
	class X11Keyboard: public MDE::Keyboard
	{
	public:
		X11Keyboard();
		X11Keyboard(Display* x11Display, Window x11Window);
		virtual ~X11Keyboard();

		virtual int getAxisCount();
		virtual float getAxisPosition(MDE::InputDevice::Axis axis);
		virtual bool getSpecialKeyState(SpecialKey key);
		virtual bool getCharacterKeyState(char c);
		virtual MDE::String getClassName();

	private:
		static const int KEYBOARD_AXISES = 2;
		Display* x11Display;
		Window   x11Window;
	
	};
}

#endif //_MDE_X11_KEYBOARD_H_
