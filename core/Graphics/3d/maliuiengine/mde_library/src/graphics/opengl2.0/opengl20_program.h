/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_OPENGL20_PROGRAM_H_
#define _MDE_OPENGL20_PROGRAM_H_

#include <mde/templates/string.h>

namespace MDEImpl
{
	class MDE::Shader;

	/*
		This class implements the interface specified in MDE::Program.
		Consult the MDE::Program documentation for details.
	*/
	class OpenGL20Program: public MDE::Program
	{
		GLuint handle;
		GLint attribLocations[32]; // maximum number of attribute locations is 32.
		void extractAttribLocations();
		MDE::Shader* vertexShader;
		MDE::Shader* pixelShader;
		MDE::String infoLog;
		GLint samplerLocations[16]; //maximum number of samplers is 16.
		unsigned int samplerCount;
	protected:
		~OpenGL20Program();
	public:
		OpenGL20Program(MDE::Shader* vertexShader, MDE::Shader* pixelShader);
		virtual GLuint getHandle();
		virtual GLint getUniformLocation(MDE::String name);
		virtual GLint getAttribLocation(MDE::Semantic semantic);
		virtual MDE::String getInfoLog();
		virtual MDE::String getClassName();
		virtual unsigned int getSamplerCount();
		virtual GLint getSamplerLocation(unsigned int index);
	};
}

#endif //_MDE_OPENGL20_PROGRAM_H_
