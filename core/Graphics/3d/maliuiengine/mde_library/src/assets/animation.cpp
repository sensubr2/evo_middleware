/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include "mde/assets/animation.h"
#include "mde/platform.h"

#include <math.h>

namespace MDE
{
	Animation::Animation(unsigned int componentCount)
	: componentCount(componentCount)
	{
		MDE_CHECK(componentCount > 0, "Can't create an animation with 0 components");
		controllers = new Controller*[componentCount];
		for (unsigned int i = 0; i < componentCount; i++) controllers[i] = NULL;
	}

	Animation::~Animation()
	{
		for (unsigned int i = 0; i < componentCount; i++) if (controllers[i]) controllers[i]->release();
		delete [] controllers;
	}

	Animation* Animation::create(unsigned int componentCount)
	{
		return new Animation(componentCount);
	}

	unsigned int Animation::getComponentCount()
	{
		return componentCount;
	}

	void Animation::setComponentController(unsigned int component, Controller* controller)
	{
		MDE_CHECK(component < componentCount, "Component index out of bounds");
		controllers[component] = controller;
	}

	Controller* Animation::getComponentController(unsigned int component)
	{
		MDE_DEBUG_ASSERT(component < componentCount, "Component index out of bounds");
		return controllers[component];
	}

	void Animation::sample(float time, float* values)
	{
		for (unsigned int i = 0; i < componentCount; i++)
		{
			if (controllers[i])	values[i] = controllers[i]->sample(time);
			else values[i] = 0.0f;
		}
	}

	String Animation::getClassName()
	{
		return "Animation";
	}
}
