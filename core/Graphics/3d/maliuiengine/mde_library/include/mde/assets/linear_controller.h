/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_LINEAR_CONTROLLER_H_
#define _MDE_LINEAR_CONTROLLER_H_

#include <mde/system/object.h>
#include <mde/assets/keyframed_controller.h>

namespace MDE
{
	/**
		Controller for linear keyframe based animation.
		@ingroup Assets
	*/
	class LinearController: public KeyframedController
	{
	protected:
		/**
			Protected constructor.
			Use create() to instantiate this class.
			@param keyframeCount The number of desired keyframes in the animation.
		*/
		LinearController(unsigned int keyframeCount);
		
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~LinearController();
		
		/* Inherited from KeyframedController */
		virtual float interpolate(unsigned int key, float x);

	public:
		/**
			Creates a new LinearController instance.
			@param keyframeCount The number of desired keyframes in the animation.
			@return A new LinearController object.
		*/
		static LinearController* create(unsigned int keyframeCount);

		/* Inherited from Object */
		virtual String getClassName();
	};
}

#endif //_MDE_LINEAR_CONTROLLER_H_
