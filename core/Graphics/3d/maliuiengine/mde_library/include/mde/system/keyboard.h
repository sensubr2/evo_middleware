/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_KEYBOARD_H_
#define _MDE_KEYBOARD_H_

#include <mde/system/input_device.h>

namespace MDE
{
	/**
		A platform independent interface to keyboard input.
		A Keyboard interface can be acquired through System::createKeyboard().
		@ingroup System
	*/
	class Keyboard: public InputDevice
	{
	public:
		/**
			Enumeration of all supported special keys
		*/
		enum SpecialKey
		{
			KEY_SPACE = 0,
			KEY_RETURN = 1,
			KEY_LEFT = 2,
			KEY_RIGHT = 3,
			KEY_UP = 4,
			KEY_DOWN = 5,
			KEY_ESCAPE = 6
		};

		/**
			Tells whether a special key is pressed or not.
			@param key The special key to check.
			@return true if the given special key is pressed, false otherwise
			@see SpecialKey
		*/
		virtual bool getSpecialKeyState(SpecialKey key) = 0;
		
		/**
			Tells whether a character key is pressed or not.
			@param c char indicating whick character button to check.
			@return true if the given character key is pressed, false otherwise
		*/
		virtual bool getCharacterKeyState(char c) = 0;
		

	};
}

#endif //_MDE_KEYBOARD_H_
