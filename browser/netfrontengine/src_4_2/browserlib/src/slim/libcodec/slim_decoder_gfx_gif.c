/* Simulation image decoder implementation */

#include <slim/libcodec.h>

#include <slim/wave/wvpeer.h>

#ifdef STB_PATCHES_108
#include <slim/codec/gfxgif.h> 
/*#include <peer/wv_peer_image.h>*/

/* GFXGIFDecoder structure */
struct TGFXGIFDecoder_ {
	iTImageDecoder fBase;
	slim_opaque gfx_image;
	slim_int fWholeLen;
	slim_int fCurrentLen;
	slim_int fConsumedLen;
	slim_int fPixmapType;
	slim_int fDefaultDelayTime;
};
typedef struct TGFXGIFDecoder_ TGFXGIFDecoder;


TImageDecoder
GFXGIFDecoder_New(void *in_class)
{
	slim_handle decoderHandle;
	TImageDecoder retVal;
	TGFXGIFDecoder *self;
	TGraphicsCaps out_caps;
	TScreenContext in_context=0;
	
	waveGetGraphicsCapsPeer(WAVE_SCREEN_CONTEXT_PRIMARY, &out_caps);
	
	decoderHandle = slim_handle_alloc(sizeof(TGFXGIFDecoder));
	if (decoderHandle == slim_nil)
	{
		retVal = slim_nil;
	}
	else
	{
		self = slim_handle_lock(decoderHandle);
		self->fBase.fClass = in_class;	
		self->gfx_image=slim_nil;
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
		self->fConsumedLen=0;
		self->fCurrentLen=0;
		self->fWholeLen=0;
		self->fDefaultDelayTime=100;
		slim_handle_unlock(decoderHandle);
		retVal = (TImageDecoder)decoderHandle;
	}
	return retVal;
}

void
GFXGIFDecoder_Delete(TImageDecoder in_decoder)
{
	TGFXGIFDecoder *self;
	self = slim_handle_lock((slim_handle)in_decoder);
	self->gfx_image=slim_nil;
	self->fConsumedLen=0;
	self->fCurrentLen=0;
	self->fWholeLen=0;	
	slim_handle_unlock((slim_handle)in_decoder);
	slim_handle_free((slim_handle)in_decoder);
	
}

slim_int 
GFXGIFDecoder_GetSize(void *in_buf, 
					slim_int in_cur_len,
					slim_int in_whole_len, 
					slim_int in_output_width, 
					slim_int in_output_height,
					slim_int *out_width, 
					slim_int *out_height)
{
	slim_byte *p;
	slim_int w, h;
	
	if (in_cur_len < 13){
		if (in_cur_len == in_whole_len)
			return SLIM_POLL_ERROR;
		return SLIM_POLL_CONTINUE;
	}
	p = in_buf;
    if (!slim_ss_streq_ss(p, 6, SLIM_SS("GIF87a")) && !slim_ss_streq_ss(p, 6, SLIM_SS("GIF89a")))
		return SLIM_POLL_ERROR;
	w = SLIM_PEEK_16_LE_UA(&p[6]);
	h = SLIM_PEEK_16_LE_UA(&p[8]);
	if (w == 0 || h == 0)
		return SLIM_POLL_ERROR;
	slim_decoder_calc_scale(&w, &h, in_output_width, in_output_height);
	if (w == 0 || h == 0)
		return SLIM_POLL_ERROR;
	*out_width = w;
	*out_height = h;
	return SLIM_POLL_DONE;


}

/*Special gif case: checks if there is an opaque frame somewhere before the actual frame
in that case return the opaque_frame_number which will be redrwan under the actual frame*/
slim_half
GFXGIF_Decoder_FindOpaqueFrame(slim_opaque in_image, slim_half in_actual_frame)
{
	slim_half opaque_frame_number;
	slim_bool *aIsOpaque;
	aIsOpaque=slim_memory_alloc(sizeof(*aIsOpaque));
	for(opaque_frame_number=in_actual_frame;opaque_frame_number>=1;opaque_frame_number--)
	{
		wv_peer_image_isImageOpaque(in_image, opaque_frame_number, aIsOpaque); /*GFX_IMAGE_IsImageOpaque */
		if(*aIsOpaque)
		{
			slim_memory_free(aIsOpaque);
			return opaque_frame_number;
		}
	}
	slim_memory_free(aIsOpaque);
	return 0;
}

slim_int 
GFXGIFDecoder_Progress(TImageDecoder in_decoder, 
					 TWWWImage in_image,
					 slim_byte *in_buf, 
					 slim_int in_cur_len, 
					 slim_int in_whole_len,
					 slim_int in_output_width, 
					 slim_int in_output_height)
{
	TGFXGIFDecoder *self;
	slim_int retVal;
	slim_int x, y, framewidth, frameheight, help;
 	slim_int *d32;
 	slim_int *v32;
 	slim_int *h32;
	slim_int *h32process;
	slim_short *d;
	slim_short *v;
	slim_short *h;
	slim_short *hprocess;
	slim_int* nbloops;
	slim_bool excep_rest = slim_false;
	slim_half *nbelements;
	slim_byte *pixel;
	TWWWPixelMap *pixmap;
	unsigned char* bitmap;
	slim_opaque image; /*GFX_IMAGE_Image*/
	slim_word bytes_per_line;

	slim_half fr;
	iTWWWImage *test;
	slim_short *fraX;
	slim_short *fraY; 
	slim_half *fraWidth;  
	slim_half *fraHeight; 
	slim_bool *aIsOpaque;
	slim_int pixelMapType;
	slim_int state;
	slim_bool isARGB4444=slim_false;
	TGFXGIFGraphicControlExtension gce;

	retVal = SLIM_POLL_ERROR;

	if(in_whole_len==-1 || in_cur_len != in_whole_len)
	{
		retVal =SLIM_POLL_SLEEP;
		goto no_memory;
	}
	
	fraX=slim_memory_alloc(sizeof(*fraX));
	if(!fraX)
		goto no_memory;
	fraY=slim_memory_alloc(sizeof(*fraY));
	if(!fraY)
		goto no_memory_fraY;
	fraWidth=slim_memory_alloc(sizeof(*fraWidth));
	if(!fraWidth)
		goto no_memory_fraWidth;
	fraHeight=slim_memory_alloc(sizeof(*fraHeight));
	if(!fraHeight)
		goto no_memory_fraHeight;
	nbloops=slim_memory_alloc(sizeof(*nbloops));
	if(!nbloops)
		goto no_memory_nbloops;
	nbelements=slim_memory_alloc(sizeof(*nbelements));
	if(!nbelements)
		goto no_memory_nbelements;
	aIsOpaque=slim_memory_alloc(sizeof(*aIsOpaque));
	if(!aIsOpaque)
		goto no_memory_aIsOpaque;

	self = slim_handle_lock((slim_handle)in_decoder);
	pixelMapType = 	self->fPixmapType;
#ifdef STB_PATCHES_125
	if(pixelMapType==SLIM_WWWIMAGE_SRC_ARGB4444)
#else
	if(pixelMapType==SLIM_WWWIMAGE_SRC_ARGB12)
#endif
		isARGB4444=slim_true;

	state = wv_peer_image_create( self->fPixmapType, slim_nil, 0, 0, slim_nil, &image); /*GFX_IMAGE_Create*/
	if (state ==SLIM_POLL_ERROR)
	{
		retVal=SLIM_POLL_ERROR;
		goto sleep_exit;
	}

 	state = wv_peer_image_add_data(image , in_buf, (slim_word)in_whole_len); /*GFX_IMAGE_AddData*/
	if (state ==SLIM_POLL_ERROR)
	{
		retVal=SLIM_POLL_ERROR;
		goto error_exit;
	}
	
	state = wv_peer_image_resume(image); /*GFX_IMAGE_Resume*/
	switch (state)
	{
		case SLIM_POLL_ERROR:
			retVal=SLIM_POLL_ERROR;
			goto error_exit;
		case SLIM_POLL_CONTINUE:
		case SLIM_POLL_SLEEP:
			break;
	}
	
	/* Append a frame to the TWWWImage where we can store the decoded data */
	if(TWWWImage_Locate(in_image)->fFrames==0)
#ifndef STB_PATCHES_116
	{	
		wv_peer_image_getImageCoordinates( image,  0, fraX, fraY, fraWidth, fraHeight);/*GFX_IMAGE_GetImageCoordinates*/
		/* *fraWidth, *fraHeight))*/

		if(in_output_width ==-1 && in_output_height==-1)
		{
			in_output_width=*fraWidth;
			in_output_height=*fraHeight;
		}
		if (slim_false == TWWWImage_AppendFirstFrame(in_image, pixelMapType, in_output_width, in_output_height ))
		{
			TWWWImage_Unlocate(in_image);
			retVal=SLIM_POLL_ERROR;
			goto error_exit;
		}	

		TWWWImage_Unlocate(in_image);
	}
#endif /* STB_PATCHES_116 */
#ifdef STB_PATCHES_116
	{              //Add From Here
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
                                                                wv_peer_image_destroy(image);
                                                                slim_handle_unlock((slim_handle)in_decoder);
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
#endif /* STB_PATCHES_116 */
	else
	{
		TWWWImage_Unlocate(in_image);
		retVal=SLIM_POLL_ERROR;
		goto error_exit;
	}

	state = wv_peer_image_getAnimationDescription(image, nbloops, nbelements); /*GFX_IMAGE_GetAnimationDescription*/
	if (state ==SLIM_POLL_ERROR)
	{
		retVal=SLIM_POLL_ERROR;
		goto error_exit;
	}

	for(fr=1; fr<*nbelements;fr++)
	{
		if (slim_false == TWWWImage_AppendFrame(in_image, pixelMapType, fr))
		{
			retVal=SLIM_POLL_ERROR;
			goto error_exit;
		}
	}


	test=TWWWImage_Locate(in_image);
	if(*nbloops<0)
		test->fLoops=-2;	/* no animation */
	else
		test->fLoops=(slim_int)*nbloops;	
	test->fFrames=(slim_int)*nbelements;
	test->fNextFrameExpire= slimGetTickCount();
	TWWWImage_Unlocate(in_image);

	/* Lock the structures so that we can write to the TWWWImage data area*/
		
	for(fr=0; fr<*nbelements; fr++)
	{
		pixmap = TWWWImage_LockPixelMap(in_image, fr);
		
		state = wv_peer_image_getData(image,fr, &bitmap, &bytes_per_line); /*GFX_IMAGE_GetData*/
		if (state ==SLIM_POLL_ERROR)
		{
			retVal=SLIM_POLL_ERROR;
			goto error_exit;
		}
		/* Fill the TWWWImage data area */
			
		wv_peer_image_getImageCoordinates( image,  fr, fraX, fraY, fraWidth, fraHeight);/*GFX_IMAGE_GetImageCoordinates*/
		wv_peer_image_getBackgroundColor(  image,  fr, &gce.fTransparentColorFlag, &gce.fTransparentColorIndex ); /*GFX_IMAGE_GetBackgroundColor*/
		gce.fDisposalMethod = wv_peer_image_getFrameDiposalMethod(image, fr);/*New function GFX_IMAGE_GetDisposalMethod*/

		/* == false if only 1 disp meth was not equal to 2 */
		if( gce.fDisposalMethod != 2)
			excep_rest = slim_true;

		frameheight=(slim_int)*fraHeight;
		help=(slim_int)*fraY;
		frameheight+=help;
		framewidth=(slim_int)*fraWidth;
		help=(slim_int)*fraX;
		framewidth+=help;

		gce.fDelayTime = wv_peer_image_getFrameDelayTime(image, fr);
		if(gce.fDelayTime==-2)
		{
			retVal=SLIM_POLL_ERROR;
			goto error_exit;
		}

		/*test if the delay time value is null */
		if(gce.fDelayTime==0)
		{
			gce.fDelayTime = self->fDefaultDelayTime;
		}
		pixmap->fDelayTime = gce.fDelayTime;

		wv_peer_image_isImageOpaque(image, fr, aIsOpaque); /*GFX_IMAGE_IsImageOpaque*/

		if(!(*aIsOpaque))	/* Set the pixema flags to the right values */
			pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
		else
			pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;

#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA
		pixmap->fPixelMapFlag|=SLIM_WWWPIXMAP_FLAG_CONTAINS_ALPHA;
#endif

		if(gce.fTransparentColorFlag)
			pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_TRANSPARENT;
		else
			pixmap->fPixelMapFlag &= ~SLIM_WWWPIXMAP_FLAG_TRANSPARENT;

		pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
		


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

		/* test the opacity of the frame */
		
		
		if(fr == 0)
		{
			/* Save only the frame 0 */
			if(isARGB4444)
			{
				h=(slim_short*)bitmap;
			}
			else
			{
				h32=(slim_int*)bitmap;
			}
			
		}

		/* Calculate the right number of bytes per lines of the pixelmap depends on pixelmap type */

		switch(pixelMapType)
		{
			case SLIM_WWWIMAGE_SRC_RGB32:
			case SLIM_WWWIMAGE_SRC_ARGB32:
				pixmap->fRowBytes = in_output_width*4;
				break;
			case SLIM_WWWIMAGE_SRC_ARGB16:

#ifdef STB_PATCHES_125
			case SLIM_WWWIMAGE_SRC_ARGB4444:
#else
			case SLIM_WWWIMAGE_SRC_ARGB12:
#endif

				pixmap->fRowBytes = in_output_width*2;
				break;
			case SLIM_WWWIMAGE_SRC_RGB8:
			case SLIM_WWWIMAGE_SRC_A1RGB8:
			case SLIM_WWWIMAGE_SRC_A8RGB8:
				pixmap->fRowBytes = in_output_width;
				break;
			default:
				SLIM_DP(("There is no other pixmap type\n"));
				break;
		}



		/* Debug Print of the disposal method, the background transparency and the opacity of each frame */
		/*SLIM_DP(("DISPOSAL METHOD %d \n", gce.fDisposalMethod));

		SLIM_DP(("TRANSPARENCY FLAG %x\n", gce.fTransparentColorFlag));

		SLIM_DP(("OPACITY %d\n", *aIsOpaque));

		SLIM_DP(("Background color %x\n",gce.fTransparentColorIndex	));	*/

		/* get the first address of h pointer */
		if(isARGB4444)
			hprocess = h;
		else
			h32process = h32;

		/* Put the right pixel value to the screen buffer */
		for(y=0; y<in_output_height; y++)
		{
			for(x=0; x<in_output_width; x++)
			{
				/* Test pixmap to draw the gif */
				if(isARGB4444)
				{
				/* Set the pixel frame to the right position in the gif */
					if( (x>=(slim_int)*fraX) && (x<framewidth)  &&	(y>=(slim_int)*fraY) && (y<frameheight))
    				{
						if(*aIsOpaque)
							*d = *v;
						else
						{
							/* test the alpha component */
							if(*v & 0xF000)
								*d = *v;
							else
							{
								/* test if restore background color */
								if( gce.fDisposalMethod == SLIM_IMAGE_DisposalMethodBackground)
								{
									/* if only 1 frame does not use restore background, restore previous frame as background */
									if (fr >0 && excep_rest)
										*d = *hprocess; 
									else
										*d = 0x0FFF;	/* Invisible pixel */
								}
								else
										*d = *hprocess; 
							}
						}
						v++;
					}
					else
					{
						/* test if restore background color */
						if( gce.fDisposalMethod == SLIM_IMAGE_DisposalMethodBackground)
						{
							/* if only 1 frame does not use restore background, restore previous frame as background */
							if (fr >0 && excep_rest)
								*d = *hprocess; 
							else
								*d = 0x0FFF;	/* Invisible pixel */
						}
						else
								*d = *hprocess; 
					}
					*hprocess = *d;
					hprocess++;
					d++;
				}
				else
				{
					if( (x>=(slim_int)*fraX) && (x<framewidth)  &&	(y>=(slim_int)*fraY) && (y<frameheight))
    				{
						if(*aIsOpaque)
							*d32 = *v32;
						else
						{
							/* test the alpha component */
							if(*v32 & 0xFF000000)
							{
								*d32 = *v32;
							}
							else
							{
								/* test if restore background color */
								if( gce.fDisposalMethod == SLIM_IMAGE_DisposalMethodBackground)
								{
									/* if only 1 frame does not use restore background, restore previous frame as background */
									if (fr >0 && excep_rest)
										*d32 = *h32process; 
									else
										*d32 = 0x00FFFFFF;	/* Invisible pixel */
								}
								else
										*d32 = *h32process; 
							}
						}
						v32++;		
					}	
					else
					{
						/* test if restore background color */
						if( gce.fDisposalMethod == SLIM_IMAGE_DisposalMethodBackground)
						{
							/* if only 1 frame does not use restore background, restore previous frame as background */
							if (fr >0 && excep_rest)
								*d32 = *h32process; 
							else
								*d32 = 0x00FFFFFF;	/* Invisible pixel */
						}
						else
							*d32 = *h32process;
					}
					*h32process = *d32;	/* Save the current screen buffer for drawing next frame */
					h32process++;
					d32++;
				}
			}
		}

		/* Unlock the data area */
		TWWWPixelMap_UnlockPixel(pixmap);

		
		
		/* Set the decoded flag */
		pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;

		/* Set the variables so that all lines are decoded */
		pixmap->fValidLines = in_output_height;
		pixmap->fDirtyLines = in_output_height;

		/* Unlock the PixelMap */
		TWWWImage_UnlockPixelMap(in_image, fr);
	}

/* fixing ticket 2008073010000013
	GFX decoder interface is never returning SIGFRAMEBITS and onload is never triggered*/
	retVal = SLIM_POLL_DONE | SLIM_DECODER_SIGFRAMEBITS;
	
	/* free image */
error_exit:
	wv_peer_image_destroy(image);

sleep_exit:
	slim_handle_unlock((slim_handle)in_decoder);
	slim_memory_free(aIsOpaque);
no_memory_aIsOpaque:
	slim_memory_free(nbelements);
no_memory_nbelements:
	slim_memory_free(nbloops);
no_memory_nbloops:
	slim_memory_free(fraHeight);
no_memory_fraHeight:
	slim_memory_free(fraWidth);
no_memory_fraWidth:
	slim_memory_free(fraY);
no_memory_fraY:
	slim_memory_free(fraX);
no_memory:	

	return retVal;
}



slim_int 
GFXGIFDecoder_SetClipRect(TImageDecoder self, TRect *in_clip_rect)
{
	return 0;
}

void 
GFXGIFDecoder_TidyFrame(	TImageDecoder self, 
						TWWWImage in_image,
						slim_int in_frame)
{
}



SLIM_API void
GFXGIFDecoder_Initialize(TGFXGIFDecoderClass *in_class)
{
	/* Register functions from above */
	in_class->fBase.fGetSizeProc = GFXGIFDecoder_GetSize;
	in_class->fBase.fNewProc = GFXGIFDecoder_New;
	in_class->fBase.fDeleteProc = GFXGIFDecoder_Delete;
	in_class->fBase.fProgressProc = GFXGIFDecoder_Progress;
	in_class->fBase.fSetClipRectProc = GFXGIFDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = GFXGIFDecoder_TidyFrame;
	wv_peer_image_init();
	
	
}

SLIM_API void
GFXGIFDecoder_Finalize(TGFXGIFDecoderClass *in_class)
{
	
		wv_peer_image_term();
}

#else /* !STB_PATCHES_108 */
#error 'you need to define STP_PATCHES_108 in order to compile slim_decoder_gfx_gif.c file'
#endif /* STB_PATCHES_108 */
