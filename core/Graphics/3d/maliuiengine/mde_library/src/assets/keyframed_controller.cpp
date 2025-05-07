/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/keyframed_controller.h>

namespace MDE
{
	KeyframedController::KeyframedController(unsigned int keyframeCount)
	{
		values.resize(keyframeCount);
		timeStamps.resize(keyframeCount);
		this->keyframeCount = keyframeCount;
	}

	KeyframedController::~KeyframedController()
	{

	}

	void KeyframedController::setKeyframeTime(unsigned int index, float time)
	{
		MDE_CHECK(index < keyframeCount, "Keyframe index out of bounds");
		timeStamps[index] = time;
	}

	void KeyframedController::setKeyframeValue(unsigned int index, float value)
	{
		MDE_CHECK(index < keyframeCount, "Keyframe index out of bounds");
		values[index] = value;
	}

	float KeyframedController::getKeyframeTime(unsigned int index)
	{
		MDE_DEBUG_ASSERT(index < keyframeCount, "Keyframe index out of bounds");
		return timeStamps[index];
	}

	float KeyframedController::getKeyframeValue(unsigned int index)
	{
		MDE_DEBUG_ASSERT(index < keyframeCount, "Keyframe index out of bounds");
		return values[index];
	}

	float KeyframedController::sample(float time)
	{
		// Handling special cases
		if (keyframeCount < 1) return 0.0f;
		if (time <= timeStamps[0]) 
		{
			return values[0];
		}
		if (time >= timeStamps[keyframeCount-1])
		{
			return values[keyframeCount-1];
		}

		// If cached position is at the end of the animation, reset it
		if (cache > keyframeCount-1) cache = 0;

		// If cache is invalid, find new positoin
		while (!((timeStamps[cache] < time) && (timeStamps[cache+1] >= time)))
		{
			if (time <= timeStamps[cache]) cache--;
			else cache++;
		}

		float t = timeStamps[cache];
		float dt = timeStamps[cache+1]-t;
		float x = (time-t) / dt;
		return interpolate(cache, x);
	}

	unsigned int KeyframedController::getKeyframeCount()
	{
		return keyframeCount;
	}
}

