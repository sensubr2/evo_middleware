/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_ANIMATION_H_
#define _MDE_ANIMATION_H_

#include <mde/system/object.h>
#include <mde/assets/controller.h>

namespace MDE
{
	/**
		Represents an N-component animation.
		This class holds an animation of any number of components, e.g.:
		<ul>
		<li>1-component light intensity</li>
		<li>3-dimensional position</li>
		<li>4-component color value</li>
		<ul>
		Each component is assigned a Controller object which controls the value as a function of time or other parameters.
		@ingroup Assets
	*/
	class Animation : public Object
	{
	protected:
		/**	
			Protected number of components.
			Use getComponentCount() to retrieve this value.
		*/
		unsigned int componentCount;

		/**
			Protected array of controllers.
			Use setComponentController() and getComponentController() to modify or read this array.
		*/
		Controller** controllers;
		
		/**
			Protected contstructor.
			Use create() to instantiate this class.
			@param componentCount The number of components to animate.
		*/
		Animation(unsigned int componentCount);
		
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~Animation();

	public:
		/**
			Creates a new Animation instance.
			@param componentCount The number of components to animate.
			@return A new Animation instance.
		*/
		static Animation* create(unsigned int componentCount);

		/**
			Returns the component count of a animation.
			@return The component count of the animation.
		*/
		unsigned int getComponentCount();

		/**
			Sets the controller of a component.
			@param component Index of the component to modify
			@param controller The controller object to assign. Must be valid.
		*/
		void setComponentController(unsigned int component, Controller* controller);
		
		/**
			Returns a pointer to the controller used by a component.
			@param component Index of the component to retrieve the controller for.
			@return Pointe rto the controller object used by the component.
		*/
		Controller* getComponentController(unsigned int component);
		
		/**
			Samples the animation at a given timestamp.
			Note that when sampling the animation more than once at the same timestamp, the returned values 
			may still be different. This depends on the implementations of the Controller interfaces assigned
			to the components.
		*/
		virtual void sample(float time, float* values);
		
		/* Inherited from Object */
		virtual String getClassName();
	};
}


#endif //_MDE_ANIMATION_H_
