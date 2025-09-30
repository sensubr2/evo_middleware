/* Simulation image decoder implementation */

#include <slim/libcodec.h>
#include <slim/wave/wvpeer.h>



#ifdef STB_PATCHES_108
#include <slim/codec/gfxjpeg.h> 
/*#include <peer/wv_peer_image.h>*/

/* GFXJPEGDecoder structure */
struct TGFXJPEGDecoder_ {
	iTImageDecoder fBase;
	slim_opaque gfx_image;
	slim_int fWholeLen;
	slim_int fCurrentLen;
	slim_int fConsumedLen;
	slim_int fPixmapType;
};
typedef struct TGFXJPEGDecoder_ TGFXJPEGDecoder;

TImageDecoder
GFXJPEGDecoder_New(void *in_class)
{
	slim_handle decoderHandle;
	TImageDecoder retVal;
	TGFXJPEGDecoder *self;
	TGraphicsCaps out_caps;
	// RECOVER GRAPHIC INFORMATION
	waveGetGraphicsCapsPeer(WAVE_SCREEN_CONTEXT_PRIMARY, &out_caps);
	//
	
	decoderHandle = slim_handle_alloc(sizeof(TGFXJPEGDecoder));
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
		// PIXELMAP CHOICE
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
GFXJPEGDecoder_Delete(TImageDecoder in_decoder)
{
	TGFXJPEGDecoder *self;
	
	self = slim_handle_lock((slim_handle)in_decoder);
	self->gfx_image=slim_nil;
	self->fConsumedLen=0;
	self->fCurrentLen=0;
	self->fWholeLen=0;
	slim_handle_unlock((slim_handle)in_decoder);
	slim_handle_free((slim_handle)in_decoder);
}

static slim_int
slim_jpeg_get_screen_size(slim_byte *in_data, slim_int in_cur_len, slim_int *out_width, slim_int *out_height)
{
	slim_int skip_len, marker, pos = 0;

	*out_width = *out_height = 0;

	if (in_cur_len < 2)
		return SLIM_POLL_CONTINUE;
	if (in_data[0] != 0xFF || in_data[1] != 0xD8)
		return SLIM_POLL_ERROR;

	for (;;) {
		while (pos < in_cur_len && in_data[pos] != 0xFF)
			pos++;
		while (pos < in_cur_len && in_data[pos] == 0xFF)
			pos++;
		if (pos >= in_cur_len)
			return SLIM_POLL_CONTINUE;

		marker = in_data[pos++];
		if ((marker >= 0xD0 && marker <= 0xD9) || marker == 0x01) {
			/* parameterless marker */
			/*
				0x01: TEM (Temporary arithmetic coding)
				0xD0 - 0xD7: RST0 - RST8 (Restart interval termination)
				0xD8: SOI (Start of image)
				0xD9: EOI (End of image segment)
			*/
			if (marker == 0xD9) {
				/* no size information after EOI marker */
				break;
			}
		} else {
			if (marker == 0xDA) {
				/* 0xDA: SOS (Start of scan segment) */
				/* we assume there is no size information after SOS marker */
				break;
			}

			if (pos + 2 > in_cur_len)
				return SLIM_POLL_CONTINUE;
			skip_len = (in_data[pos] << 8) + in_data[pos+1];
			/* note: skip_len contain length itself (2bytes) */
			if (pos + skip_len > in_cur_len)
				return SLIM_POLL_CONTINUE;

			/* note: DNL marker may re-define width */
			/* note: SOF marker must precede DNL marker */
			switch (marker) {
			case 0xC0:	/* 0xC0: SOF0 (Start of frame type 0; Baseline, Huffman) */
			case 0xC1:	/* 0xC1: SOF1 (Start of frame type 1; Extended sequential, Huffman) */
			case 0xC2:	/* 0xC2: SOF2 (Start of frame type 2; Progressive, Huffman) */
			case 0xC9:	/* 0xC9: SOF9 (Start of frame type 9; Extended sequential, Arithmetic) */
			case 0xCA:	/* 0xCA: SOF10 (Start of frame type 10; Progressive, Arithmetic) */
				/*
					2 -- SOF parameter length (MSBF unsigned short)
					1 -- SOF data precision
					2 -- SOF number of lines (MSBF unsigned short)
					2 -- SOF line length (MSBF unsigned short)
					1 -- SOF number of components 
					...
				*/
				if (skip_len < 8)
					return SLIM_POLL_ERROR;	/* invalid SOF marker */
				*out_height = (in_data[pos+3] << 8) + in_data[pos+4];
				*out_width = (in_data[pos+5] << 8) + in_data[pos+6];	
				break;
			case 0xDC:	/* 0xDC: DNL (Define number of lines) */
				/*
					2 -- DNL parameter length (MSBF unsigned short)
					2 -- DNL line length (MSBF unsigned short)
				*/
				if (skip_len < 4)
					return SLIM_POLL_ERROR;	/* invalid DNL marker */
				*out_width = (in_data[pos+2] << 8) + in_data[pos+3];
				break;
			default:
				break;
			}
			pos += skip_len;
		}
	}

	if (*out_width <= 0 || *out_height <= 0)
		return SLIM_POLL_ERROR;	/* invalid data */
	return SLIM_POLL_DONE;
}

static slim_int
slim_jpeg_calc_denom(slim_int in_output_width, slim_int in_output_height, slim_int in_org_width, slim_int in_org_height)
{
	if (in_output_width < 0 && in_output_height < 0)
		return 1;
	if (in_output_width * 8 <= in_org_width + 7 && in_output_height * 8 <= in_org_height + 7)
		return 8;
	if (in_output_width * 4 <= in_org_width + 3 && in_output_height * 4 <= in_org_height + 3)
		return 4;
	if (in_output_width * 2 <= in_org_width + 1 && in_output_height * 2 <= in_org_height + 1)
		return 2;
	return 1;
}

slim_int 
GFXJPEGDecoder_GetSize(void *in_buf, 
					slim_int in_cur_len,
					slim_int in_whole_len, 
					slim_int in_output_width, 
					slim_int in_output_height,
					slim_int *out_width, 
					slim_int *out_height)
{
	slim_int poll, denom;

	poll = slim_jpeg_get_screen_size((slim_byte*)in_buf, in_cur_len, out_width, out_height);
	if (poll == SLIM_POLL_CONTINUE && in_whole_len >= 0 && in_cur_len == in_whole_len)
		poll = SLIM_POLL_ERROR;
	if (poll != SLIM_POLL_DONE)
		return poll;
	
	denom = slim_jpeg_calc_denom(in_output_width, in_output_height, *out_width, *out_height);
	if (denom != 1) {
		*out_width = (*out_width + denom - 1) / denom;
		*out_height = (*out_height + denom - 1) / denom;
	}
	return SLIM_POLL_DONE;


}

slim_int 
GFXJPEGDecoder_Progress(TImageDecoder self, 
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
	slim_opaque image;
	slim_word bytes_per_line;
	slim_int pixelMapType;
	slim_int state;
	TGFXJPEGDecoder *decoder;
	
	if(in_whole_len==-1 || in_cur_len != in_whole_len)
	{
		return SLIM_POLL_SLEEP;
	}
	decoder = slim_handle_lock((slim_handle)self);
	// decoder->fPixmapType=((TGFXJPEGDecoderClass *)decoder->fBase.fClass)->fDecodePixmapType;
	
	pixelMapType = decoder->fPixmapType;	
		
	state = wv_peer_image_create( decoder->fPixmapType, slim_nil, 0, 0, slim_nil, &image); /*GFX_IMAGE_Create*/
	if (state ==SLIM_POLL_ERROR)
	{
			//GFX_IMAGE_Term();
			slim_handle_unlock((slim_handle)self);
			return SLIM_POLL_ERROR;
	}
	state = wv_peer_image_add_data(image , in_buf, (slim_word)in_whole_len); /*GFX_IMAGE_AddData*/
	if (state ==SLIM_POLL_ERROR)
	{
		goto exit;
	}
	state = wv_peer_image_resume(image); /*GFX_IMAGE_Resume*/
	switch (state)
	{
		case SLIM_POLL_ERROR:
				goto exit;
		case SLIM_POLL_CONTINUE:
		case SLIM_POLL_SLEEP:
				break;
	}

		//Append a frame to the TWWWImage where we can store the decoded data
	if(TWWWImage_Locate(in_image)->fFrames==0)
	{
		if (slim_false == TWWWImage_AppendFirstFrame(in_image, pixelMapType, in_output_width, in_output_height))
 		{
			TWWWImage_Unlocate(in_image);
			goto exit;
 		}
		TWWWImage_Unlocate(in_image);
	}
	else
	{
		TWWWImage_Unlocate(in_image);
		goto exit;
	}

	//This is a JPeg sample decoder, so we generally disable animation
 	TWWWImage_Locate(in_image)->fLoops = -2;	/* no animation */
 	TWWWImage_Unlocate(in_image);

		
	//Lock the structures so that we can write to the TWWWImage data area
	pixmap = TWWWImage_LockPixelMap(in_image, 0);

	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
		
	state=	wv_peer_image_getData(image,0, &bitmap, &bytes_per_line); /*GFX_IMAGE_GetData*/
	if (state ==SLIM_POLL_ERROR)
	{
		slim_handle_unlock((slim_handle)self);
		return SLIM_POLL_ERROR;
	}

	if(pixmap->fRowBytes != bytes_per_line)
		pixmap->fRowBytes = bytes_per_line;
	//Fill the TWWWImage data area

#ifdef STB_PATCHES_125
	if(pixelMapType==SLIM_WWWIMAGE_SRC_ARGB4444)
#else
	if(pixelMapType==SLIM_WWWIMAGE_SRC_ARGB12)
#endif
	{
		d = (slim_short*)pixel;
		v = (slim_short*)bitmap;
	}
	else
	{
		d32 = (slim_int*)pixel;
		v32 = (slim_int*)bitmap;
	}

	for(x=0; x<in_output_width; x++)
 	{
		for(y=0; y<in_output_height; y++)
 		{
#ifdef STB_PATCHES_125
			if(pixelMapType==SLIM_WWWIMAGE_SRC_ARGB4444)
#else
			if(pixelMapType==SLIM_WWWIMAGE_SRC_ARGB12)
#endif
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

	//Unlock the data area
	TWWWPixelMap_UnlockPixel(pixmap);

	//Set the decoded flag
	pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;

#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
	pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_TRANSPARENT;
	pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
#endif
		//Set the variables so that all lines are decoded
	pixmap->fValidLines = in_output_height;
	pixmap->fDirtyLines = in_output_height;
			
	//Unlock the PixelMap
	TWWWImage_UnlockPixelMap(in_image, 0);

		
// fixing ticket 2008073010000013
//	GFX decoder interface is never returning SIGFRAMEBITS and onload is never triggered
	retVal = SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;
//	retVal = SLIM_POLL_DONE;
exit:	
	slim_handle_unlock((slim_handle)self);
	/* free image */
	wv_peer_image_destroy(image);
	return retVal;
}

slim_int 
GFXJPEGDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect)
{
	return 0;
}

void 
GFXJPEGDecoder_TidyFrame(	TImageDecoder self, 
						TWWWImage in_image,
						slim_int in_frame)
{
}



SLIM_API void
GFXJPEGDecoder_Initialize(TGFXJPEGDecoderClass *in_class)
{
	/* Register functions from above */
	in_class->fBase.fGetSizeProc = GFXJPEGDecoder_GetSize;
	in_class->fBase.fNewProc = GFXJPEGDecoder_New;
	in_class->fBase.fDeleteProc = GFXJPEGDecoder_Delete;
	in_class->fBase.fProgressProc = GFXJPEGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = GFXJPEGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = GFXJPEGDecoder_TidyFrame;
	wv_peer_image_init();
	
}

SLIM_API void
GFXJPEGDecoder_Finalize(TGFXJPEGDecoderClass *in_class)
{
	
		wv_peer_image_term();
}

#else /* !STB_PATCHES_108 */
#error 'you need to define STB_PATCHES_108 in order to compile slim_decoder_gfx_jpeg.c file'
#endif /* STB_PATCHES_108 */

