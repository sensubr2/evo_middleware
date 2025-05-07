/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#ifndef _MDE_GLEXCEPTION_H_
#define _MDE_GLEXCEPTION_H_

#include <mde/platform.h>
#include <mde/exceptions/exception.h>


namespace MDE
{
	/**
		Exception class for reporting GL errors back to the user.
		@ingroup System
	*/
	class GLException: public Exception
	{
		/**
			The error code associated with the GLerror that created this exception.
			Access this using getGLError().
		*/
		GLenum errorCode;

	public:
		/**
			Constructor, creates a message based on the given parameters.
			@param err GL error code
			@param function The function the exception occurred in. May be retrieved by using the __FUNCTION__ macro or equivalent.
			@param file The file the exception occurred in. May be retrieved by using the __FILE__ macro or equivalent.
			@param line The line number the exception occurred on. May be retrieved by using the __LINE__ macro or equivalent.
			@see Exception
		*/
		GLException(GLenum err, String function, String file, int line);

		/**
			Returns the GL error code associated with this exception
			@return The GL error code of this exception
		*/
		GLenum getGLError();

		/**
			Returns a text message containing a string representation of the GL error associated with this exception.
			@return GL error string
		*/
		String getMessage();

		/**
			Returns a string representation of the GL error code associated with this exception.
			@return GL error string
		*/
		String getGLErrorString();

		/**
			Virtual destructor
		*/
		virtual ~GLException();
	};	
}

#endif //_MDE_GLEXCEPTION_H_
