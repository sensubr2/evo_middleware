/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/platform.h>
#include <mde/graphics/shader.h>
#include <mde/graphics/context.h>
#include "opengl20_shader.h"

namespace MDEImpl
{
	OpenGL20Shader::OpenGL20Shader(GLenum type, MDE::String source)
	{
		MDE_DEBUG_ASSERT((type==GL_VERTEX_SHADER)||(type==GL_FRAGMENT_SHADER), "Invalid shader type");
		MDE_DEBUG_ASSERT(source.getLength() > 0, "Source string was empty");
		MDE_CHECK_GL_ERROR

		this->type = type;
		handle = glCreateShader(type);
		MDE_CHECK_GL_ERROR

		const char* sourceString = source.getCharString();
		glShaderSource(handle, 1, &sourceString, 0); MDE_CHECK_GL_ERROR
		glCompileShader(handle); MDE_CHECK_GL_ERROR

		int infologLength = 0;
		glGetShaderiv(handle, GL_INFO_LOG_LENGTH, &infologLength);
		if (infologLength > 0)
		{
			char* log = new char[infologLength+1];
			MDE_CHECK(NULL != log, "Out of memory when allocating memory for shader info log");
			int charsWritten  = 0;
			glGetShaderInfoLog(handle, infologLength, &charsWritten, log);
			infoLog = (const char*)log;
			delete[] log;
		}

		GLint status;
		glGetShaderiv(handle, GL_COMPILE_STATUS, &status);
		if (status == GL_FALSE)
		{
			MDE_GENERAL_ERROR(MDE::String("Shader compile error: \n") + infoLog);
		}
		MDE_CHECK_GL_ERROR
	}

	OpenGL20Shader::~OpenGL20Shader()
	{
		glDeleteShader(handle);
		MDE_CHECK_GL_ERROR
	}

	MDE::String OpenGL20Shader::getInfoLog()
	{
		return infoLog;
	}

	GLuint OpenGL20Shader::getHandle()
	{
		return handle;
	}

	GLenum OpenGL20Shader::getType()
	{
		return type;
	}

	MDE::String OpenGL20Shader::getClassName()
	{
		return "Shader (OpenGL20Shader)";
	}
}

