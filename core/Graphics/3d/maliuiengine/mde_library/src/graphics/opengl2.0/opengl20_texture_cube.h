/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_OPENGL20_TEXTURE_CUBE_H_
#define _MDE_OPENGL20_TEXTURE_CUBE_H_

#include <mde/graphics/context.h>

namespace MDEImpl
{
	/*
		This implements the interface given in MDE::TextureCube, 
		consult the corresponding documentation for details.
	*/
	class OpenGL20TextureCube : public MDE::TextureCube
	{
		GLenum target;
		GLenum handle;
	protected:
		~OpenGL20TextureCube();
	public:
		OpenGL20TextureCube();
		virtual GLenum getTarget();
		virtual GLuint getHandle();
		virtual void setData(GLenum cubeFace, unsigned int mipLevel, unsigned int width, unsigned int height, GLenum pixelFormat, void* data);
		virtual void buildMipmaps(GLenum cubeFace, unsigned int mipLevel, unsigned int width, unsigned int height, GLenum pixelFormat, void* data);		
		virtual void setFilterMode(GLenum magFilter, GLenum minFilter);
		virtual void setWrapMode(GLenum wrapMode);
		virtual MDE::String getClassName();
	};
}

#endif //_MDE_OPENGL20_TEXTURE_CUBE_H_
