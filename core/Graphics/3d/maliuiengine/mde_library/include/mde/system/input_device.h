/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_INPUT_DEVICE_H_
#define _MDE_INPUT_DEVICE_H_

#include <mde/system/object.h>
#include <mde/vecmath/vec2.h>

namespace MDE
{
	/**
		A platform independent interface to general n-axis input devices.
		An input device can be a keyboard (axis controlled by arrow keys), a mouse (axis controlled
		by movement of the mouse), or a joystick (axis controlled by the sticks on the joystick).
		InputDevices can be acquired using System::createKeyboard().
		@ingroup System
	*/
	class InputDevice: public Object
	{
	public:
		enum Axis
		{
			X_AXIS = 0,
			Y_AXIS = 1
		};
		/**
			Returns the number of axis found in this InputDevice
			@return The number of axis found on this InputDevice
		*/
		virtual int getAxisCount() = 0;

		/**
			Gets the position of the requested axis, in the interval [-1.0f, 1.0f]
			@param The index of the desired axis
			@return the current position of the given axis
		*/
		virtual float getAxisPosition(Axis axis) = 0;
	};
}

#endif //_MDE_INPUT_DEVICE_H_
