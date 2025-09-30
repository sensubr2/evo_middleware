/* Simulation image decoder implementation */

#include <slim/libcodec.h>
#include <slim/wave/wvpeer.h>

#ifdef STB_PATCHES_108
#include <slim/codec/gfxpng.h> 
/*#include <peer/wv_peer_image.h>*/

/********************* constant *********************/

SLIM_ROM slim_byte cSlim_PNG_Signature[] = {
	137, 80, 78, 71, 13, 10, 26, 10
};

#define SLIM_PNG_SIGNATURE_LEN (sizeof(cSlim_PNG_Signature) / sizeof(slim_byte))

/* Location in a PNG file */
#define LOCATION_OF_WIDTH (SLIM_PNG_SIGNATURE_LEN + 4 + 4)
#define LOCATION_OF_HEIGHT (LOCATION_OF_WIDTH + 4)

/** Peek positive 32 bits according as big-endian */
#define SLIM_PEEK_P32_BE(addr)	\
((slim_int)(SLIM_PEEK_32_BE_UA(addr) & 0x7fffffff))  /* Ignore MSB */

/* GFXPNGDecoder structure */
struct TGFXPNGDecoder_ {
	iTImageDecoder fBase;
	slim_opaque gfx_image;
	slim_int fWholeLen;
	slim_int fCurrentLen;
	slim_int fConsumedLen;
	slim_int fPixmapType;
};
typedef struct TGFXPNGDecoder_ TGFXPNGDecoder;

TImageDecoder
GFXPNGDecoder_New(void *in_class)
{
	slim_handle decoderHandle;
	TImageDecoder retVal;
	TGFXPNGDecoder *self;
	TGraphicsCaps out_caps;
	
	// Recover Graphics information
	waveGetGraphicsCapsPeer(WAVE_SCREEN_CONTEXT_PRIMARY, &out_caps);
	//
	decoderHandle = slim_handle_alloc(sizeof(TGFXPNGDecoder));
	if (decoderHandle == slim_nil)
	{
		retVal = slim_nil;
	}
	else
	{
		self = slim_handle_lock(decoderHandle);
		self->fBase.fClass = in_class;
		self->gfx_image=slim_nil;
		self->fConsumedLen=0;
		self->fCurrentLen=0;
		self->fWholeLen=0;

		// CHOICE OF PIXELMAP 
		switch (out_caps.fBytesPerPixel) {
		case 1:
			self->fPixmapType=SLIM_WWWIMAGE_SRC_RGB8;
			break;
		case 2:
#ifdef STB_PATCHES_125
			self->fPixmapType=SLIM_WWWIMAGE_SRC_ARGB4444;
#else
			self->fPixmapType=SLIM_WWWIMAGE_SRC_ARGB12;
#endif
			break;
		case 4:
			self->fPixmapType=SLIM_WWWIMAGE_SRC_ARGB32;
			break;
		default:
			SLIM_DP(("We cannot use 0, 3 or more than 4 bytes per pixel\n"));
			break;
		}
		//
		slim_handle_unlock(decoderHandle);
		retVal = (TImageDecoder)decoderHandle;
	}
	return retVal;
}

void
GFXPNGDecoder_Delete(TImageDecoder in_decoder)
{
	TGFXPNGDecoder *self;
	
	self = slim_handle_lock((slim_handle)in_decoder);
	self->gfx_image=slim_nil;
	self->fConsumedLen=0;
	self->fCurrentLen=0;
	self->fWholeLen=0;
	slim_handle_unlock((slim_handle)in_decoder);
	slim_handle_free((slim_handle)in_decoder);
	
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

slim_int 
GFXPNGDecoder_GetSize(void *in_buf, 
					slim_int in_cur_len,
					slim_int in_whole_len, 
					slim_int in_output_width, 
					slim_int in_output_height,
					slim_int *out_width, 
					slim_int *out_height)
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

slim_int 
GFXPNGDecoder_Progress(TImageDecoder self, 
					 TWWWImage in_image,
					 slim_byte *in_buf, 
					 slim_int in_cur_len, 
					 slim_int in_whole_len,
					 slim_int in_output_width, 
					 slim_int in_output_height)
{
	slim_int retVal = SLIM_POLL_ERROR;
	slim_int x, y;
	slim_short *d;
	slim_short *v;
	slim_int *d32;
	slim_int *v32;
	slim_byte *pixel;
	TWWWPixelMap *pixmap;
	slim_byte* bitmap;
	slim_int state;
	slim_opaque image;
	slim_word bytes_per_line;
	slim_int pixelMapType;
	TGFXPNGDecoder *decoder;
	slim_bool* aIsOpaque;
	slim_short *fraX;
	slim_short *fraY; 
	slim_half *fraWidth;  
	slim_half *fraHeight;
	slim_bool isARGB4444=slim_false;

	if(in_whole_len==-1 || in_cur_len != in_whole_len)
	{
		return SLIM_POLL_SLEEP;
	}

	decoder = slim_handle_lock((slim_handle)self);
	pixelMapType = decoder->fPixmapType;

#ifdef STB_PATCHES_125
	if(pixelMapType == SLIM_WWWIMAGE_SRC_ARGB4444)
#else
	if(pixelMapType == SLIM_WWWIMAGE_SRC_ARGB12)
#endif
		isARGB4444 = slim_true;

	state = wv_peer_image_create( decoder->fPixmapType, slim_nil, 0, 0, slim_nil, &image); /*GFX_IMAGE_Create*/
	if (state ==SLIM_POLL_ERROR)
	{
		goto sleep_exit;
	}	
	
	state = wv_peer_image_add_data(image , in_buf, (slim_word)in_cur_len); /*GFX_IMAGE_AddData*/
	if (state ==SLIM_POLL_ERROR)
	{
		goto error_exit;
	}
	
	state = wv_peer_image_resume(image); /*GFX_IMAGE_Resume*/
	switch (state)
	{
		case SLIM_POLL_ERROR:
				goto error_exit;
		case SLIM_POLL_CONTINUE:
		case SLIM_POLL_SLEEP:
				break;
					
	}
		
	//Append a frame to the TWWWImage where we can store the decoded data
	if(TWWWImage_Locate(in_image)->fFrames==0)
#ifndef STB_PATCHES_117
	{

		if(in_output_width ==-1 && in_output_height==-1)
		{
			fraX=slim_memory_alloc(sizeof(*fraX));
			fraY=slim_memory_alloc(sizeof(*fraY));
			fraWidth=slim_memory_alloc(sizeof(*fraWidth));
			fraHeight=slim_memory_alloc(sizeof(*fraHeight));
			wv_peer_image_getImageCoordinates( image,  0, fraX, fraY, fraWidth, fraHeight);/*GFX_IMAGE_GetImageCoordinates*/
			slim_memory_free(fraX);
			slim_memory_free(fraY);
			slim_memory_free(fraWidth);
			slim_memory_free(fraHeight);
			TWWWImage_Unlocate(in_image);
			in_output_width=*fraWidth;
			in_output_height=*fraHeight;
		}
		if (slim_false == TWWWImage_AppendFirstFrame(in_image, pixelMapType, in_output_width, in_output_height))
		{
			slim_handle_unlock((slim_handle)self);
			wv_peer_image_destroy(image);
			return SLIM_POLL_ERROR;
		}

		TWWWImage_Unlocate(in_image);
	}
#endif
#ifdef STB_PATCHES_117
        {
                                fraX=slim_memory_alloc(sizeof(*fraX));
                                fraY=slim_memory_alloc(sizeof(*fraY));
                                fraWidth=slim_memory_alloc(sizeof(*fraWidth));
                                fraHeight=slim_memory_alloc(sizeof(*fraHeight));
                                wv_peer_image_getImageCoordinates( image,  0, fraX, fraY, fraWidth, fraHeight);/*GFX_IMAGE_GetImageCoordinates*/
                                if (slim_false == TWWWImage_AppendFirstFrame(in_image, pixelMapType, *fraWidth, *fraHeight))
                                {
                                                slim_memory_free(fraX);
                                                slim_memory_free(fraY);
                                                slim_memory_free(fraWidth);
                                                slim_memory_free(fraHeight);
                                                TWWWImage_Unlocate(in_image);
                                                slim_handle_unlock((slim_handle)self);
                                                wv_peer_image_destroy(image);
                                                return SLIM_POLL_ERROR;
                                }
                                if(in_output_width ==-1 && in_output_height==-1)
                                {
                                                in_output_width=*fraWidth;
                                                in_output_height=*fraHeight;
                                }
                                slim_memory_free(fraX);
                                slim_memory_free(fraY);
                                slim_memory_free(fraWidth);
                                slim_memory_free(fraHeight);
                                TWWWImage_Unlocate(in_image);
        } 
#endif
	else
	{
		TWWWImage_Unlocate(in_image);
		goto error_exit;
	}

	//This is a JPeg sample decoder, so we generally disable animation
	TWWWImage_Locate(in_image)->fLoops = -2;	/* no animation */
	TWWWImage_Unlocate(in_image);

		
	//Lock the structures so that we can write to the TWWWImage data area
	pixmap = TWWWImage_LockPixelMap(in_image, 0);

	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);

	state = wv_peer_image_getData(image,0, &bitmap, &bytes_per_line); /*GFX_IMAGE_GetData*/
	if (state ==SLIM_POLL_ERROR)
	{
		goto sleep_exit;
	}
	//Fill the TWWWImage data area
	if(isARGB4444)
	{
		d = (slim_short*)pixel;
		v = (slim_short*)bitmap;
	}
	else
	{
		d32 = (slim_int*)pixel;
		v32 = (slim_int*)bitmap;
	}

	if(pixmap->fRowBytes != bytes_per_line)
		pixmap->fRowBytes = bytes_per_line;
	aIsOpaque=slim_memory_alloc(sizeof(*aIsOpaque));
	wv_peer_image_isImageOpaque(image, 0, aIsOpaque);
	if(!(*aIsOpaque))
	{
#ifdef SLIM_CONFIG_SUPPORT_ALPHA
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
#endif
		pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
	}
	else
	{
#ifdef SLIM_CONFIG_SUPPORT_ALPHA
		pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
#endif
		pixmap->fPixelMapFlag |=SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
		pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_TRANSPARENT;
	}
	slim_memory_free(aIsOpaque);

	for(x=0; x<in_output_width; x++)
	{
		for(y=0; y<in_output_height; y++)
		{
			if(isARGB4444)
			{
				*d = *v;
				d++;
				v++;
			}
			else
			{
				*d32 = *v32;
				d32++;
				v32++;
			}
		}
	}

#ifdef STB_PATCHES_245
	{
		slim_int _x, _y;
		unsigned int red;
		unsigned int green;
		unsigned int blue;
		unsigned int alpha;
		for(_y=0; _y<in_output_height; _y++) {
			for(_x=0; _x<in_output_width; _x++) {
				/* Get pixel color in ARGB format */
				TColor  color = SLIM_PEEK_32_NE_AL(pixel);

				/* Get alpha, red, green and blue (which are in premultiplied format)
					and save them in 'normal' format
				*/
				alpha = SLIM_COLOR_PEEK_ALPHA(color);
				if(alpha) {
					red = SLIM_COLOR_PEEK_RED(color) * 255 / alpha;
					green = SLIM_COLOR_PEEK_GREEN(color) * 255 / alpha;
					blue = SLIM_COLOR_PEEK_BLUE(color) * 255 / alpha;

					/* Compose a new color */
					color = SLIM_COLOR_ARGB(alpha, red, green, blue);
				}
				/* save it back to pixel variable */
				SLIM_POKE_32_NE_AL(pixel, color);
				pixel += 4;
			}
		}
	}
#endif /* STB_PATCHES_245 */

	//Unlock the data area
	TWWWPixelMap_UnlockPixel(pixmap);
	//Set the decoded flag
	pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;

	//Set the variables so that all lines are decoded
	pixmap->fValidLines = in_output_height;
	pixmap->fDirtyLines = in_output_height;
			
	//Unlock the PixelMap
	TWWWImage_UnlockPixelMap(in_image, 0);

// fixing ticket 2008073010000013
//	GFX decoder interface is never returning SIGFRAMEBITS and onload is never triggered
	retVal = SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;
	
	/* free image */
error_exit:	
	wv_peer_image_destroy(image);
sleep_exit:
	slim_handle_unlock((slim_handle)self);
	return retVal;
}

slim_int 
GFXPNGDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect)
{
	return 0;
}

void 
GFXPNGDecoder_TidyFrame(	TImageDecoder self, 
						TWWWImage in_image,
						slim_int in_frame)
{
}



SLIM_API void
GFXPNGDecoder_Initialize(TGFXPNGDecoderClass *in_class)
{
	/* Register functions from above */
	in_class->fBase.fGetSizeProc = GFXPNGDecoder_GetSize;
	in_class->fBase.fNewProc = GFXPNGDecoder_New;
	in_class->fBase.fDeleteProc = GFXPNGDecoder_Delete;
	in_class->fBase.fProgressProc = GFXPNGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = GFXPNGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = GFXPNGDecoder_TidyFrame;
	in_class->fDecodePixmapType = SLIM_WWWIMAGE_SRC_ARGB32;
	wv_peer_image_init();
	
}

SLIM_API void
GFXPNGDecoder_Finalize(TGFXPNGDecoderClass *in_class)
{
	
		wv_peer_image_term();
}

#else /* !STB_PATCHES_108 */
#error 'you need to define STP_PATCHES_108 in order to compile slim_decoder_gfx_png.c file'
#endif /* STB_PATCHES_108 */
