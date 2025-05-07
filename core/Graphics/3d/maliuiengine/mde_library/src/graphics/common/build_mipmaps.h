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

namespace MDEImpl
{
	/*
		Generates a mipmaplevel based on the given data.
		The generated mipmap gets width = width/2 and height = height/2.
		@param width width of the source data for the mipmap to be generated, will be overwritten by the new mipmaps width!
		@param height height of the source data for the mipmap to be generated, will be overwritten by the new mipmaps height!
		@param pixelFormat pixel format of the source data for the mipmap to be generated
		@param data pointer to the source data of the new mipmap. NB: this pointer is overwritten, ensure that you copy the pointer to the original data, else this data will be lost upon calling this function!
	*/
	void build_mipmap(unsigned int& width, unsigned int& height, GLenum pixelFormat, void*& data);
}

