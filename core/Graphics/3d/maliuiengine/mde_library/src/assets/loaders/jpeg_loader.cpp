/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

//BrB - 772 - Added to avoid jmorecfg.h error

//#define HAVE_BOOLEAN

#include <mde/assets/loaders/jpeg_loader.h>
#include <mde/platform.h>
#include <mde/system/file_system.h>
#include <mde/system/input_stream.h>
#include <mde/assets/bitmap2d_asset.h>
#include <stdio.h>
#include <string.h>

extern "C"
{
//#include "type.h"
//#include "jinclude.h"
//#include "jdfileparser.h"
//#include "jerror.h"
//#include "jdinternals.h"
//#include "jpeglib.h"

//BRB #include "Mhwjpeglib.h"
//BRB 	#include "gfx_image_jpeg_interface.h"
// #include <setjmp.h>
//BRB     #include "gfx_scene_friend.h"
}

namespace MDE
{


#if 0
	static jmp_buf jpeg_loader_jmp_buf;
	/* JPEG memory manager functions */
	void* jpeg_loader_memalloc (j_common_ptr cinfo, size_t sizeofobject)
	{
	    void  *data;
	    data = GFX_SCENE_MemAllocStatic ((uint32_t) sizeofobject);
	    MDE_CHECK(NULL != data, "Out of memory when alloc memory");
	    return data;
	}

	void jpeg_loader_memfree (j_common_ptr cinfo, void * object, size_t sizeofobject) {
	  (void) GFX_SCENE_MemFreeStatic (object);
	  return;
	}


	static void jpeg_loader_noop( j_decompress_ptr cinfo ) {}

	static boolean jpeg_loader_fill( j_decompress_ptr cinfo )
	{
		if (cinfo->src->bytes_in_buffer != 0) return TRUE;
		else return FALSE;
	}

	static void jpeg_loader_skip ( j_decompress_ptr cinfo, long num_bytes )
	{
		cinfo->src->bytes_in_buffer -= num_bytes;
		cinfo->src->next_input_byte += num_bytes;
	}

	static void jpeg_loader_error_exit ( j_common_ptr cinfo )
	{
		longjmp(jpeg_loader_jmp_buf, 1);
	}

	#endif
	JPEGBitmap2DLoader::JPEGBitmap2DLoader()
	{

	}


	Asset* JPEGBitmap2DLoader::loadAsset(Asset::Type type, InputStream* s, Proxy* proxy)
	{
#if 0
		if (!canLoad(type))
		{
			return NULL;
		}

		unsigned int spos = s->getPosition();

		struct jpeg_decompress_struct cinfo;
		struct jpeg_error_mgr jerr;
		unsigned int width=0, height=0;

		//read the entire inputfile to a buffer
		unsigned int fileLen = s->getLength();
		unsigned char* fileData = new unsigned char[fileLen];
		MDE_CHECK(NULL != fileData, "Out of memory when loading bitmap from JPEG data");
		s->read_libc(fileData, 1, fileLen);


	//BRB	GFX_IMAGE_JPEG_INTERFACE_InitErrorManager(&jerr);
		jerr.error_exit = jpeg_loader_error_exit;
		cinfo.err = &jerr;

		if (setjmp(jpeg_loader_jmp_buf))
		{
			s->setPosition(spos);
			delete[] fileData;
			return NULL; // Not a valid JPG file;
		}

	//BRB	jpeg_memory_mgr_init ((j_common_ptr) (void*) &cinfo, jpeg_loader_memalloc, jpeg_loader_memfree, jpeg_loader_memalloc, jpeg_loader_memfree);

		jpeg_create_decompress( &cinfo );

		/* init file source here*/
		cinfo.src = (struct jpeg_source_mgr *)(*cinfo.mem->alloc_small)( (j_common_ptr)(&cinfo), JPOOL_PERMANENT, sizeof(struct jpeg_source_mgr) );
		cinfo.src->init_source = jpeg_loader_noop;
		cinfo.src->fill_input_buffer = jpeg_loader_fill;
		cinfo.src->skip_input_data = jpeg_loader_skip;
		cinfo.src->resync_to_restart = jpeg_resync_to_restart;
		cinfo.src->term_source = jpeg_loader_noop;
		cinfo.src->bytes_in_buffer = fileLen;
		cinfo.src->next_input_byte = (const JOCTET *)fileData;

		jpeg_read_header( &cinfo, TRUE );
		jpeg_start_decompress( &cinfo );

		width = cinfo.output_width;
		height = cinfo.output_height;

		Bitmap2DAsset* bitmap = Bitmap2DAsset::create(width, height, GL_RGB);
		if ( NULL == bitmap )
		{
			delete[] fileData;
			MDE_GENERAL_ERROR("Out of memory when loading bitmap from JPEG data");
		}

		int row_stride = width * cinfo.output_components;
		JSAMPARRAY buffer = (*cinfo.mem->alloc_sarray)( (j_common_ptr)&cinfo, JPOOL_IMAGE, row_stride, 1 );

		// read all scanlines
		while( cinfo.output_scanline < height )
		{
			jpeg_read_scanlines( &cinfo, buffer, 1 );
      // AR inverse image line for GL texture
			memcpy( (unsigned char*)bitmap->getPixels() + (cinfo.output_scanline-1) * row_stride, buffer[0], row_stride);
		}

		// cleanup
		jpeg_finish_decompress( &cinfo );
		jpeg_destroy_decompress( &cinfo );
		delete [] fileData;

		return bitmap;
#endif
	return 0;
	}


	bool JPEGBitmap2DLoader::canLoad(Asset::Type type)
	{
/* BRB - 772 - just disabling this to check whether png loader can be used */
#if 0
		return (type == Asset::TYPE_BITMAP2D);
#else
		return 0;
#endif /* #if 0 */
	}

	JPEGBitmap2DLoader* JPEGBitmap2DLoader::create()
	{
		return new JPEGBitmap2DLoader();
	}

	String JPEGBitmap2DLoader::getClassName()
	{
		return "JPEGBitmap2DLoader";
	}
}
