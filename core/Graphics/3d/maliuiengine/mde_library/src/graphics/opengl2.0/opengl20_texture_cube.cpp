/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "opengl20_texture_cube.h"
#include "../common/build_mipmaps.h"


typedef void* DAVINCI_MEM_HANDLE;
typedef unsigned int STATUS;
#define DAVINCI_HEAP_USER_BITMAP_LOADER_3D (26)
extern "C"  STATUS daVinciHEAP_releaseMoveableBlock(DAVINCI_MEM_HANDLE h);
extern "C" DAVINCI_MEM_HANDLE daVinciHEAP_allocateMoveableBlock(int size, int user);
extern "C" void *daVinciHEAP_lock(DAVINCI_MEM_HANDLE h);



namespace MDEImpl
{
	OpenGL20TextureCube::OpenGL20TextureCube()
	{
		glGenTextures(1, &handle);
		target = GL_TEXTURE_CUBE_MAP;
		setFilterMode(GL_LINEAR, GL_LINEAR);
		setWrapMode(GL_CLAMP_TO_EDGE);
		MDE_CHECK_GL_ERROR
	}

	OpenGL20TextureCube::~OpenGL20TextureCube()
	{
		glDeleteTextures(1, &handle);
		MDE_CHECK_GL_ERROR;
	}

	GLenum OpenGL20TextureCube::getTarget()
	{
		return target;
	}

	GLuint OpenGL20TextureCube::getHandle()
	{
		return handle;
	}

	void OpenGL20TextureCube::setData(GLenum cubeFace, unsigned int mipLevel, unsigned int width, unsigned int height, GLenum pixelFormat, void* data)
	{
		glBindTexture(target, handle);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(cubeFace, mipLevel, pixelFormat, width, height, 0, pixelFormat, GL_UNSIGNED_BYTE, data);
		MDE_CHECK_GL_ERROR
	}

	extern void build_mipmap(unsigned int& width, unsigned int& height, GLenum pixelFormat, void*& data);

	void OpenGL20TextureCube::buildMipmaps(GLenum cubeFace, unsigned int mipLevel, unsigned int width, unsigned int height, GLenum pixelFormat, void* data)
	{
		int level = mipLevel;
		void *bmHandle = 0;
		setData(cubeFace, level, width, height, pixelFormat, data);
		
		while (!((width == 1)&&(height == 1)))
		{
			level++;
			/* Bon: Allocating memory from contig mem for creating mipmaps. */
			bmHandle  = (void*)daVinciHEAP_allocateMoveableBlock(width * height * sizeof(unsigned int), DAVINCI_HEAP_USER_BITMAP_LOADER_3D);
			data = daVinciHEAP_lock(bmHandle);
			//void* oldData = data;
			build_mipmap(width, height, pixelFormat, data);
			setData(cubeFace, level, width, height, pixelFormat, data);
			if (level > 1)
			{
			//	delete [] (char*)oldData;
				daVinciHEAP_releaseMoveableBlock(bmHandle);
				bmHandle = 0;
				data = 0;
			}
		}
	}

	void OpenGL20TextureCube::setFilterMode(GLenum magFilter, GLenum minFilter)
	{
		glBindTexture(target, handle);MDE_CHECK_GL_ERROR
		glTexParameteri(target, GL_TEXTURE_MAG_FILTER, magFilter);MDE_CHECK_GL_ERROR
		glTexParameteri(target, GL_TEXTURE_MIN_FILTER, minFilter);MDE_CHECK_GL_ERROR
		MDE_CHECK_GL_ERROR

	}

	void OpenGL20TextureCube::setWrapMode(GLenum wrapMode)
	{
		glBindTexture(target, handle);
		glTexParameteri(target, GL_TEXTURE_WRAP_S, wrapMode);
		glTexParameteri(target, GL_TEXTURE_WRAP_T, wrapMode);
		glBindTexture(target, 0);
		MDE_CHECK_GL_ERROR
	}

	MDE::String OpenGL20TextureCube::getClassName()
	{
		return "TextureCube (OpenGL20TextureCube)";
	}
}
