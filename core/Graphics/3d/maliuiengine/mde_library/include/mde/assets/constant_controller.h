/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_CONSTANT_CONTROLLER_H_
#define _MDE_CONSTANT_CONTROLLER_H_

#include <mde/assets/controller.h>

namespace MDE
{
	/**
		Represents a constant floating point value.
		Use this class if you want a controller which returns a constant value for all points in time.
		@ingroup Assets
	*/
	class ConstantController: public Controller
	{
	private:	
		/**
			Protected constant value.
			Use sample() to retrieve this value.
		*/
		float value;

		/**
			Protected constructor.
			Use create() to instantiate this class.
			@param value The constant value to return.
		*/
		ConstantController(float value);

	protected:
		/**
			Protected destructor, use release() instead.
		*/
		~ConstantController();
	
	public:
		/**
			Creates a constant controller.
			@param The constant value the controller should have.
			@return A new ConstantController object.
		*/
		static ConstantController* create(float value);

		/**
			Modifies the value of the constant controller.
			@param v The new value the controller should have.
		*/
		void setValue(float v);

		/* Inherited from Controller */
		virtual float sample(float time);
		
		/* Inherited from Object */
		virtual String getClassName();
	};
}

#endif //_MDE_CONSTANT_CONTROLLER_H_
