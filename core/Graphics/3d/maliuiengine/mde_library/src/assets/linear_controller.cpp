/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/linear_controller.h>

namespace MDE
{
	LinearController::LinearController(unsigned int keyframeCount)
		: KeyframedController(keyframeCount)
	{
	
	}

	LinearController::~LinearController()
	{
	
	}

	float LinearController::interpolate(unsigned int key, float x)
	{
		return (values[key+1]-values[key]) * x + values[key];
	}

	LinearController* LinearController::create(unsigned int keyframeCount)
	{
		return new LinearController(keyframeCount);
	}

	String LinearController::getClassName()
	{
		return "LinearController";
	}
}

