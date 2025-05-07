/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "linux_timer.h"

#include "sys/time.h"

namespace MDEImpl
{
	LinuxTimer::LinuxTimer()
		: startTime()
		, currentTime()
		, lastIntervalTime(0.0f)
		, frameCount(0)
		, fpsTime(0.0f)
		, fps(0.0f)
	{	
		startTime.tv_sec = 0;
		startTime.tv_usec = 0;
		currentTime.tv_sec = 0;
		currentTime.tv_usec = 0;

		reset();
	}
	
	LinuxTimer::~LinuxTimer()
	{
		
	}

	void LinuxTimer::reset()
	{
		gettimeofday(&startTime, NULL);
		lastIntervalTime = 0.0;

		frameCount = 0;
		fpsTime = 0.0f;
	}

	float LinuxTimer::getTime()
	{
		gettimeofday(&currentTime, NULL);
		float secs		= (currentTime.tv_sec - startTime.tv_sec);
		float msecs		= (float(currentTime.tv_usec - startTime.tv_usec))/1000000.0f;
		return secs+msecs;
	}
	
	float LinuxTimer::getInterval()
	{
		float time = getTime();
		float interval = time - lastIntervalTime;
		lastIntervalTime = time;
		return interval;		
	}
	
	float LinuxTimer::getFPS()
	{
		if (getTime() - fpsTime > 1.0f)
		{
			fps = static_cast<float>(frameCount) / (getTime() - fpsTime);
			frameCount = 0;
			fpsTime = getTime();
		}
		++frameCount;
		return fps;
	}

	MDE::String LinuxTimer::getClassName()
	{
		return "Timer (LinuxTimer)";
	}
}
