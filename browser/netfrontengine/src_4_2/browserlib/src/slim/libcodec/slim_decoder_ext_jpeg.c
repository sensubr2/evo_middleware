/*
	slim_decoder_ext_jpeg.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libcodec.h>

#include <slim/wave/wvpeer.h>  /* is in merge/slim/slim/slim/wave */

#ifdef STB_EXT_IMAGE_DECODE
#include <slim/codec/extjpeg.h> 
/*#include <peer/wv_peer_image.h>*/

/* EXTJPEGDecoder structure */
struct TEXTJPEGDecoder_ {
	iTImageDecoder fBase;
	slim_opaque dfb_image;
	slim_int fWholeLen;
	slim_int fCurrentLen;
	slim_int fConsumedLen;
	slim_int fPixmapType;
};
typedef struct TEXTJPEGDecoder_ TEXTJPEGDecoder;

/**
* \brief	creates a new image decoder for JPEG
* \param
* \return	TImageDecoder handle or slim_nil
*/
TImageDecoder
EXTJPEGDecoder_New(void *in_class)
{
	slim_handle decoderHandle;
	TImageDecoder retVal;
	TEXTJPEGDecoder *self;
	TGraphicsCaps out_caps;
	/* RECOVER GRAPHIC INFORMATION */
	waveGetGraphicsCapsPeer(WAVE_SCREEN_CONTEXT_PRIMARY, &out_caps);
	decoderHandle = slim_handle_alloc(sizeof(TEXTJPEGDecoder));
	if (decoderHandle == slim_nil)
	{
		retVal = slim_nil;
	}
	else
	{
		self = slim_handle_lock(decoderHandle);
		self->fBase.fClass = in_class;
		self->dfb_image=slim_nil;
		self->fConsumedLen=0;
		self->fCurrentLen=0;
		self->fWholeLen=0;
		/* PIXELMAP CHOICE */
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

/**
* \brief	deleting the Image decoder
* \param	in_decoder	the decoder to be deleted
* \return	void
*/
void
EXTJPEGDecoder_Delete(TImageDecoder in_decoder)
{
	TEXTJPEGDecoder *self;
	
	self = slim_handle_lock((slim_handle)in_decoder);
	self->dfb_image=slim_nil;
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

/**
* \brief	GetSize of the JPEG decoder
* \return	decoder size
*/
slim_int 
EXTJPEGDecoder_GetSize(void *in_buf, 
					slim_int in_cur_len,
					slim_int in_whole_len, 
					slim_int in_output_width, 
					slim_int in_output_height,
					slim_int *out_width, 
					slim_int *out_height)
{
	slim_int poll, denom;

#ifdef PLATFORM_CALCULATES_SIZE
	waveExtDecodeGetSizePeer (in_buf, in_cur_len, in_whole_len, out_width, out_height);
	
	if(*out_width>0 && *out_height>0)
		return SLIM_POLL_DONE;
		
#endif /*PLATFORM_CALCULATES_SIZE*/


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

/**
 * \brief	
 * \param	in_image :     NF image type, frames are appended to it
 * 		in_buf :       undecoded image
 * 		in_cur_len :   buffer length
 * 		in_whole_len : also buffer len ???
 * 		in_output_width  : the size of the picture
 * 		in_output_height : the heighth of the picture
 * \return	status code
 */
slim_int 
EXTJPEGDecoder_Progress(TImageDecoder self, 
					 TWWWImage in_image,
					 slim_byte *in_buf, 
					 slim_int in_cur_len, 
					 slim_int in_whole_len,
					 slim_int in_output_width, 
					 slim_int in_output_height)
{
	slim_int retVal = SLIM_POLL_ERROR;
	slim_byte *pixel;
	TWWWPixelMap *pixmap;
	slim_int pixelMapType;
	slim_int pixmapLinePitch;
	TEXTJPEGDecoder *decoder;
	slim_int state = SLIM_POLL_ERROR;

	
	/* wait for decode until the whole image is received */
	if(in_whole_len==-1 || in_cur_len != in_whole_len)
	{
		return SLIM_POLL_SLEEP;
	}
	decoder = slim_handle_lock((slim_handle)self);
	pixelMapType = decoder->fPixmapType;

	state = waveExtDecodeNewBufferPeer(in_buf, (slim_word) in_whole_len);
	if (state != SLIM_E_OK){
		slim_handle_unlock((slim_handle)self);
		return state;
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

	//This is a JPEG sample decoder, so we generally disable animation
 	TWWWImage_Locate(in_image)->fLoops = -2;	/* no animation */
 	TWWWImage_Unlocate(in_image);

	//Lock the structures so that we can write to the TWWWImage data area
	pixmap = TWWWImage_LockPixelMap(in_image, 0);

#if defined STB_EXT_PIXMAP && defined STB_EXT_NEWDECODERPEER	
	state = waveExtDecodeGetPixelsPeer(pixmap);
	if (state == SLIM_POLL_ERROR)
	{
		slim_handle_unlock((slim_handle)self);
		waveExtDecodeFreeBufferPeer();
		return SLIM_POLL_ERROR;
	}
#else /* STB_EXT_PIXMAP && STB_EXT_NEWDECODERPEER not defined */
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
	
	{ /* set the linepitch of the image/buffer */
	  TGraphicsCaps out_caps;
	  waveGetGraphicsCapsPeer(WAVE_SCREEN_CONTEXT_PRIMARY, &out_caps);
	  pixmapLinePitch = (((in_output_width*out_caps.fBytesPerPixel)+SLIM_WWWPIXMAP_SCANLINEALIGN-1)/SLIM_WWWPIXMAP_SCANLINEALIGN)*SLIM_WWWPIXMAP_SCANLINEALIGN;
	}
	//Fill the TWWWImage data area
	state = waveExtDecodeGetPixelsPeer(&pixel, pixelMapType, pixmapLinePitch);
	if (state == SLIM_POLL_ERROR)
	{
		slim_handle_unlock((slim_handle)self);
		waveExtDecodeFreeBufferPeer();
		return SLIM_POLL_ERROR;
	}

	//Unlock the data area
	TWWWPixelMap_UnlockPixel(pixmap);
#endif /* STB_EXT_PIXMAP && STB_EXT_NEWDECODERPEER */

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

	/* decoder interface is never returning SIGFRAMEBITS and onload is never triggered */
	retVal = SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;

exit:	
	slim_handle_unlock((slim_handle)self);

	waveExtDecodeFreeBufferPeer();
	return retVal;
}

slim_int 
EXTJPEGDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect)
{
	return 0;
}

void 
EXTJPEGDecoder_TidyFrame(TImageDecoder self, TWWWImage in_image, slim_int in_frame)
{
}

/**
* \brief	Initializes the decoder & registers the functions
* \param	in_class : the decoder
*/
SLIM_API void
EXTJPEGDecoder_Initialize(TEXTJPEGDecoderClass *in_class)
{
	/* Register functions from above */
	in_class->fBase.fGetSizeProc = EXTJPEGDecoder_GetSize;
	in_class->fBase.fNewProc = EXTJPEGDecoder_New;
	in_class->fBase.fDeleteProc = EXTJPEGDecoder_Delete;
	in_class->fBase.fProgressProc = EXTJPEGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = EXTJPEGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = EXTJPEGDecoder_TidyFrame;
	waveExtDecodeInitPeer();	
}

/**
* \brief	Finalizes the decoder
* \param	in_class : the decoder
*/
SLIM_API void
EXTJPEGDecoder_Finalize(TEXTJPEGDecoderClass *in_class)
{
	waveExtDecodeTermPeer();
}

#else /* !STB_EXT_IMAGE_DECODE */
#error 'you need to define STB_EXT_IMAGE_DECODE in order to compile slim_decoder_dfb_jpeg.c file'
#endif /* STB_EXT_IMAGE_DECODE */

