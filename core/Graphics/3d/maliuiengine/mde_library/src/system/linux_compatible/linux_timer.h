/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_LINUX_TIMER_H_
#define _MDE_LINUX_TIMER_H_

#include <mde/system/timer.h>
#include <mde/platform.h>

#include "sys/time.h"

namespace MDEImpl
{
	class LinuxTimer: public MDE::Timer
	{
	public:
		LinuxTimer();
		virtual ~LinuxTimer();
		
		virtual void reset();
		virtual float getTime();
		virtual float getInterval();
		virtual float getFPS();
		virtual MDE::String getClassName();

	private:
		timeval startTime;
		timeval currentTime;

		float lastIntervalTime;
		
		int frameCount;
		float fpsTime;
		float fps;
	};
}

#endif //_MDE_LINUX_TIMER_H_

