/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_OPENGL20_SHADER_H_
#define _MDE_OPENGL20_SHADER_H_

#include <mde/templates/string.h>

namespace MDEImpl
{
	class MDE::Shader;
	/*
		This implements the interface given in MDE::Shader, consult 
		the corresponding documentation for details
	*/
	class OpenGL20Shader: public MDE::Shader
	{
		GLuint handle;
		GLenum type;
		MDE::String infoLog;
	protected:
		~OpenGL20Shader();
	public:
		OpenGL20Shader(GLenum type, MDE::String source);
		virtual GLuint getHandle();
		virtual GLenum getType();
		virtual MDE::String getInfoLog();
		virtual MDE::String getClassName();
	};

}

#endif //_MDE_OPENGL20_SHADER_H_
