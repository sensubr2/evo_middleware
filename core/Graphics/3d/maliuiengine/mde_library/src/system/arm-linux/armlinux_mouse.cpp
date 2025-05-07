/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "armlinux_mouse.h"

#include <mde/platform.h>

namespace MDEImpl
{
	int ARMLinuxMouse::getAxisCount()
	{
		return 0;
	}

	float ARMLinuxMouse::getAxisPosition(int axis)
	{
		return 0.0f;
	}

	bool ARMLinuxMouse::isButtonDown(Button button)
	{
		return false;
	}
	
	MDE::String ARMLinuxMouse::getClassName()
	{
		return "Mouse (ARMLinuxMouse)";
	}
}
