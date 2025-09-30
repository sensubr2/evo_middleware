/*
	slim_decoder_libpng.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_PNG

#include <ext/libpng/png.h>
#include <setjmp.h>

#ifdef STB_PATCHES_229
#define MEMALIGN(x) memalign(16, (x))
#define MEMFREE(x) {if((x)){free((x));}}
#endif /*STB_PATCHES_229*/

/**
 * PNG decoder.
 *
 * If you deal with a CLUT-Special PNG, use TLIBPNGDecoder_SetCLUTSpecialPNGMode().
 * If you want an easy handling of a CLUT-Special PNG, use TLIBPNGDecoder_SetUserPalette().
 */
struct TLIBPNGDecoder_ {
	/**	 */
	iTImageDecoder fBase;

	/** A given {@c TWWWImage} at LIBPNGDecoder_Progress() */
	TWWWImage fImage;

	/** The pointer obtained by locking {@c fImage} */
	TWWWPixelMap *fPixmap;

	/** The pointer obtained by locking {@c fPixmap} */
	TColor *fPixel;


	/*** For saving the current location of data buffer ***/

	/** The start of PNG data */
	slim_byte *fDataStart; 

	/** Decoder will read this byte */
	slim_byte *fDataNext;  

	/** Available data + 1 */
	slim_byte *fDataTail;  

	/** Decoder will temporary write this buffer */
	slim_byte *fRowBuf;

	/** For notifying that a frame was appended to {@c fImage} */
	slim_bool fFrameAppended;

	/** The polling state */
	slim_int fPoll;


	/** For using libpng */
	png_structp fStructPtr;

	/** For using libpng */
	png_infop fInfoPtr;

	/** setjmp buffer */
	jmp_buf fJmpbuf;


	/*** Image properties ***/

	/**	 */
	slim_int fWidth;

	/**	 */
	slim_int fHeight;

	/**	 */
	slim_int fOutputWidth;

	/**	 */
	slim_int fOutputHeight;

	/**	 */
	slim_int fResizeWidth;

	/**	 */
	slim_int fResizeHeight;

	/**	 */
	slim_int fDepth;

	/**	 */
	slim_int fColorType;

	/**	 */
	slim_int fInterlaceType;

	/** The number of interlace-passes.	 1 if Normal.  7 if Adam7 interlace. */
	slim_int fPasses; 

	/** fWidth * 4 if ARGB, etc. */
	slim_int fRowBytes; 


	/*** Palette properties ***/

	/**
	 * If #fCLUTSpecialPNGMode == slim_true and #fUserPalette != slim_nil,
	 * this user palette is to be used.
	 *
	 * This is usefull for easy handling of ARIB STD-B24 CLUT-Special PNG  or MNG.
	 *
	 * If #fCLUTSpecialPNGMode == slim_false and PLTE chunk is empty,
	 * this user palette is to be used.
	 *
	 * This is usefull for handling of an embedded PNG of MNG with global PLTE.
	 */
	png_colorp fUserPalette;

	/** The transparency part of #fUserPalette (PNG native opacity) */
	png_bytep fUserPaletteTrans;

	/** The number of {@l TColor}s in the #fUserPalette */
	slim_int fUserPaletteSize;


	/** true if the decoder is to skip reading the signature */
	slim_bool fSkipSignature;

	/** Force the decoder to treat input data as CLUT-special PNG */
	slim_bool fCLUTSpecialPNGMode;
};
typedef struct TLIBPNGDecoder_ TLIBPNGDecoder;

/********************* constant *********************/

SLIM_ROM slim_byte cSlim_PNG_Signature[] = {
	137, 80, 78, 71, 13, 10, 26, 10
};

#define SLIM_PNG_SIGNATURE_LEN (sizeof(cSlim_PNG_Signature) / sizeof(slim_byte))

/* Location in a PNG file */
#define LOCATION_OF_WIDTH (SLIM_PNG_SIGNATURE_LEN + 4 + 4)
#define LOCATION_OF_HEIGHT (LOCATION_OF_WIDTH + 4)


/******************** macro ********************/

#define IS_OUTPUTTING_CLUT_INDEX(decoder) \
 ((decoder)->fCLUTSpecialPNGMode && (decoder)->fUserPalette == slim_nil)

/** Peek positive 32 bits according as big-endian */
#define SLIM_PEEK_P32_BE(addr)	\
  ((slim_int)(SLIM_PEEK_32_BE_UA(addr) & 0x7fffffff))  /* Ignore MSB */

/******************** prototype ********************/

/* Free memory from internal libpng struct */
void png_destroy_struct(png_voidp struct_ptr); /* Ugh!: libpng PRIVATE */

/******************** variable ********************/

/******************** function ********************/

/***********************************************
 * libpng-dependent funtion.
 *
 * If you want to modify or maintain the following code,
 * you have to read libpng-manual.txt carefully.
 * Particularly, the section of "Reading PNG files progressively"
 * is important !
 */

/*** handler ***/

static void
slim_png_error_handler(png_structp in_struct_ptr, png_const_charp in_message)
{
	TLIBPNGDecoder *decoder;

	SLIM_DP(("PNG Error : %s\n", in_message));
	/* retrieve the pointer set at png_create_read_struct_2() or png_set_error_fn() */
	decoder = (TLIBPNGDecoder*)png_get_error_ptr(in_struct_ptr);
	if (decoder->fStructPtr == slim_nil) {
		SLIM_ASSERT(in_struct_ptr != slim_nil);
		png_free(in_struct_ptr, in_struct_ptr->zbuf);
		in_struct_ptr->zbuf = slim_nil;
		png_destroy_struct(in_struct_ptr); /* Ugh!: libpng PRIVATE */
	}
	longjmp(decoder->fJmpbuf, 1);
}

static void
slim_png_warning_handler(png_structp in_struct_ptr, png_const_charp in_message)
{
	SLIM_DP(("PNG Warning : %s\n", in_message));
}

static png_voidp
slim_png_malloc_handler(png_structp struct_ptr, png_size_t in_size)
{
	png_voidp ret;
	SLIM_ASSERT((slim_int)in_size > 0);
	SLIM_FROM_PUSH(SLIM_CODEC_FROM_PNG);
#ifdef STB_PATCHES_229
	ret = MEMALIGN((slim_int)in_size);
#else
	ret = slim_memory_alloc((slim_int)in_size);
#endif
	SLIM_FROM_POP();
	return ret;
}

static void
slim_png_free_handler(png_structp in_struct_ptr, png_voidp in_ptr)
{
	SLIM_ASSERT(in_ptr != slim_nil);
#ifdef STB_PATCHES_229
	MEMFREE(in_ptr);
#else
	slim_memory_free(in_ptr);
#endif
}

/*** misc function ***/

static void
slim_png_set_filler(png_structp in_struct_ptr)
{
	/* Set filler in order to treat alpha-less color as fully opaque one */
	png_set_filler(in_struct_ptr, 0x00, PNG_FILLER_BEFORE);
}

/**** callback *****/

/**
 * This function is called (as set by
 * png_set_progressive_read_fn() below) when enough data
 * has been supplied so all of the header has been read.
 */
static void
slim_png_info_callback(png_structp in_struct_ptr, png_infop in_info_ptr) 
{
	TLIBPNGDecoder *decoder;
	png_colorp palette;
	slim_int num_palette, imageSrcType;

	/* retrieve the pointer set at png_set_progressive_read_fn() */
	decoder = png_get_progressive_ptr(in_struct_ptr);

	if (png_get_IHDR(in_struct_ptr, in_info_ptr,
					 (png_uint_32*)&decoder->fWidth, (png_uint_32*)&decoder->fHeight,
					 &decoder->fDepth, &decoder->fColorType,
					 &decoder->fInterlaceType,
					 slim_nil, slim_nil) == 0) {
		png_error(in_struct_ptr, "Couldn't get IHDR !\n");
	}
	decoder->fResizeWidth = decoder->fWidth; decoder->fResizeHeight = decoder->fHeight;
	slim_decoder_calc_scale(&decoder->fResizeWidth, &decoder->fResizeHeight, decoder->fOutputWidth, decoder->fOutputHeight);

	/* SLIM_DP(("ColorType= %d\n", decoder->fColorType)); */

	/*
	 * Tell libpng to expand each pixel to 4 bytes except for CLUT-special PNG.
	 * 4 bytes means A,R,G,B.  'A' represents transparency, namely,
	 * A == 0xff means fully transparent, and A == 0x00 means fully opaque.
	 */
	if (decoder->fDepth < 8) {
		png_set_packing(in_struct_ptr);
	} else if (decoder->fDepth == 16) {
		png_set_strip_16(in_struct_ptr);
	}
	switch (decoder->fColorType) {
	case PNG_COLOR_TYPE_GRAY:
		/* Each pixel is a GRAYSCALE sample */
		if (decoder->fCLUTSpecialPNGMode) {
			png_error(in_struct_ptr, "Not a CLUT-Special PNG");
		}
		png_set_gray_1_2_4_to_8(in_struct_ptr);
		png_set_gray_to_rgb(in_struct_ptr);
		if (png_get_valid(in_struct_ptr, in_info_ptr, PNG_INFO_tRNS)) {
			png_set_tRNS_to_alpha(in_struct_ptr);
			png_set_invert_alpha(in_struct_ptr);
			png_set_swap_alpha(in_struct_ptr);
		} else {
			slim_png_set_filler(in_struct_ptr);
		}
		break;
	case PNG_COLOR_TYPE_RGB:
		/* Each pixel is an R,G,B triple */
		if (decoder->fCLUTSpecialPNGMode) {
			png_error(in_struct_ptr, "Not a CLUT-Special PNG");
		}
		if (png_get_valid(in_struct_ptr, in_info_ptr, PNG_INFO_tRNS)) {
			png_set_tRNS_to_alpha(in_struct_ptr);
			png_set_invert_alpha(in_struct_ptr);
			png_set_swap_alpha(in_struct_ptr);
		} else {
			slim_png_set_filler(in_struct_ptr);
		}
		break;
	case PNG_COLOR_TYPE_PALETTE:
		/* Each pixel is a PALETTE index;
		   a PLTE chunk must appear except for CLUT-special PNG */
		if (decoder->fCLUTSpecialPNGMode) {
			/* ARIB STD-B24 CLUT-Special PNG (without PLTE) */
			if (decoder->fUserPalette != slim_nil) {
				/* Easy handling by using the user palette */
				png_set_PLTE(in_struct_ptr, in_info_ptr,
							 decoder->fUserPalette, decoder->fUserPaletteSize);
				png_set_tRNS(in_struct_ptr, in_info_ptr,
							 decoder->fUserPaletteTrans, decoder->fUserPaletteSize,
							 slim_nil);
			}
		} else {
			if (png_get_PLTE(in_struct_ptr, in_info_ptr,
							 &palette, &num_palette) == 0) {
				png_error(in_struct_ptr, "No PLTE chunk was found");
			}
			if (num_palette > 0) {
				/* Normal PNG (with PLTE) */
				png_set_palette_to_rgb(in_struct_ptr);
				if (png_get_valid(in_struct_ptr, in_info_ptr, PNG_INFO_tRNS)) {
					png_set_tRNS_to_alpha(in_struct_ptr);
					png_set_invert_alpha(in_struct_ptr);
					png_set_swap_alpha(in_struct_ptr);
				} else {
					slim_png_set_filler(in_struct_ptr);
				}
			} else {
				/* Embedded PNG (with empty PLTE) of MNG with global PLTE */
				if (decoder->fUserPalette != slim_nil) {
					png_set_PLTE(in_struct_ptr, in_info_ptr,
								 decoder->fUserPalette, decoder->fUserPaletteSize);
					png_set_tRNS(in_struct_ptr, in_info_ptr,
								 decoder->fUserPaletteTrans, decoder->fUserPaletteSize,
								 slim_nil);
				} else {
					png_error(in_struct_ptr, "The user palette for global PLTE was NOT prepared");
				}
				png_set_tRNS_to_alpha(in_struct_ptr);
				png_set_invert_alpha(in_struct_ptr);
				png_set_swap_alpha(in_struct_ptr);
			}
		}
		break;
	case PNG_COLOR_TYPE_GRAY_ALPHA:
		/* Each pixel is a GRAYSCALE sample, followed by an ALPHA sample */
		if (decoder->fCLUTSpecialPNGMode) {
			png_error(in_struct_ptr, "Not a CLUT-Special PNG");
		}
		png_set_gray_to_rgb(in_struct_ptr);
		png_set_invert_alpha(in_struct_ptr);
		png_set_swap_alpha(in_struct_ptr);
		break;
	case  PNG_COLOR_TYPE_RGB_ALPHA:
		/* Each pixel is an R,G,B triple, followed by an ALPHA sample */
		if (decoder->fCLUTSpecialPNGMode) {
			png_error(in_struct_ptr, "Not a CLUT-Special PNG");
		}
		png_set_invert_alpha(in_struct_ptr);
		png_set_swap_alpha(in_struct_ptr);
		break;
	default:
		png_error(in_struct_ptr, "Unknown color-type !\n");
		break;
	}
	/* Enable the interlace handling */
	decoder->fPasses = png_set_interlace_handling(in_struct_ptr);

	png_read_update_info(in_struct_ptr, in_info_ptr);

	decoder->fRowBytes = SLIM_ROUNDUP_P2(png_get_rowbytes(in_struct_ptr, in_info_ptr), SLIM_WWWPIXMAP_SCANLINEALIGN);

	/* Allocate memory of a frame */
	if (IS_OUTPUTTING_CLUT_INDEX(decoder)) {
		imageSrcType = SLIM_WWWIMAGE_SRC_CLUTINDEX;
	} else {
		imageSrcType = SLIM_WWWIMAGE_SRC_ARGB32;
	}
	if (decoder->fOutputWidth != decoder->fWidth) {
		decoder->fRowBuf = slim_memory_zeroalloc(decoder->fRowBytes);
		if (! decoder->fRowBuf) {
			decoder->fPoll = SLIM_POLL_ERROR;
			png_error(in_struct_ptr, "Couldn't allocate memory of a row");
		}
	}
	if (! TWWWImage_AppendFirstFrame(decoder->fImage, imageSrcType,
									 decoder->fResizeWidth, decoder->fResizeHeight)) {
		decoder->fPoll = SLIM_POLL_ERROR;
		png_error(in_struct_ptr, "Couldn't allocate memory of a frame");
	}
	decoder->fFrameAppended = slim_true;
	decoder->fPixmap = TWWWImage_LockPixelMap(decoder->fImage, 0);
	decoder->fPixel = TWWWPixelMap_LockPixel(decoder->fPixmap, slim_nil, slim_nil);

	decoder->fPixmap->fDirtyLineStart = 0;
#if 0
	SLIM_DP(("width=%d, height=%d, passes=%d\n",
			 decoder->fWidth, decoder->fHeight, decoder->fPasses));
	SLIM_DP(("PNG decoding Start !\n"));
#endif
}

static void
convert_to_TColor_resize(TLIBPNGDecoder *decoder, slim_byte *in_src_row, slim_byte *in_dst_row)
{
	/* adjusting to the color-format of SLIM */
	int src_x, resized_x, a,r,g,b, width, resize_width;
	TColor color;
	resize_width = decoder->fResizeWidth;
	width = decoder->fWidth;
	for (resized_x = 0; resized_x < resize_width; resized_x++) {
		src_x = resized_x * width / resize_width * 4;
		a = SLIM_COLOR_TRANSPARENT_TO_ALPHA(in_src_row[src_x++]);
		r = in_src_row[src_x++];
		g = in_src_row[src_x++];
		b = in_src_row[src_x];
		color = SLIM_COLOR_ARGB(a, r, g, b);
		SLIM_POKE_32_NE_AL(&in_dst_row[resized_x * 4], color);
	
	}
}

static void
convert_from_TColor_resize(TLIBPNGDecoder *decoder, slim_byte *in_src_row, slim_byte *in_dst_row)
{
	int src_x, dst_x, dst_index, row_bytes, pix_bytes, width, resize_width;
	TColor color;
	row_bytes = decoder->fRowBytes;
	width = decoder->fWidth;
	pix_bytes = row_bytes / width;
	resize_width = decoder->fResizeWidth;
	for (dst_index = dst_x = 0; dst_x < width; dst_x++) {
		src_x = (dst_x * resize_width + width - 1) / width;
		color = SLIM_PEEK_32_NE_AL(&in_src_row[src_x * pix_bytes]);
		in_dst_row[dst_index++]	= (slim_byte)SLIM_COLOR_PEEK_TRANSPARENT(color);
		in_dst_row[dst_index++] = (slim_byte)SLIM_COLOR_PEEK_RED(color);
		in_dst_row[dst_index++] = (slim_byte)SLIM_COLOR_PEEK_GREEN(color);
		in_dst_row[dst_index++] = (slim_byte)SLIM_COLOR_PEEK_BLUE(color);
	}
}

static void
convert_to_TColor(TLIBPNGDecoder *decoder, slim_byte *in_src_row, slim_byte *in_dst_row)
{
	/* adjusting to the color-format of SLIM */
	int i, a,r,g,b, row_bytes;
	row_bytes = decoder->fRowBytes;
	for (i = 0; i < row_bytes; i += 4) {
		a = SLIM_COLOR_TRANSPARENT_TO_ALPHA(in_src_row[i]);
		r = in_src_row[i+1];
		g = in_src_row[i+2];
		b = in_src_row[i+3];
		SLIM_POKE_32_NE_AL(&in_dst_row[i], SLIM_COLOR_ARGB(a, r, g, b));
	}
}

static void
convert_from_TColor(TLIBPNGDecoder *decoder, slim_byte *in_src_row, slim_byte *in_dst_row)
{
	int i, row_bytes;
	TColor c;
	row_bytes = decoder->fRowBytes;
	for (i = 0; i < row_bytes; i += 4) {
		c = SLIM_PEEK_32_NE_AL(&in_src_row[i]);
		in_dst_row[i]	= (slim_byte)SLIM_COLOR_PEEK_TRANSPARENT(c);
		in_dst_row[i+1] = (slim_byte)SLIM_COLOR_PEEK_RED(c);
		in_dst_row[i+2] = (slim_byte)SLIM_COLOR_PEEK_GREEN(c);
		in_dst_row[i+3] = (slim_byte)SLIM_COLOR_PEEK_BLUE(c);
	}
}

/**
 * This function is called when each row of image data is complete.
 */
static void
slim_png_row_callback(png_structp in_struct_ptr, png_bytep in_new_row,
					  png_uint_32 in_row_num, slim_int in_pass) 
{
	TLIBPNGDecoder *decoder;
	png_bytep old_row;
	slim_byte *pixelBuffer;
	slim_int index, row_num;

	/* retrieve the pointer set at png_set_progressive_read_fn() */
	decoder = png_get_progressive_ptr(in_struct_ptr);
#if 0
	SLIM_DP((" pass=%d, row_num=%3d : \n", in_pass, in_row_num));
#endif

	if (in_row_num >= decoder->fHeight) {
		slim_png_error_handler(in_struct_ptr, "in_row_num >= height");
		/* Never comes here because of longjmp */
	}

	row_num = in_row_num * decoder->fResizeHeight / decoder->fHeight; 
	index = row_num	* (decoder->fRowBytes * decoder->fResizeWidth / decoder->fWidth);
	pixelBuffer = (slim_byte*)decoder->fPixel;
	old_row = &pixelBuffer[index];

	if (decoder->fResizeWidth != decoder->fWidth) {
		SLIM_ASSERT(decoder->fRowBuf);
		if (! IS_OUTPUTTING_CLUT_INDEX(decoder)) {
			convert_from_TColor_resize(decoder, old_row, decoder->fRowBuf);
		}
		png_progressive_combine_row(in_struct_ptr, decoder->fRowBuf, in_new_row);
		if (! IS_OUTPUTTING_CLUT_INDEX(decoder)) {
			convert_to_TColor_resize(decoder, decoder->fRowBuf, old_row);
		}
	} else {
		if (! IS_OUTPUTTING_CLUT_INDEX(decoder)) {
			convert_from_TColor(decoder, old_row, old_row);
		}
		png_progressive_combine_row(in_struct_ptr, old_row, in_new_row);
		if (! IS_OUTPUTTING_CLUT_INDEX(decoder)) {
			convert_to_TColor(decoder, old_row, old_row);
		}
	}

	if (decoder->fPixmap->fDirtyLines == 0 || row_num == 0)
		decoder->fPixmap->fDirtyLineStart = row_num;

	if (in_pass == 0) {
		decoder->fPixmap->fValidLines = row_num + 1;
		decoder->fPixmap->fDirtyLines = row_num + 1 - decoder->fPixmap->fDirtyLineStart;
	} else {
		decoder->fPixmap->fValidLines = decoder->fOutputHeight;
		decoder->fPixmap->fDirtyLines = decoder->fOutputHeight - decoder->fPixmap->fDirtyLineStart;
	}
#if 0
	decoder->fPoll = SLIM_POLL_CONTINUE;

	if (in_row_num == decoder->fHeight - 1) {
		/* Notify to display the interlaced image */
		decoder->fPoll = SLIM_POLL_CONTINUE;
	}
#endif
}

/**
 * This function is called after the whole image
 * has been read, including any chunks after the
 * image (up to and including the IEND).  
 */
static void
slim_png_end_callback(png_structp in_struct_ptr, png_infop in_info) 
{
	TLIBPNGDecoder *decoder;

	/* retrieve the pointer set at png_set_progressive_read_fn() */
	decoder = png_get_progressive_ptr(in_struct_ptr);

	decoder->fPoll = SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;
}

/**** function *****/

static slim_bool slim_png_finalize(TLIBPNGDecoder *decoder);

/**
 * Initialize a progressive decoder.
 *
 * @return	slim_true  if initialization succeed.
 */
static slim_bool
slim_png_initialize(TLIBPNGDecoder *decoder)
{
	if (setjmp(decoder->fJmpbuf)) {
		/* Error handling only for initialization */
		if (decoder->fStructPtr != slim_nil) {
			if (decoder->fInfoPtr != slim_nil) {
				png_destroy_info_struct(decoder->fStructPtr, &decoder->fInfoPtr);
			}
			png_free(decoder->fStructPtr, decoder->fStructPtr->zbuf);
			decoder->fStructPtr->zbuf = slim_nil;
			png_destroy_struct(decoder->fStructPtr); /* Ugh!: libpng PRIVATE */
			decoder->fStructPtr = slim_nil;
		}
		return slim_false;
	}
	decoder->fStructPtr = png_create_read_struct_2
		(PNG_LIBPNG_VER_STRING, (png_voidp)decoder,
		 slim_png_error_handler, slim_png_warning_handler, slim_nil,
		 slim_png_malloc_handler, slim_png_free_handler);
	if (!decoder->fStructPtr)
		return slim_false;

	decoder->fInfoPtr = png_create_info_struct(decoder->fStructPtr);
	if (!decoder->fInfoPtr) {
		png_destroy_read_struct(&decoder->fStructPtr, (png_infopp)slim_nil,
								(png_infopp)slim_nil);
		decoder->fStructPtr = slim_nil;
		return slim_false;
	}

	return slim_true;
}

/**
 * Finalize a progressive decoder.
 *
 * @return	slim_true  if finalization succeed.
 */
static slim_bool
slim_png_finalize(TLIBPNGDecoder *decoder)
{
	if (decoder->fStructPtr != slim_nil) {
		png_destroy_read_struct(&decoder->fStructPtr, &decoder->fInfoPtr,
								(png_infopp)slim_nil);
		decoder->fStructPtr = slim_nil;
		decoder->fInfoPtr = slim_nil;
	}
	return slim_true;
}

/**
 * A function that is called from TLIBPNGDecoder_Progress() 
 * as blocks of data are received.
 *
 * @param  in_buffer  the pointer to the next available PNG data 
 * @param  in_length  the length of the next available PNG data.
 *
 *						  in_buffer
 * fDataStart			  fDataNext			fDataTail
 * +======================+=================+==============+
 * |##### consumed #######| => =>			|			   |
 * |######### available PNG data ###########| => =>		   |
 * +======================+=================+==============+
 *						  |<-- in_length -->|
 *
 * @return	slim_true  if processing data succeed.
 */
static slim_bool
slim_png_process_data(TLIBPNGDecoder *decoder, png_bytep in_buffer, png_uint_32 in_length) 
{
	if (setjmp(decoder->fJmpbuf)) {
		slim_png_finalize(decoder);
		return slim_false;
	}

	png_set_error_fn(decoder->fStructPtr, (png_voidp)decoder,
					 slim_png_error_handler, slim_png_warning_handler);
	png_set_progressive_read_fn(decoder->fStructPtr, (png_voidp)decoder,
								slim_png_info_callback, slim_png_row_callback,
								slim_png_end_callback);

	if (decoder->fSkipSignature)
		png_set_sig_bytes(decoder->fStructPtr, SLIM_PNG_SIGNATURE_LEN);

	png_process_data(decoder->fStructPtr, decoder->fInfoPtr,
					 in_buffer, in_length);
	return slim_true;
}

/*************************************************
 * libpng-independent function 
 */

/**
 * Delete the user palette.
 */
static void
TLIBPNGDecoder_DeleteUserPalette(TLIBPNGDecoder *self)
{
	slim_memory_free(self->fUserPalette);
	self->fUserPalette = slim_nil;
	slim_memory_free(self->fUserPaletteTrans);
	self->fUserPaletteTrans = slim_nil;
	self->fUserPaletteSize = 0;
}

/**
 * Check the PNG signature.
 *
 * @param  in_buf  the buffer where the PNG data is stored.
 * @param  in_length  the length of the buffer.
 *
 * @return	slim_true  if the signature of the PNG data is valid.
 */
slim_bool
LIBPNGDecoder_IsValidSignature(slim_byte *in_buf, slim_int in_length)
{
	if (in_length < SLIM_PNG_SIGNATURE_LEN) {
		return slim_false;
	}
	if (slim_memcmp(in_buf, (void*)cSlim_PNG_Signature, SLIM_PNG_SIGNATURE_LEN) == 0) {
		return slim_true;
	} else {
		return slim_false;
	}
}

/**
 * Directly get the size of the image in a PNG data.
 *
 * @param in_buf   the buffer where a PNG data is stored.
 * @param in_cur_len   the current length of available PNG data.
 * @param in_whole_len	 the whole length of a PNG data.
 * @param *out_width   the width of an image.
 * @param *out_height	the height of an image.
 *
 * @return	polling status.
 */
static slim_int
LIBPNGDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	slim_byte *p;
	slim_int w, h;
	
	if (in_cur_len < LOCATION_OF_HEIGHT + 4) {
		if (in_cur_len == in_whole_len)
			return SLIM_POLL_ERROR;
		return SLIM_POLL_CONTINUE;
	}
	p = in_buf;
	if (! LIBPNGDecoder_IsValidSignature(p, in_cur_len)) {
		return SLIM_POLL_ERROR;
	}
	w = SLIM_PEEK_P32_BE(&p[LOCATION_OF_WIDTH]);
	h = SLIM_PEEK_P32_BE(&p[LOCATION_OF_HEIGHT]);
	if (w <= 0 || h <= 0)
		return SLIM_POLL_ERROR;
	slim_decoder_calc_scale(&w, &h, in_output_width, in_output_height);
	if (w <= 0 || h <= 0)
		return SLIM_POLL_ERROR;
	*out_width = w;
	*out_height = h;
	return SLIM_POLL_DONE;
}

/**
 * Create a new PNG decoder.
 *
 * @return	slim_nil  if creating a new PNG decoder is failed.
 *			handle of TImageDecoder	 if success.
 */
static TImageDecoder
LIBPNGDecoder_New(void *in_class)
{
	slim_handle h;
	TLIBPNGDecoder *self;
	slim_bool ret;

	/*SLIM_DP(("LIBPNGDecoder_New()"));*/
	SLIM_FROM_PUSH(SLIM_CODEC_FROM_PNG);
#ifdef STB_PATCHES_229
	h = MEMALIGN(sizeof(TLIBPNGDecoder));
#else
	h = slim_handle_alloc(sizeof(TLIBPNGDecoder));
#endif

	SLIM_FROM_POP();
	if (h == slim_nil)
		return slim_nil;
	self = slim_handle_lock(h);

	self->fBase.fClass = in_class;
	self->fImage = slim_nil;
	self->fPixmap = slim_nil;
	self->fPixel = slim_nil;

	self->fDataStart = slim_nil;
	self->fDataNext = slim_nil;
	self->fDataTail = slim_nil;

	self->fRowBuf = slim_nil;

	self->fFrameAppended = slim_false;

	self->fPoll = SLIM_POLL_CONTINUE;

	self->fStructPtr = slim_nil;
	self->fInfoPtr = slim_nil;

	self->fOutputWidth = -2;
	self->fOutputHeight = -2;

	self->fUserPalette = slim_nil;
	self->fUserPaletteTrans = slim_nil;
	self->fUserPaletteSize = 0;

	self->fSkipSignature = slim_false;
	self->fCLUTSpecialPNGMode = slim_false;

	ret = slim_png_initialize(self);
	
	slim_handle_unlock(h);

	if (! ret) {
		slim_handle_free(h);
		return slim_nil;
	} else
		return (TImageDecoder)h;
}

/**
 * Delete the PNG decoder designated by {@c in_decoder}.
 */
static void
TLIBPNGDecoder_Delete(TImageDecoder in_decoder)
{
	TLIBPNGDecoder *self;

	self = slim_handle_lock((slim_handle)in_decoder);
	slim_png_finalize(self);
	if (self->fUserPalette) {
		TLIBPNGDecoder_DeleteUserPalette(self);
	}
	if (self->fRowBuf) {
		slim_memory_free(self->fRowBuf);
	}
	slim_handle_unlock((slim_handle)in_decoder);


#ifdef STB_PATCHES_229
	MEMFREE((slim_handle)in_decoder);
#else
	slim_handle_free((slim_handle)in_decoder);
#endif

}

/**
 * Decode PNG data progressively
 *
 * @param in_decoder  the handle of PNG-decoder
 * @param in_image	the handle of the target image
 *					in which the decoded data is to be stored.
 *					TWWWImage_AppendFirstFrame() or TWWWImage_AppendFrame() is
 *					automatically called in this function, so that caller must 
 *					not prepare frames.
 * @param in_buf  the pointer to the buffer of PNG data.
 * @param in_cur_len  the current length of available PNG data.
 * @param in_whole_len	the whole length of PNG data.
 *						-1 means that the length is unknown.
 *
 * @return	polling status
 *
 * in_buf
 * fDataStart			  fDataNext		fDataTail
 * +======================+=============+==================+
 * |##### consumed #######| => =>		|				   |
 * |####### available PNG data #########| => =>			   |
 * +====================================+==================+
 * |<--------- in_cur_len ------------->|				   |
 * |<----------------------- in_whole_len ---------------->|
 */
static slim_int
TLIBPNGDecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
					 slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
					 slim_int in_output_width, slim_int in_output_height)
{
	TLIBPNGDecoder *self;
	slim_int poll;
	slim_int consumed_len;
	slim_bool do_it_again = slim_false;

	self = slim_handle_lock((slim_handle)in_decoder);
	if (self->fPoll & SLIM_POLL_DONEBIT) {
		poll = self->fPoll;
		goto escape;
	}
	self->fPoll = SLIM_POLL_SLEEP;
	self->fImage = in_image;
	/* adjust pointers; in_buf may be different whenever called */
	consumed_len = self->fDataNext - self->fDataStart;
	if (consumed_len + SLIM_PNG_MAX_CONSUME_LEN < in_cur_len) {
		do_it_again = slim_true;
		in_cur_len = consumed_len + SLIM_PNG_MAX_CONSUME_LEN;
	}
	self->fDataNext = in_buf + consumed_len;
	self->fDataStart = in_buf;
	self->fDataTail = in_buf + in_cur_len;

	if(self->fOutputWidth == -2 && in_output_width >= -1)
		self->fOutputWidth = in_output_width;
	if(self->fOutputHeight == -2 && in_output_height >= -1)
		self->fOutputHeight = in_output_height;

	if (self->fFrameAppended) {
		self->fPixmap = TWWWImage_LockPixelMap(self->fImage, 0);
		self->fPixel = TWWWPixelMap_LockPixel(self->fPixmap, slim_nil, slim_nil);
	}
	if (! slim_png_process_data(self, self->fDataNext,
								self->fDataTail - self->fDataNext)) {
		if (self->fPoll == SLIM_POLL_SLEEP) 
			poll = SLIM_POLL_ERROR;
		else
			poll = self->fPoll;
	} else {
		poll = self->fPoll;
	}

	if (poll == SLIM_POLL_SLEEP) {
		if (in_whole_len >= 0 && in_cur_len == in_whole_len)
			poll = SLIM_POLL_ERROR;
		else if (do_it_again)
			poll = SLIM_POLL_CONTINUE;
	}

	self->fDataNext = self->fDataTail;
	if (self->fFrameAppended) {
		if ((poll & SLIM_POLL_DONEBIT) && TWWWImage_Frames(self->fImage) == 1) {
			self->fPixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
		}
		TWWWPixelMap_UnlockPixel(self->fPixmap);
		TWWWImage_UnlockPixelMap(self->fImage, 0);
	}
escape:
	slim_handle_unlock((slim_handle)in_decoder);
	return poll;
}

static slim_int
TLIBPNGDecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	return SLIM_E_GENERIC;
}

static void
TLIBPNGDecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* API */

/**
 * Initialize the class-object of PNG-decoder.
 */
SLIM_API void
LIBPNGDecoder_Initialize(TLIBPNGDecoderClass *in_class)
{
	in_class->fBase.fGetSizeProc = LIBPNGDecoder_GetSize;
	in_class->fBase.fNewProc = LIBPNGDecoder_New;
	in_class->fBase.fDeleteProc = TLIBPNGDecoder_Delete;
	in_class->fBase.fProgressProc = TLIBPNGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = TLIBPNGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = TLIBPNGDecoder_TidyFrame;
}

/**
 * Finalize the class-object of PNG-decoder.
 */
SLIM_API void
LIBPNGDecoder_Finalize(TLIBPNGDecoderClass *in_class)
{
}

/**
 * Set the user palette.
 *
 * If #fCLUTSpecialPNGMode == slim_true and #fUserPalette != slim_nil,
 * this user palette is to be used for expanding a palette index to an ARGB-color pixel.
 *
 * This is usefull for easy handling of an ARIB STD-B24 CLUT-Special PNG	 or MNG.
 *
 * If #fCLUTSpecialPNGMode == slim_false and a PLTE chunk is empty,
 * this user palette is to be used for expanding a palette index to an ARGB-color pixel.
 *
 * This is usefull for handling of an embedded PNG of a MNG with global PLTE.
 *
 * This function should be used before calling TLIBPNGDecoder_Progress()
 *
 * @param in_decoder
 * @param in_palette  The array of {@l TColor}.
 *					  these data are copied to #fUserPalette and #fUserPaletteTrans.
 * @param in_num_palette  The number of {@l TColor}s in {@c in_palette}.
 */
void
TLIBPNGDecoder_SetUserPalette(TImageDecoder in_decoder, TColor *in_palette,
						   slim_int in_num_palette)
{
	TLIBPNGDecoder *self;
	slim_int i;

	self = (TLIBPNGDecoder*)slim_handle_lock((slim_handle)in_decoder);

	if (in_palette == slim_nil) {
		TLIBPNGDecoder_DeleteUserPalette(self);
		goto escape;
	}
	if (self->fUserPalette) {
		TLIBPNGDecoder_DeleteUserPalette(self);
	}

	self->fUserPalette = slim_memory_alloc(sizeof(png_color) * in_num_palette);
	if (self->fUserPalette == slim_nil) {
		SLIM_DP(("Couldn't allocate the memory for fUserPalette."));
		goto escape;
	}
	self->fUserPaletteTrans = slim_memory_alloc(sizeof(png_byte) * in_num_palette);
	if (self->fUserPaletteTrans == slim_nil) {
		SLIM_DP(("Couldn't allocate the memory for fUserPaletteTrans."));
		slim_memory_free(self->fUserPalette);
		self->fUserPalette = slim_nil;
		goto escape;
	}
	self->fUserPaletteSize = in_num_palette;

	for (i = 0; i < in_num_palette; i++) {
		TColor c;
		c = in_palette[i];
		self->fUserPaletteTrans[i]	= (png_byte)SLIM_COLOR_PEEK_OPAQUE(c);
		self->fUserPalette[i].red	= (png_byte)SLIM_COLOR_PEEK_RED(c);
		self->fUserPalette[i].green = (png_byte)SLIM_COLOR_PEEK_GREEN(c);
		self->fUserPalette[i].blue	= (png_byte)SLIM_COLOR_PEEK_BLUE(c);
	}
 escape:
	slim_handle_unlock((slim_handle)in_decoder);
}

/**
 * Set the decoder to skip reading the PNG-signature.
 *
 * This function should be used before calling TLIBPNGDecoder_Progress()
 */
void
TLIBPNGDecoder_SetSkipSignature(TImageDecoder in_decoder)
{
	TLIBPNGDecoder *self;

	self = (TLIBPNGDecoder*)slim_handle_lock((slim_handle)in_decoder);
	self->fSkipSignature = slim_true;
	slim_handle_unlock((slim_handle)in_decoder);
}

/**
 * Set the decoder to treat input data as CLUT-special PNG.
 * In CLUT-special PNG mode, the decoder ignores a PLTE chunk and outputs a palette index.
 *
 * This function should be used before calling TLIBPNGDecoder_Progress()
 */
void
TLIBPNGDecoder_SetCLUTSpecialPNGMode(TImageDecoder in_decoder)
{
	TLIBPNGDecoder *self;

	self = (TLIBPNGDecoder*)slim_handle_lock((slim_handle)in_decoder);
	self->fCLUTSpecialPNGMode = slim_true;
	slim_handle_unlock((slim_handle)in_decoder);
}

#endif /* SLIM_CONFIG_USE_PNG */
