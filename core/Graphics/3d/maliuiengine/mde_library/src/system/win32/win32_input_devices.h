/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_WIN32_INPUT_DEVICES_H_
#define _MDE_WIN32_INPUT_DEVICES_H_

#include <mde/vecmath/vecmath.h>
#include <mde/system/keyboard.h>
#include <mde/system/mouse.h>
#include <mde/system/joystick.h>
#include <windows.h>
#include <windowsx.h>

namespace MDEImpl
{
	LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
			
	class Win32Joystick: public MDE::Joystick
	{
	public:
		virtual int getAxisCount();
		virtual float getAxisPosition(Axis axis);
		virtual int getButtonCount();
		virtual bool isButtonDown(int button);
		virtual MDE::String getClassName();
	};

	class Win32Mouse: public MDE::Mouse
	{
	public:
		virtual int getAxisCount();
		virtual float getAxisPosition(Axis axis);
		virtual bool isButtonDown(Button button);
		virtual MDE::String getClassName();
	};

	class Win32Keyboard: public MDE::Keyboard
	{
	public:
		virtual int getAxisCount();
		virtual float getAxisPosition(Axis axis);
		virtual bool getSpecialKeyState(SpecialKey key);
		virtual bool getCharacterKeyState(char c);
		virtual MDE::String getClassName();
	};
}


#endif
