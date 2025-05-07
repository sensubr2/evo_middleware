/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/platform.h>
#include <mde/assets/attribute.h>



namespace MDE
{
	Attribute::Attribute(unsigned int compCount)
	{
		animation = NULL;
		this->componentCount = compCount;
	}

	Attribute::~Attribute()
	{
		if (animation) animation->release();
	}

	Attribute* Attribute::create(unsigned int compCount)
	{
		return new Attribute(compCount);
	}

	
	unsigned int Attribute::getComponentCount()
	{
		return componentCount;
	}

	void Attribute::setAnimation(Animation* anim)
	{
		MDE_CHECK(anim, "animation was NULL");
		if(anim->getComponentCount() != componentCount)
			MDE_GENERAL_ERROR("Invalid coponent count for animation");
		animation = anim;
		animation->addRef();
	}

	Animation* Attribute::getAnimation()
	{
		return animation;
	}

	void Attribute::getValue(float time, float* values)
	{
		MDE_DEBUG_ASSERT(values, "values pointer was NULL");
		if (animation) animation->sample(time, values);
		else MDE_GENERAL_ERROR("The attribute has no animation");
	}
		
	String Attribute::getClassName()
	{
		return "Attribute";
	}
}
