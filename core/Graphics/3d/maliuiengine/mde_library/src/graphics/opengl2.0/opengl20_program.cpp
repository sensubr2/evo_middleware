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
#include <mde/graphics/program.h>
#include <mde/graphics/shader.h>
#include <mde/graphics/context.h>
#include "opengl20_program.h"


namespace MDEImpl
{	
	OpenGL20Program::OpenGL20Program(MDE::Shader* vertexShader, MDE::Shader* pixelShader)
	{
		MDE_CHECK(vertexShader,"vertexShader was NULL");
		MDE_CHECK(pixelShader,"pixelShader was NULL");
		if (vertexShader->getType() != GL_VERTEX_SHADER) MDE_GENERAL_ERROR("Vertex shader not valid");
		if (pixelShader->getType() != GL_FRAGMENT_SHADER) MDE_GENERAL_ERROR("Fragment shader given not valid");

		handle = glCreateProgram();
		this->vertexShader = vertexShader;
		this->pixelShader = pixelShader;

		glAttachShader(handle, vertexShader->getHandle()); MDE_CHECK_GL_ERROR
		glAttachShader(handle, pixelShader->getHandle()); MDE_CHECK_GL_ERROR
		glLinkProgram(handle); MDE_CHECK_GL_ERROR

		int infologLength = 0;
		glGetProgramiv(handle, GL_INFO_LOG_LENGTH, &infologLength);
		if (infologLength > 0)
		{
			char* log = new char[infologLength+1];
			MDE_CHECK(NULL != log, "Out of memory when allocating memory for program log");
			int charsWritten  = 0;	
			glGetProgramInfoLog(handle, infologLength, &charsWritten, log);
			infoLog = log;
			delete[] log;
		}

		GLint status;
		glGetProgramiv(handle, GL_LINK_STATUS, &status); MDE_CHECK_GL_ERROR
		if (status == GL_FALSE) 
		{
			MDE_GENERAL_ERROR(MDE::String("Program link error: ") + infoLog);
		}

		extractAttribLocations();
		MDE_CHECK_GL_ERROR

		vertexShader->addRef();
		pixelShader->addRef();
	}

	OpenGL20Program::~OpenGL20Program()
	{
		MDE_CHECK_GL_ERROR
		glDeleteProgram(handle);
		vertexShader->release();
		pixelShader->release();		
		MDE_CHECK_GL_ERROR
	}
	
	MDE::String OpenGL20Program::getInfoLog()
	{
		return infoLog;
	}

	GLuint OpenGL20Program::getHandle()
	{
		return handle;
	}

	void OpenGL20Program::extractAttribLocations()
	{
		attribLocations[MDE::POSITION]		= glGetAttribLocation(handle, "POSITION");
		attribLocations[MDE::NORMAL]		= glGetAttribLocation(handle, "NORMAL");
		attribLocations[MDE::BINORMAL]		= glGetAttribLocation(handle, "BINORMAL");
		attribLocations[MDE::TANGENT]		= glGetAttribLocation(handle, "TANGENT");
		attribLocations[MDE::TEXCOORD0]		= glGetAttribLocation(handle, "TEXCOORD0");
		attribLocations[MDE::TEXCOORD1]		= glGetAttribLocation(handle, "TEXCOORD1");
		attribLocations[MDE::TEXCOORD2]		= glGetAttribLocation(handle, "TEXCOORD2");
		attribLocations[MDE::TEXCOORD3]		= glGetAttribLocation(handle, "TEXCOORD3");
		attribLocations[MDE::TEXCOORD4]		= glGetAttribLocation(handle, "TEXCOORD4");
		attribLocations[MDE::TEXCOORD5]		= glGetAttribLocation(handle, "TEXCOORD5");
		attribLocations[MDE::TEXCOORD6]		= glGetAttribLocation(handle, "TEXCOORD6");
		attribLocations[MDE::TEXCOORD7]		= glGetAttribLocation(handle, "TEXCOORD7");
		attribLocations[MDE::COLOR]			= glGetAttribLocation(handle, "COLOR");
		attribLocations[MDE::BLENDINDICES]	= glGetAttribLocation(handle, "BLENDINDICES");
		attribLocations[MDE::BLENDWEIGHTS]	= glGetAttribLocation(handle, "BLENDWEIGHTS");
		attribLocations[MDE::ATTR0]			= glGetAttribLocation(handle, "ATTR0");
		attribLocations[MDE::ATTR1]			= glGetAttribLocation(handle, "ATTR1");
		attribLocations[MDE::ATTR2]			= glGetAttribLocation(handle, "ATTR2");
		attribLocations[MDE::ATTR3]			= glGetAttribLocation(handle, "ATTR3");
		attribLocations[MDE::ATTR4]			= glGetAttribLocation(handle, "ATTR4");
		attribLocations[MDE::ATTR5]			= glGetAttribLocation(handle, "ATTR5");
		attribLocations[MDE::ATTR6]			= glGetAttribLocation(handle, "ATTR6");
		attribLocations[MDE::ATTR7]			= glGetAttribLocation(handle, "ATTR7");
		attribLocations[MDE::ATTR8]			= glGetAttribLocation(handle, "ATTR8");
		attribLocations[MDE::ATTR9]			= glGetAttribLocation(handle, "ATTR9");
		attribLocations[MDE::ATTR10]		= glGetAttribLocation(handle, "ATTR10");
		attribLocations[MDE::ATTR11]		= glGetAttribLocation(handle, "ATTR11");
		attribLocations[MDE::ATTR12]		= glGetAttribLocation(handle, "ATTR12");
		attribLocations[MDE::ATTR13]		= glGetAttribLocation(handle, "ATTR13");
		attribLocations[MDE::ATTR14]		= glGetAttribLocation(handle, "ATTR14");
		attribLocations[MDE::ATTR15]		= glGetAttribLocation(handle, "ATTR15");
		MDE_CHECK_GL_ERROR

		int u;
		glGetProgramiv(handle, GL_ACTIVE_UNIFORMS, &u);
		int maxLength;
		glGetProgramiv(handle, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLength);
		char* buf = new char[maxLength];
		samplerCount = 0;
		for (int i = 0; i < u; i++)
		{
			int l, s;
			GLenum t;
			glGetActiveUniform(handle, i, maxLength, &l, &s, &t, buf);
			switch (t)
			{
			case GL_SAMPLER_2D: samplerLocations[samplerCount++] = glGetUniformLocation(handle, buf); break;
			case GL_SAMPLER_CUBE: samplerLocations[samplerCount++] = glGetUniformLocation(handle, buf); break;
			}
		}
		delete[] buf;
		MDE_CHECK_GL_ERROR

	}
	
	GLint OpenGL20Program::getUniformLocation(MDE::String name)
	{
		GLint i = glGetUniformLocation(handle, name.getCharString());
		MDE_CHECK_GL_ERROR
		return i;
	}

	GLint OpenGL20Program::getAttribLocation(MDE::Semantic semantic)
	{
		return attribLocations[semantic];
	}

	unsigned int OpenGL20Program::getSamplerCount()
	{
		return samplerCount;
	}

	GLint OpenGL20Program::getSamplerLocation(unsigned int i)
	{
		return samplerLocations[i];
	}
	
	MDE::String OpenGL20Program::getClassName()
	{
		return "Program (OpenGL20Program)";
	}
}

