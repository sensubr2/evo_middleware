/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TEXTURE_H_
#define _MDE_TEXTURE_H_

#include <mde/system/object.h>

namespace MDE
{
	/**
		Base class for all textures.
		This class contains common attributes and methods for textures, which consists of a
		handle to texture data that resides in GPU memory, along with associated filter mode
		and wrap mode.
		@ingroup Graphics
	*/
	class Texture: public Object
	{
	public:
		/**
			Returns the target of the texture.
			@return The target of the texture.
		*/
		virtual GLenum getTarget() = 0;

		/**
			Returns the handle of the texture.
			@return The handle of the texture.
		*/
		virtual GLuint getHandle() = 0;

		/**
			Sets the min filter and mag filter mode of a texture.
			The min filter and mag filter has to be valid OpenGL texture parameters.
			See glTexParameter in OpenGL documentation for more information.
			@param magFilter The OpenGL texture parameter for mag filter.
			@param minFilter The OpenGL texture parameter for min filter.
			
		*/
		virtual void setFilterMode(GLenum magFilter, GLenum minFilter) = 0;

		/**
			Sets the wrap mode for a texture.
			The wrap mode has to be a valid OpenGL texture parameter.
			See glTexParameter in OpenGL documentation for more information.
			@param wrapMode The OpenGL texture parameter for wrap mode.
		*/
		virtual void setWrapMode(GLenum wrapMode) = 0;
	};
}


#endif //_MDE_TEXTURE_H_
