/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_CONTROLLER_H_
#define _MDE_CONTROLLER_H_

#include <mde/system/object.h>

namespace MDE
{
	/**
		Represents a floating point value which can be a function of time or other parameters.
		A Controller object is used to control any animateable floating point parameter in a scene graph.
		@ingroup Assets
		@see ConstantController
		@see LinearController
		@see BezierController
		@see KeyframedController
	*/
	class Controller: public Object
	{
	protected:
		/**
			Protected destructor, use release() instead.
		*/
		virtual ~Controller() {}
	public:
		
		/**
			Samples the value of the controller at a given time.
			Note that the controller isn't required to return the same value each time it is called, even though
			the timestamp is equal. How the controller determines its return value is up to the implementation.
		*/
		virtual float sample(float time) = 0;
	};
}

#endif //_MDE_CONTROLLER_H_
