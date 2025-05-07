/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TIMER_H_
#define _MDE_TIMER_H_

#include "object.h"

namespace MDE
{
	/**
		Provides a platform independent high resolution timer.
		Note that the timer measures real time, not CPU time.
		Timers can be created using System::createTimer().
		@ingroup System
	*/
	class Timer: public Object
	{
	public:
		/**
			Resets the timer to 0.0f.
		*/
		virtual void reset() = 0;

		/**
			Returns the time passed since object creation or since reset() was last called.
			@return Float containing the current time.
		*/
		virtual float getTime() = 0;

		/**
			Returns the time passed since getInterval() was last called.
			If getInterval() has not been called before, it retrieves the time passed since object creation or since reset() was called.
			@return Float containing the interval.
			
		*/
		virtual float getInterval() = 0;

		/**
			Returns the FPS (Frames Per Second).
			This function must be called once per frame.
			@return Float containing the current FPS.
			
		*/
		virtual float getFPS() = 0;
	};
}

#endif //_MDE_TIMER_H_
