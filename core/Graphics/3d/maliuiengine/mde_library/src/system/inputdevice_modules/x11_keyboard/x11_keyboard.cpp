/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "x11_keyboard.h"

#include <mde/system/system.h>

#include <cstdio>
#include <cstdlib>

#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/kd.h>
#include <termios.h>


namespace MDEImpl
{	
	X11Keyboard::X11Keyboard()
	{
		x11Display = NULL;
		x11Window = (Window)0;
	}
	
	X11Keyboard::X11Keyboard(Display* display, Window window)
	{
		x11Display = display;
		x11Window = window;
	}

	X11Keyboard::~X11Keyboard()
	{
		
		x11Display = NULL;
		x11Window = (Window)0;
	}

	int X11Keyboard::getAxisCount()
	{
		// Two axis' for a keyboard (up/down and left/right)
		return KEYBOARD_AXISES;
	}

	float X11Keyboard::getAxisPosition(MDE::InputDevice::Axis axis)
	{
		MDE_NOT_IMPLEMENTED
		return 0.0f;
	}
	

	bool X11Keyboard::getSpecialKeyState(SpecialKey key)
	{
		KeySym k;
		XEvent e;
		
		// Return if x11Display or x11Window is NULL
		if(x11Display == NULL ||  x11Window == (Window)0)
		{

		    MDE_GENERAL_ERROR("X11 Display and Window not set or found");
		    return false;
		}

		switch (key)
		{
		case MDE::Keyboard::KEY_SPACE: k = XK_KP_Space; break;
		case MDE::Keyboard::KEY_RETURN: k = XK_Return; break;
		case MDE::Keyboard::KEY_LEFT: k = XK_Left; break;
		case MDE::Keyboard::KEY_RIGHT: k = XK_Right; break;
		case MDE::Keyboard::KEY_UP: k = XK_Up; break;
		case MDE::Keyboard::KEY_DOWN: k = XK_Down; break;
		case MDE::Keyboard::KEY_ESCAPE: k = XK_Escape; break;
		default: MDE_GENERAL_ERROR("Invalid SpecialKey enum"); break;
		}
		
		while(XCheckWindowEvent(x11Display,x11Window,KeyPressMask,&e))
		{
			if(e.xkey.keycode == XKeysymToKeycode(x11Display, k))
				return true;
		}
		return false;

	}
	

	bool X11Keyboard::getCharacterKeyState(char c)
	{
		XEvent e;
		
		// Return if x11Display or x11Window is NULL
		if(x11Display == NULL ||  x11Window == (Window)0)
		{

		    MDE_GENERAL_ERROR("X11 Display and Window not set or found");
		    return false;
		}
		
		while(XCheckWindowEvent(x11Display,x11Window,KeyPressMask,&e))
		{
			if(e.xkey.keycode == 'c')
				return true;
		}
		return false;
	}
	
	MDE::String X11Keyboard::getClassName()
	{
		return "Mouse (X11Keyboard)";
	}

}
