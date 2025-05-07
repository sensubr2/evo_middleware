/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include "win32_timer.h"

#include <stdio.h>

namespace MDEImpl
{
	Win32Timer::Win32Timer()
	{
		LARGE_INTEGER l;
		QueryPerformanceFrequency(&l);
		invFreq = 1.0f / l.QuadPart;
		lastInterval = 0.0f;
		frameCount = 0;
		lastFpsUpdate = 0.0f;
		reset();
	}

	void Win32Timer::reset()
	{
		LARGE_INTEGER l;
		QueryPerformanceCounter(&l);
		resetStamp = (((double)l.QuadPart) * invFreq);
	}

	float Win32Timer::getTime()
	{
		LARGE_INTEGER l;
		QueryPerformanceCounter(&l);
		return (float)(((double)l.QuadPart) * invFreq - resetStamp);
	}
	
	float Win32Timer::getInterval()
	{
		float time = getTime();
		float interval = time - lastInterval;
		lastInterval = time;
		return interval;
	}
	
	float Win32Timer::getFPS()
	{
		float time = getTime();
		frameCount++;
		if (time-lastFpsUpdate > 1.0f)
		{
			fps = (float)frameCount / (time-lastFpsUpdate);
			lastFpsUpdate = time;
			frameCount = 0;
		}
		return fps;
	}

	MDE::String Win32Timer::getClassName()
	{
		return "Timer (Win32Timer)";
	}
}