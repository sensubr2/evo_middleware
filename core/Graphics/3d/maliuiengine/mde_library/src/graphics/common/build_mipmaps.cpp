/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "build_mipmaps.h"

namespace MDEImpl
{
	void build_mipmap(unsigned int& width, unsigned int& height, GLenum pixelFormat, void*& data)
	{
		switch (pixelFormat)
		{
		case GL_RGBA:
			{
				unsigned int* lastLevel = (unsigned int*)data;

				unsigned int lastW = width;
				width = width / 2; if (width < 1) width = 1;
				height = height / 2; if (height < 1) height = 1;
				unsigned int w = width;
				unsigned int h = height;
				unsigned int *thisLevel = (unsigned int*)data; //new unsigned int[w*h];
				
				MDE_CHECK(NULL != thisLevel, "Out of memory while allocating memory for mipmap");
				for (unsigned int x = 0; x < w; x++)
					for (unsigned int y = 0; y < h; y++)
					{
						 unsigned int c1 = lastLevel[x*2+(y*2)*lastW];
						 unsigned int c2 = lastLevel[x*2+1+(y*2)*lastW];
						 unsigned int c3 = lastLevel[x*2+1+(y*2+1)*lastW];
						 unsigned int c4 = lastLevel[x*2+(y*2+1)*lastW];
						 
						 unsigned int r = (((c1>>24)&0xFF) + ((c2>>24)&0xFF) + ((c3>>24)&0xFF) + ((c4>>24)&0xFF))>>2;
						 unsigned int g = (((c1>>16)&0xFF) + ((c2>>16)&0xFF) + ((c3>>16)&0xFF) + ((c4>>16)&0xFF))>>2;
						 unsigned int b = (((c1>>8)&0xFF) + ((c2>>8)&0xFF) + ((c3>>8)&0xFF) + ((c4>>8)&0xFF))>>2;
						 unsigned int a = (((c1>>0)&0xFF) + ((c2>>0)&0xFF) + ((c3>>0)&0xFF) + ((c4>>0)&0xFF))>>2;
						 thisLevel[x+y*w] = (r<<24)|(g<<16)|(b<<8)|(a<<0);
					}
				data = thisLevel;
				return;
			}
			break;
		case GL_RGB:
			{
				unsigned char *lastLevel = (unsigned char*)data;
				unsigned int lastW = width;
				width = width / 2; if (width < 1) width = 1;
				height = height / 2; if (height < 1) height = 1;
				unsigned int w = width;
				unsigned int h = height;
				unsigned char *thisLevel = new unsigned char[w*h*3];
				MDE_CHECK(NULL != thisLevel, "Out of memory while allocating memory for mipmap");
				for (unsigned int y = 0; y < h; y++)
					for (unsigned int x = 0; x < w; x++)
					{
						int lastX = x * 2;
						int lastY = y * 2;

						unsigned char* c1 = &lastLevel[3*(lastX+0+(lastY+0)*lastW)];
						unsigned char* c2 = &lastLevel[3*(lastX+1+(lastY+0)*lastW)];
						unsigned char* c3 = &lastLevel[3*(lastX+1+(lastY+1)*lastW)];
						unsigned char* c4 = &lastLevel[3*(lastX+0+(lastY+1)*lastW)];
						
						thisLevel[3*(x+y*w)+0] = (int(c1[0]) + int(c2[0]) + int(c3[0]) + int(c4[0]))>>2;
						thisLevel[3*(x+y*w)+1] = (int(c1[1]) + int(c2[1]) + int(c3[1]) + int(c4[1]))>>2;
						thisLevel[3*(x+y*w)+2] = (int(c1[2]) + int(c2[2]) + int(c3[2]) + int(c4[2]))>>2;
					}
				data = thisLevel;
				return;
			}
			break;
		default: 
			MDE_GENERAL_ERROR("Can only build mipmaps for GL_RGB and GL_RGBA textures");
		}
	}
}

