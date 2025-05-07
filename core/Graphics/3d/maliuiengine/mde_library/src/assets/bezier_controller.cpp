/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/bezier_controller.h>

namespace MDE
{
	BezierController::BezierController(unsigned int keyframeCount)
		: KeyframedController(keyframeCount)
	{
		inTangents.resize(keyframeCount*2);
		outTangents.resize(keyframeCount*2);
	}

	BezierController::~BezierController()
	{

	}

	void BezierController::setKeyframeInTangent(unsigned int index, float x, float y)
	{
		MDE_DEBUG_ASSERT(index < keyframeCount, "Keyframe index out of bounds");
		inTangents[index*2+0] = x;
		inTangents[index*2+1] = y;
	}

	void BezierController::setKeyframeOutTangent(unsigned int index, float x, float y)
	{
		MDE_DEBUG_ASSERT(index < keyframeCount, "Keyframe index out of bounds");
		outTangents[index*2+0] = x;
		outTangents[index*2+1] = y;
	}

	void BezierController::getKeyframeInTangent(unsigned int index, float& x, float& y)
	{
		MDE_DEBUG_ASSERT(index < keyframeCount, "Keyframe index out of bounds");
		x = inTangents[index*2+0];
		y = inTangents[index*2+1];
	}

	void BezierController::getKeyframeOutTangent(unsigned int index, float& x, float& y)
	{
		MDE_DEBUG_ASSERT(index < keyframeCount, "Keyframe index out of bounds");
		x = outTangents[index*2+0];
		y = outTangents[index*2+1];
	}

	float BezierController::interpolate(unsigned int key, float x)
	{
		float p0y = values[key];		
		float p1y = outTangents[key*2+1];		
		float p2y = inTangents[key*2+3];		
		float p3y = values[key+1];

		float mt = 1-x;
		return mt*mt*mt*p0y + 3*x*mt*mt*p1y + 3*x*x*mt*p2y + x*x*x*p3y;
	}

	BezierController* BezierController::create(unsigned int keyframeCount)
	{
		return new BezierController(keyframeCount);
	}

	String BezierController::getClassName()
	{
		return "BezierController";
	}
}
