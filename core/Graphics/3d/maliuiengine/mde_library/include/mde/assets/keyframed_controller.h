/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_KEYFRAMED_CONTROLLER_H_
#define _MDE_KEYFRAMED_CONTROLLER_H_

#include <mde/system/object.h>
#include <mde/assets/controller.h>

namespace MDE
{
	/**
		Base class for all keyframe based animation.
		A keyframe based animation is given by a set of timestamps with values. When sampled, the
		nearest keyframes before and after the requested sample time is located, and the virtual
		function interpolate() is called. BezierController and LinearController	extends this class
		and implemets the different interpolation methods.
		@see BezierController
		@see LinearController
		@ingroup Assets
	*/
	class KeyframedController: public Controller
	{
	protected:	
		/**
			Protected array for holding keyframe values.
		*/
		Array<float> values;
		
		/**
			Protected array for holding timestamps values.
		*/
		Array<float> timeStamps;
		
		/**
			Protected number of keyframes.
			Access by using getKeyframeCount()
		*/
		unsigned int keyframeCount;
		
		/**
			Protected internal keyframe position cache.
			This value is used to optimize sampling.
		*/
		unsigned int cache;
		
		/**
			Protected virtual interpolator. 
			This function must be implemented by all subclasses to achieve the desired interpolation method.
			@param key Current keyframe (The last keyframe before of the timestamp).
			@param x The progress between the current keyframe and the next keyframe.
			@return The interpolated value.
		*/
		virtual float interpolate(unsigned int key, float x) = 0;
		
		/**
			Protected constructor.
			Use create() to instantiate this class.
			@param keyframeCount The number of keyframes to initialize with.
		*/
		KeyframedController(unsigned int keyframeCount);
		
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~KeyframedController();
	public:
		
		/**
			Sets the timestamp of a keyframe.
			@param index Index of the keyframe to modify.
			@param time Timestamp to assign to the keyframe.
		*/
		void setKeyframeTime(unsigned int index, float time);
		
		/**
			Sets the value of a keyframe.
			@param index Index of the keyframe to modify.
			@param value Value to assign to the keyframe.
		*/
		void setKeyframeValue(unsigned int index, float value);
		
		/**
			Gets the timestamp of a keyframe.
			@param index Index of the keyframe to get the timestamp of.
			@return The timestamp of the keyframe.
		*/
		float getKeyframeTime(unsigned int index);
		
		/**
			Gets the value of a keyframe.
			@param index Index of the keyframe to get the value of.
			@return The value of the keyframe.
		*/
		float getKeyframeValue(unsigned int index);

		/**
			Returns the number of keyframes in the controller.
			@return the number of keyframes in the controller.
		*/
		unsigned int getKeyframeCount();
		
		/* Inherited from Controller */
		virtual float sample(float time);
	};
}

#endif //_MDE_KEYFRAMED_CONTROLLER_H_
