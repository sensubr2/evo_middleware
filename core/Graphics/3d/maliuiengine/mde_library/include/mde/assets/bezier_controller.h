/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_BEZIER_CONTROLLER_H_
#define _MDE_BEZIER_CONTROLLER_H_

#include <mde/system/object.h>
#include <mde/assets/keyframed_controller.h>

namespace MDE
{
	/**
		Controller for bezier keyframe based animation.
		@ingorup Assets
	*/
	class BezierController: public KeyframedController
	{
	protected:
		/**
			Protected array for holding incomming keyframe tangents.
		*/
		Array<float> inTangents;

		/**
			Protected array for holding outgoing keyframe tangents.
		*/
		Array<float> outTangents;

		/**
			Protected constructor.
			Use create() to instantiate this class.
			@param keyframeCount The number of desired keyframes in the animation.
		*/
		BezierController(unsigned int keyframeCount);
		
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~BezierController();

		/* Inherited from KeyframedAnimation */
		virtual float interpolate(unsigned int key, float x);

	public:
		/**
			Creates a new BezierController instance.
			@param keyframeCount The number of desired keyframes in the animation.
			@return A new BezierController instance.
		*/
		static BezierController* create(unsigned int keyframeCount);

		/**
			Sets the incomming tangent of a keyframe.
			@param index Index of the keyframe to modify.
			@param x X-component of the incoming tangent.
			@param y Y-component of the incoming tangent.
		*/
		void setKeyframeInTangent(unsigned int index, float x, float y);
		
		/**
			Sets the outgoing tangent of a keyframe.
			@param index Index of the keyframe to modify.
			@param x X-component of the outgoing tangent.
			@param y Y-component of the outgoing tangent.
		*/
		void setKeyframeOutTangent(unsigned int index, float x, float y);

		/**
			Gets the incomming tangent of a keyframe.
			@param index Index of the keyframe to get the incomming tangents of.
			@param x Reference to a floating point variable to receive the X-component of the incoming tangent.
			@param y Reference to a floating point variable to receive the Y-component of the incoming tangent.
		*/
		void getKeyframeInTangent(unsigned int index, float& x, float& y);
		
		/**
			Gets the outgoing tangent of a keyframe.
			@param index Index of the keyframe to get the outgoing tangents of.
			@param x Reference to a floating point variable to receive the X-component of the outgoing tangent.
			@param y Reference to a floating point variable to receive the Y-component of the outgoing tangent.
		*/
		void getKeyframeOutTangent(unsigned int index, float& x, float& y);
		
		/* Inherited from Object */
		virtual String getClassName();
	};
}

#endif //_MDE_BEZIER_CONTROLLER_H_
