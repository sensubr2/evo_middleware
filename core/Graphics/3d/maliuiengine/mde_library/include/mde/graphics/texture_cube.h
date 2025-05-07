/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TEXTURE_CUBE_H_
#define _MDE_TEXTURE_CUBE_H_

#include <mde/graphics/texture.h>

namespace MDE
{
	/**
		Represents a cube texture object
		The TextureCube object manages a handle to a cube texture that resides in GPU memory.
		A textureCube can be created by calling Context::createTextureCube().
		@ingroup Graphics
	*/
	class TextureCube : public Texture
	{
	public:
		/**
			Sets the texture data for the given mip-level and cube face.
			@param cubeFace The cube face to upload data to
			@param mipLevel The mip-level to upload data to
			@param width Width of the specified data, in pixels
			@param height Height of the specified data, in pixels
			@param pixelFormat The format the uploadet texture data will be interpreted as, see the opengl ES documentation for a list of valid formats
			@param data Pointer to the pixel data to upload
			@throws MDE::GLException If any parameters are invalid.
		*/
		virtual void setData(GLenum cubeFace, unsigned int mipLevel, unsigned int width, unsigned int height, GLenum pixelFormat, void* data) = 0;
		
		/**
			Sets the data for the given mipmap level, on the specified cube face, and auto-generates the subsequent levels.
			@param cubeFace The cube face to upload data to
			@param mipLevel Mipmap level of the specified data.
			@param width Width of the specified data
			@param height Height of the specified data
			@param pixelFormat pixelFormat of the specified data
			@param data Pointer to the pixels to upload to the miplevel and generate the subsequent miplevels from.
			@throws MDE::GLException If any parameters are invalid.
		*/
		virtual void buildMipmaps(GLenum cubeFace, unsigned int mipLevel, unsigned int width, unsigned int height, GLenum pixelFormat, void* data) = 0;		
	};
}

#endif //_MDE_TEXTURE_CUBE_H_
