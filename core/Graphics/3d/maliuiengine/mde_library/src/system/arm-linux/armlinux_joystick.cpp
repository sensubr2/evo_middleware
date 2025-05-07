/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "armlinux_joystick.h"

#include <mde/platform.h>
#include <mde/templates/string.h>


namespace MDEImpl
{
	int ARMLinuxJoystick::getAxisCount()
	{
		return 0;
	}

	float ARMLinuxJoystick::getAxisPosition(int axis)
	{
		return 0.0f;
	}

	int ARMLinuxJoystick::getButtonCount()
	{
		return 0;
	}

	bool ARMLinuxJoystick::isButtonDown(int button)
	{
		return false;
	}
	
	MDE::String ARMLinuxJoystick::getClassName()
	{
		return "Joystick (ARMLinuxJoystick)";
	}
}
