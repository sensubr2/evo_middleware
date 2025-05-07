/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#include <mde/exceptions/glexception.h>

namespace MDE
{
	GLException::GLException(GLenum err, String function, String file, int line) 
		: Exception("GL-error occured", function, file, line)
	{
		errorCode = err;
	}

	GLenum GLException::getGLError()
	{
		return errorCode;
	}

	String GLException::getMessage()
	{
		switch (errorCode)
		{
			#define ENTRY(e) case e: return String("GL error: ") + message + String(#e);
				ENTRY(GL_NO_ERROR)
				ENTRY(GL_OUT_OF_MEMORY)
				ENTRY(GL_INVALID_ENUM)
				ENTRY(GL_INVALID_OPERATION)
				ENTRY(GL_INVALID_VALUE)
				ENTRY(GL_INVALID_FRAMEBUFFER_OPERATION)
			#undef  ENTRY
		default: 
			return String("GL error: unknown error code: ") + String((int)errorCode);
		}
	}

	String GLException::getGLErrorString()
	{
		switch (errorCode)
		{
			#define ENTRY(e) case e: return String(#e);
				ENTRY(GL_NO_ERROR)
				ENTRY(GL_OUT_OF_MEMORY)
				ENTRY(GL_INVALID_ENUM)
				ENTRY(GL_INVALID_OPERATION)
				ENTRY(GL_INVALID_VALUE)
				ENTRY(GL_INVALID_FRAMEBUFFER_OPERATION)
			#undef  ENTRY
			default: 
				return String((int)errorCode);
		}
	}

	GLException::~GLException()
	{
	}
}
