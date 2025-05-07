/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_WIN32_TIMER_H_
#define _MDE_WIN32_TIMER_H_

#include <mde/system/timer.h>
#include <mde/platform.h>

namespace MDEImpl
{
	class Win32Timer: public MDE::Timer
	{
		double resetStamp;
		double invFreq;
		float lastInterval;
		float lastFpsUpdate;
		int frameCount;
		float fps;
	public:
		Win32Timer();
		virtual void reset();
		virtual float getTime();
		virtual float getInterval();
		virtual float getFPS();
		virtual MDE::String getClassName();
	};
}


#endif
