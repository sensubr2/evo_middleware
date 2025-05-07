/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#ifndef _MDE_NOTSUPPORTEDEXCEPTION_H_
#define _MDE_NOTSUPPORTEDEXCEPTION_H_

#include <mde/exceptions/exception.h>

namespace MDE
{
	/**
		Thrown if a feature is not supported by the implementation used.
		Some features are just available for some specific platforms or GL-API's. For instance,
		this exception will be thrown if you try to create a program or shader on an OpenGL1.x
		context.
		@ingroup System
	*/
	class NotSupportedException: public Exception
	{
	public:
		/**
			Constructs a NotSupportedException with the given message.
			@param details Exception test message

		*/
		NotSupportedException(String details);

		/**
			Virtual destructor
		*/
		virtual ~NotSupportedException();
	};
}

#endif //_MDE_NOTSUPPORTEDEXCEPTION_H_
