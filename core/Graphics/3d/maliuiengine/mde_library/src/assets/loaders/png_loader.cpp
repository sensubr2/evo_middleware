/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/loaders/png_loader.h>
#include <mde/assets/bitmap2d_asset.h>
#include <mde/platform.h>

extern "C" {
#include "png.h"

//BRB #include "Mhwpng.h"
//#include "gfx_scene_friend.h" 
}

namespace MDE
{
    /* JPEG memory manager functions */
    png_voidp png_loader_memalloc (png_structp png_ptr, png_size_t aSize) 
    {
        void  *data;
        data = daVinciHEAP_allocate((int)aSize, 0);
        MDE_CHECK(NULL != data, "Out of memory when alloc memory");
        return data;
    }

    void png_loader_memfree (png_structp png_ptr, png_voidp ptr)
    {
        (void) daVinciHEAP_free (ptr);
        return;
    }

	// reader callback function for libpng
	static void png_read_function(png_structp png_ptr, png_charp data, unsigned int length)
	{
        InputStream *stream = (InputStream*)png_ptr->io_ptr;
		stream->read_libc(data, 1, length);
	}

	static void png_loader_error_fn(png_structp png_ptr, png_const_charp error_msg)
	{
		longjmp(png_jmpbuf(png_ptr), 1);
	}

    static void png_loader_warning_fn(png_structp png_ptr, png_const_charp warning_msg)
	{
		longjmp(png_jmpbuf(png_ptr), 1);
	}

	PNGBitmap2DLoader::PNGBitmap2DLoader()
	{

	}

	Asset* PNGBitmap2DLoader::loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy)
	{

		if (!canLoad(type))
		{
			return NULL;
		}

		unsigned int spos = stream->getPosition();
		png_structp png_ptr = png_create_read_struct_2(PNG_LIBPNG_VER_STRING, 0, 
		                                               png_loader_error_fn, png_loader_warning_fn, png_voidp_NULL,
		                                               png_loader_memalloc, png_loader_memfree);
		if (!png_ptr)
		{
			MDE_GENERAL_ERROR("Unable to initialize libpng");
			return NULL;
		}

		png_infop info_ptr = png_create_info_struct(png_ptr);
		if (!info_ptr)
		{
			MDE_GENERAL_ERROR("Unable to initialize libpng info struct");
			return NULL;
		}

		if (setjmp(png_jmpbuf(png_ptr)))
		{
			stream->setPosition(spos);
			png_destroy_read_struct(&png_ptr, &info_ptr, 0);
			return NULL; /* Not a valid/supported png file */
		}

		// register png read callback
		png_set_read_fn(png_ptr, stream, (png_rw_ptr)(&png_read_function));

		/* read png header */
		png_read_info(png_ptr, info_ptr);
		png_uint_32 w, h;
		GLenum format;
		int bitDepth, colorType;
		png_get_IHDR(png_ptr, info_ptr, &w, &h, &bitDepth, &colorType, NULL, NULL, NULL);

		if (bitDepth == 16) png_set_strip_16(png_ptr);
		if (colorType == PNG_COLOR_TYPE_PALETTE) png_set_expand(png_ptr);

		switch (colorType)
		{
		case PNG_COLOR_TYPE_GRAY:
			MDE_GENERAL_ERROR("Unsupported format: PNG_COLOR_TYPE_GRAY");
			return NULL;
			break;
		case PNG_COLOR_TYPE_GRAY_ALPHA:
			MDE_GENERAL_ERROR("Unsupported format: PNG_COLOR_TYPE_GRAY_ALPHA");
			return NULL;
			break;
		case PNG_COLOR_TYPE_PALETTE:
			MDE_GENERAL_ERROR("Unsupported format: PNG_COLOR_TYPE_PALETTE");
			break;
		case PNG_COLOR_TYPE_RGB:
			format = GL_RGB;
			bitDepth = 24;
			break;
		case PNG_COLOR_TYPE_RGB_ALPHA:
			format = GL_RGBA;
			bitDepth = 32;
			break;
		default:
			MDE_GENERAL_ERROR("Unsupported color format: unknown format");
			return NULL;
		}

                png_set_bgr(png_ptr);
		
		// allocate memory to hold the image
		Bitmap2DAsset* bitmap = Bitmap2DAsset::create(w, h, format);
		MDE_CHECK(bitmap != NULL, "Out of memory when creating bitmap from .png");

		// initialize scanline pointers 
		unsigned char* imageData = (unsigned char*)bitmap->getPixels();
		png_bytep *row_pointers = new png_bytep[h];
		MDE_CHECK(row_pointers != NULL, "Out of memory when creating bitmap from .png");
		for (unsigned int row = 0; row < h; row++)
		{
			row_pointers[row] = imageData + (w * row * bitDepth / 8);
		}

		// read image data
		png_read_image(png_ptr, row_pointers);

		//cleanup
		delete [] row_pointers;
                png_read_end(png_ptr, info_ptr);
		png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
		return bitmap;

	}


	bool PNGBitmap2DLoader::canLoad(Asset::Type type)
	{
		return type == Asset::TYPE_BITMAP2D;
	}

	PNGBitmap2DLoader* PNGBitmap2DLoader::create()
	{
		return new PNGBitmap2DLoader();
	}

	String PNGBitmap2DLoader::getClassName()
	{
		return "PNGBitmap2DLoader";
	}
}
