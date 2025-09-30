/*
	slim_decoder_ext_png.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/libcodec.h>

#include <slim/wave/wvpeer.h>  /* is in merge/slim/slim/slim/wave */

#ifdef STB_EXT_IMAGE_DECODE
#include <slim/codec/extpng.h> 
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

/* EXTPNGDecoder structure */
struct TEXTPNGDecoder_ {
	iTImageDecoder fBase;
	slim_opaque dfb_image;
	slim_int fWholeLen;
	slim_int fCurrentLen;
	slim_int fConsumedLen;
	slim_int fPixmapType;
};
typedef struct TEXTPNGDecoder_ TEXTPNGDecoder;

/**
* \brief	creates a new image decoder for JPEG
* \param
* \return	TImageDecoder handle or slim_nil
*/
TImageDecoder
EXTPNGDecoder_New(void *in_class)
{
	slim_handle decoderHandle;
	TImageDecoder retVal;
	TEXTPNGDecoder *self;
	TGraphicsCaps out_caps;
	/* RECOVER GRAPHIC INFORMATION */
	waveGetGraphicsCapsPeer(WAVE_SCREEN_CONTEXT_PRIMARY, &out_caps);
	
	decoderHandle = slim_handle_alloc(sizeof(TEXTPNGDecoder));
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
EXTPNGDecoder_Delete(TImageDecoder in_decoder)
{
	TEXTPNGDecoder *self;
	
	self = slim_handle_lock((slim_handle)in_decoder);
	self->dfb_image=slim_nil;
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
EXTPNGDecoder_GetSize(void *in_buf, 
					slim_int in_cur_len,
					slim_int in_whole_len, 
					slim_int in_output_width, 
					slim_int in_output_height,
					slim_int *out_width, 
					slim_int *out_height)
{
	slim_byte *p;
	slim_int w, h;
	
#ifdef PLATFORM_CALCULATES_SIZE
	waveExtDecodeGetSizePeer (in_buf, in_cur_len, in_whole_len, out_width, out_height);
	
	if(*out_width>0 && *out_height>0)
		return SLIM_POLL_DONE;
		
#endif /*PLATFORM_CALCULATES_SIZE*/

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
EXTPNGDecoder_Progress(TImageDecoder self, 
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
	TEXTPNGDecoder *decoder;
	slim_int state = SLIM_POLL_ERROR;


	/* wait for decode until the whole image is received */
	/* actually we have no implementation for partly decoded images in ext decode*/
	if(in_whole_len==-1 || in_cur_len != in_whole_len)
	{	
		return SLIM_POLL_SLEEP;
	}
	decoder = slim_handle_lock((slim_handle)self);
	pixelMapType = decoder->fPixmapType;

	state = waveExtDecodeNewBufferPeer(in_buf, (slim_word)in_whole_len);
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

	//This is a PNG sample decoder, so we generally disable animation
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
#else /* STB_EXT_PIXMAP && defined STB_EXT_NEWDECODERPEER not defined */
	pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
	
	if (state == SLIM_POLL_ERROR)
	{
		slim_handle_unlock((slim_handle)self);
		return SLIM_POLL_ERROR;
	}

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
		return SLIM_POLL_ERROR;
	}

	//Unlock the data area
	TWWWPixelMap_UnlockPixel(pixmap);
#endif /* STB_EXT_PIXMAP && STB_EXT_NEWDECODERPEER*/
	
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
EXTPNGDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect)
{
	return 0;
}

void 
EXTPNGDecoder_TidyFrame(TImageDecoder self, TWWWImage in_image, slim_int in_frame)
{
}

SLIM_API void
EXTPNGDecoder_Initialize(TEXTPNGDecoderClass *in_class)
{
	/* Register functions from above */
	in_class->fBase.fGetSizeProc = EXTPNGDecoder_GetSize;
	in_class->fBase.fNewProc = EXTPNGDecoder_New;
	in_class->fBase.fDeleteProc = EXTPNGDecoder_Delete;
	in_class->fBase.fProgressProc = EXTPNGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = EXTPNGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = EXTPNGDecoder_TidyFrame;
	in_class->fDecodePixmapType = SLIM_WWWIMAGE_SRC_ARGB32;
	waveExtDecodeInitPeer();
}

SLIM_API void
EXTPNGDecoder_Finalize(TEXTPNGDecoderClass *in_class)
{
	waveExtDecodeTermPeer();
}

#else /* !STB_EXT_IMAGE_DECODE */
#error 'you need to define STB_EXT_IMAGE_DECODE in order to compile slim_decoder_dfb_png.c file'
#endif /* STB_EXT_IMAGE_DECODE */

