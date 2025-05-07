/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_SHADER_H_
#define _MDE_SHADER_H_

#include <mde/templates/string.h>
#include <mde/vecmath/vecmath.h>
#include <mde/system/object.h>
#include <mde/graphics/buffer.h>
#include <mde/graphics/texture.h>

namespace MDE
{
	/**
		Represents a compiled GLSL/ESSL shader.
		A vertex shader and a fragment shader combined into a Program object is required to actually
		use the shader for rendering. Shaders can be created using Context::createShader()
		@ingroup Graphics
	*/
	class Shader: public Object
	{
	public:
		/**
			Returns the handle of the shader.
			@return The handle of the shader.
		*/
		virtual GLuint getHandle() = 0;

		/**
			Returns the type of the shader (GL_VERTEX_SHADER or GL_FRAGMENT_SHADER).
			@return The type of the shader.
		*/
		virtual GLenum getType() = 0;

		/**
			Returns the info log associated with the compilation of the shader.
			@return The info log associated with the compilation of the shader.
		*/
		virtual String getInfoLog() = 0;
	};

}

#endif //_MDE_SHADER_H_
