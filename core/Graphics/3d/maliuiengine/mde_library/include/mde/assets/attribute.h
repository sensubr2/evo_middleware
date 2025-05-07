/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_ATTRIBUTE_H_
#define _MDE_ATTRIBUTE_H_

#include <mde/system/object.h>
#include <mde/templates/string.h>
#include <mde/assets/animation.h>

namespace MDE
{
	/**
		Represents an attribute of an asset.
		An attribute can be i.e. position, color, view distance, etc. for assets like cameras,
		lights and materials.
		@ingroup Assets
	*/
	class Attribute : public Object
	{
		/**
			Private constructor.
			Use create() to instantiate this class.
			@param compCount The number of components the attribute has.
		*/
		Attribute(unsigned int compCount);
		
		/**
			Private pointer to an animation which animates the attribute.
			Use getAnimation() to retrieve this pointer.
		*/
		Animation* animation;

		/**
			Private number of components.
		*/
		unsigned int componentCount;
	protected:
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		~Attribute();
	public:
		/**
			Creates a new Attribute instance.
			@param componentCount The number of components the attribute should have.
		*/
		static Attribute* create(unsigned int componentCount);
		
		/**
			Semantic name of the attribute.
		*/
		String name;

		/**
			Returns the number of components the attribute has.
			@return the number of components the attribute has.
		*/
		unsigned int getComponentCount();
		
		/**
			Sets the Animation of the attribute.
			@param anim The Animation to assign to the attribute. Must have the same number of components as the attribute.
		*/
		void setAnimation(Animation* anim);

		/**
			Returns the anumation of the attribute.
			@return the anumation of the attribute.
		*/
		Animation* getAnimation();

		/**
			Samples the value of the attribute at a given time.
			@throws MDE::Exception If no animation is set
		*/
		void getValue(float time, float* values);

		/* Inherited from Object */
		String getClassName();
	};
}

#endif //_MDE_ATTRIBUTE_H_
