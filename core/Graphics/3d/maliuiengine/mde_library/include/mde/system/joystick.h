/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_JOYSTICK_H_
#define _MDE_JOYSTICK_H_

#include <mde/system/input_device.h>

namespace MDE
{
	/**
		A platform independent interface to joysticks.
		Joysticks can be acquired using System::createJoystick().
		@ingroup System
	*/
	class Joystick: public InputDevice
	{
	public:
		/**
			Returns the number of buttons found on the joystick
			@return The number of buttons on the joystick
		*/
		virtual int getButtonCount() = 0;

		/**
			Tells whether a joystick button is pressed or not.
			@param button The index of the button to check.
			@return true if the button is pressed, false otherwise
		*/
		virtual bool isButtonDown(int button) = 0;
	};
}

#endif //_MDE_JOYSTICK_H_
