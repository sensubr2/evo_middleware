/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_MOUSE_H_
#define _MDE_MOUSE_H_

#include <mde/system/input_device.h>

namespace MDE
{
	/**
		A platform independent interface to mouse input.
		A Mouse interface can be acquired through System::createMouse().
		@ingroup System
	*/
	class Mouse: public InputDevice
	{
	public:
		/**
			Enumeration of all supported mouse buttons 
		*/
		enum Button 
		{ 
			LEFT_BUTTON = 0,
			RIGHT_BUTTON = 1,
			MIDDLE_BUTTON = 2
		};

		/**
			Tells whether a mouse button is pressed or not.
			@param button The mouse button to check.
			@return true if the given mouse button is pressed, false otherwise
			@see Button
		*/
		virtual bool isButtonDown(Button button) = 0;
	};

}

#endif //_MDE_MOUSE_H_
