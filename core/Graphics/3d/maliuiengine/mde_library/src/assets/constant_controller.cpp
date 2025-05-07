/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/constant_controller.h>

namespace MDE
{
	ConstantController::ConstantController(float value)
	{
		this->value = value;
	}

	ConstantController::~ConstantController()
	{
	}

	ConstantController* ConstantController::create(float value)
	{
		return new ConstantController(value);
	}

	void ConstantController::setValue(float v)
	{
		this->value = v;
	}

	float ConstantController::sample(float time)
	{
		return this->value;
	}

	String ConstantController::getClassName()
	{
		return "ConstantController";
	}

}
