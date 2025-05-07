/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_EXCEPTION_H_
#define _MDE_EXCEPTION_H_

#include <mde/templates/string.h>

namespace MDE
{
	/**
		Base class for all exceptions
		@ingroup System
	*/
	class Exception
	{
		/**
			String containing the message assigned to this exception.
			Access using getMessage().
		*/

	public:
        String message;

        /**
			Constructs an exception, with a message created by using the given parameters.
			@param msg A text description of the exception
			@param function The function the exception occured in. May be retrieved by using the __FUNCTION__ macro or equvalent.
			@param file The file the exception occured in. May be retrieved by using the __FILE__ macro or equvalent.
			@param line The line number the exception occured on. May be retrieved by using the __LINE__ macro or equvalent.
		*/
		Exception(String msg, String function, String file, int line);

		/**
			Constructs an exception with the given message.
			@param Text message of the exception.
		*/
		Exception(String msg);

		/**
			Virtual destructor
		*/
		virtual ~Exception();

		/**
			Returns the message associated with the exception.
			@return The exception message.
		*/
		virtual String getMessage();
	};
}

#endif //_MDE_EXCEPTION_H_
