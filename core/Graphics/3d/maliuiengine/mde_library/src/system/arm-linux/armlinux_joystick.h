/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_ARMLINUX_JOYSTICK_H_
#define _MDE_ARMLINUX_JOYSTICK_H_

#include <mde/system/joystick.h>

namespace MDE
{
	class String;
}

namespace MDEImpl
{
	class ARMLinuxJoystick: public MDE::Joystick
	{
	public:
		virtual int getAxisCount();
		virtual float getAxisPosition(int axis);
		virtual int getButtonCount();
		virtual bool isButtonDown(int button);
		virtual MDE::String getClassName();
	};
}


#endif //_MDE_ARMLINUX_JOYSTICK_H_
