/* This module is under implementation */
/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    SkyLife TV Portal
*  Task/Module Name    :    daVinci3
*  File Name           :    decoder_bitmap.c
*  Author              :    
*  Originated          :    
*
*  Description         :    Support for NDS Core Bitmaps in daVinci3
*                           Plese note that this Bitmap is
*                           not a Microsoft Windows BMP image
*
******************************************************************************
*
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   balagurur  $$Date:   Mar 12 2007 20:25:48  $
*
******************************************************************************/


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>

#include "type.h"
#include "hditype.h"

#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciglob.h"
#include "davinciheap.h"
#include "davincidecoder.h"
#include "davinciconfig.h"




#define SCALE_2 2
/* ************************************************************************ */

static BOOLEAN recognize(void *data, int length);
static int32_t init(void *data, int length, int bytesPerPixel,
                    DECODER_PROC_GETPIXEL pfGetPixel,
                    DECODER_PROC_WRITELINE pfWriteLine,
                    ImageDecoder **pThis,
            		DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat);
static int32_t finalize(ImageDecoder *THIS);
static int32_t getSize(ImageDecoder *THIS, int *pwidth, int *pheight);
static int32_t decode(ImageDecoder *THIS, void *pdata);
static int32_t getImageType(void);

/* ************************************************************************ */

static
ImageDecoderClass _decoder_BM = { recognize, init, finalize, getSize, getImageType, decode  };

ImageDecoderClass *decoder_BM = &_decoder_BM;

/* ***************************************************************************

    We have global data for this decoder - this is safe since the calling
    library only ever has one instance of the decoder in use and is
    in a thread-locked-sync calling form.

    The decoder interface would allow us to have multiple thread safe
    sessions - and at that point we would have to make changes here.

*************************************************************************** */

static ImageDecoder   decoder;
static uint8_t      *scratch_heap       =   NULL;
static uint8_t      *orgScratchHeap     =   NULL;
static int32_t       scratch_remaining  =   0;



#define GET_ALPHA(argb,shift)  ((argb&0xFF000000)>>(24+8-shift))
#define GET_RED(argb,shift)    ((argb&0x00FF0000)>>(16+8-shift))
#define GET_GREEN(argb,shift)  ((argb&0x0000FF00)>>(8 +8-shift))
#define GET_BLUE(argb,shift)   ((argb&0x000000FF)>>  (8-shift))

#define WORD_ALIGNED 0x00000003


static STATUS Extract1BitCompressedLineFromData( USHORT length, const UBYTE **p_pix_data, UBYTE *p_pix)
{
   UBYTE *pix_data = (UBYTE *) *p_pix_data;
   USHORT pix_in = 0; 
   UBYTE  rl=0;
   USHORT current_length=0;
   UBYTE pix=0;

   while (current_length != length)
   {
      switch(pix_in)
      {
      case 0:
         rl = (*pix_data) >> 3;
         if((*pix_data) & 0x04)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_in = 2;
         break;
      case 2:
         rl = (*pix_data) & 0x03;
         pix_data++;
         rl = (rl<<3) | ((*pix_data)>>5);
         if((*pix_data) & 0x10)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_in = 4;
         break;
      case 4:
         rl = (*pix_data) & 0x0F;
         pix_data++;
         rl = (rl<<1) | ((*pix_data)>>7);
         if((*pix_data) & 0x40)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_in = 6;
         break;
      case 6:
         rl = ((*pix_data)>>1) & 0x1F;
         if((*pix_data) & 0x01)
         {
             pix = 1;
         }
         else
         {
             pix = 0;
         }
         pix_data++;
         pix_in = 0;
         break;
               
      default:
         break;
      }
      if(rl == 0) rl = 32;
      current_length += rl;
      while (rl--)
      {
         *p_pix = pix;
         p_pix++;
      }
   }

   /* Update the changed variables */
   if (pix_in)
   {
      pix_data++;
   }
   *p_pix_data = pix_data;

   return (OK);
}

      
static void
render_row(ULONG row, void *data,ULONG width,void *output16, COLOUR_DEPTH colour_depth)
{
    ULONG i;
    uint32_t *inputBuffer32 = (uint32_t *)data;
    uint16_t *outputBuffer16 = (uint16_t*)output16;
    uint32_t  pixel_format = 0;
    uint32_t argb = 0;
    uint16_t a = 0, r = 0, g = 0, b = 0;
    pixel_format = decoder.pfGetPixelFormat(decoder.private1.ptr) ;
	
    if (colour_depth == SIXTEEN_BIT_COLOURS && output16 == NULL)
    {
        return;
    }
    
    switch(decoder.pfGetPixelFormat(decoder.private1.ptr))
    {
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            if(output16 == NULL)
                break;
            outputBuffer16 = output16;
            for(i = 0; i < width; i++)
            {   
                argb = *inputBuffer32++;
                a = (uint16_t) GET_ALPHA(argb, 4);
                r = (uint16_t) GET_RED(argb, 4);
                g = (uint16_t) GET_GREEN(argb, 4);
                b = (uint16_t) GET_BLUE(argb, 4);
                *outputBuffer16++ = (a << 12) | (r << 8) | (g << 4) | b;

            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
            if(output16 == NULL)
                break;
            outputBuffer16 = output16;
            for(i=0; i< width; i++)
            {   
                argb = *inputBuffer32++;
                a = (uint16_t) GET_ALPHA(argb,4);
                r = (uint16_t) GET_RED(argb,4);
                g = (uint16_t) GET_GREEN(argb,4);
                b = (uint16_t) GET_BLUE(argb,4);
                *outputBuffer16++ = (a<<12) | (b<<8) | (g<<4) | r;

            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444             
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
            if(output16 == NULL) 
                break; 
            outputBuffer16 = output16; 
            for(i = 0; i < width; i++) 
            {    
                argb = *inputBuffer32++; 
                a = (uint16_t)GET_ALPHA(argb, 4); 
                r = (uint16_t)GET_RED(argb, 4); 
                g = (uint16_t)GET_GREEN(argb, 4); 
                b = (uint16_t)GET_BLUE(argb, 4); 
                *outputBuffer16++ = (r << 12) | (g << 8) | (b << 4) | a; 
            } 
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row); 
            break;   
#endif            
        case DAVINCI_PIXEL_FORMAT_RGB565_PACKED:
            if(output16 == NULL)
                break;
            outputBuffer16 = output16;
            for(i=0; i< width; i++)
            {   
                argb = *inputBuffer32++;
                r = (uint16_t) GET_RED(argb,5);
                g = (uint16_t) GET_GREEN(argb,6);
                b = (uint16_t) GET_BLUE(argb,5);
                *outputBuffer16++=  (r<<11) | (g<<5) | b;

            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;

        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
            if(output16 == NULL)
                break;
            outputBuffer16= output16;
            for(i=0; i< width; i++)
            {   
                argb = *inputBuffer32++;

#define TREAT_TRANSLUSCENT_AS_OPAQUE

#ifdef TREAT_TRANSLUSCENT_AS_OPAQUE
                a = ((argb>>24 ) > 0)? 1 : 0 ;   /* All transluscent pixels of the image is treated as opaque */
#else
                a = (uint16_t) GET_ALPHA(argb,1);
#endif 
                r = (uint16_t) GET_RED(argb,5);
                g = (uint16_t) GET_GREEN(argb,5);
                b = (uint16_t) GET_BLUE(argb,5);
                *outputBuffer16++=  a<<15 |(r<<10) | (g<<5) | b;


            }
            decoder.pfWriteLine(decoder.private1.ptr, output16, width, row);
            break;

        case DAVINCI_PIXEL_FORMAT_CLUT8:
            decoder.pfWriteLine(decoder.private1.ptr, data, width, row);
            break;
       
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
            decoder.pfWriteLine(decoder.private1.ptr, data, width, row);
            break;
          
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            for (i = 0; i < width; i++)
            {
                *inputBuffer32 = decoder.pfGetPixel(decoder.private1.ptr, *inputBuffer32);
                inputBuffer32++; 
            }
            decoder.pfWriteLine(decoder.private1.ptr, data, width, row);      
            break;
    }
}	

static
void* user_malloc_fn( ULONG size)
{
    void* rc = NULL;

    /* force size up such that all pointers are on anonymous
       object alignment boundaries (malloc behaviour) */

#if 1 /* on some systems 8-byte alignment is required */
    size = size + sizeof(void*) - 1;
    size = size & -sizeof(void*);
#else
    size = (size + 7) & ~7;
#endif

    if (scratch_remaining >= (LONG)size)
    {
        rc = scratch_heap;
        scratch_heap += size;
        scratch_remaining -= (LONG)size;
    }
    return rc;
}

/* ************************************************************************ */
/* recognize function will identify whether the given data is of BITMAP_IMAGE type */
static
BOOLEAN recognize(void *data, int length)
{
    BOOLEAN rc= FALSE;
    /*  If the image is , really, of type BITMAP_IMAGE_NDS_BITMAP_TYPE,
        the data pointer would be word aligned.
        PNG, gif & other standard images may not be word aligned as they are just bitstream files 
    */
#ifdef ENABLE_LP64_SUPPORT
    if( (((uintptr_t)data) & WORD_ALIGNED) == 0)
#else
    if( (((uint32_t)data) & WORD_ALIGNED) == 0)
#endif /* ENABLE_LP64_SUPPORT */
    {
        BITMAP_IMAGE *image = (BITMAP_IMAGE *)data;

        if( BITMAP_IMAGE_NDS_PREFIX_TYPE == image->prefix_type )
        {
            if(  BITMAP_IMAGE_CORE_BITMAP_TYPE == image->bitmap_type ||
                 BITMAP_IMAGE_NDS_BITMAP_TYPE == image->bitmap_type)
            {
                rc = TRUE;
            }
        } 
    }    
    return rc;
}


static
int32_t init(void *data, int length, int bytesPerPixel,
             DECODER_PROC_GETPIXEL pfGetPixel,
             DECODER_PROC_WRITELINE pfWriteLine,
             ImageDecoder **pThis,
             DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat)
{
    int32_t rc = ERR_DAVINCI_OK;
    
    lockImageDecoder(0);
    
    scratch_remaining = ( DAVINCI_HEAP_SCRATCH_RATIO * DAVINCI_HEAP_MAX ) / 100;
    scratch_heap = daVinciHEAP_allocate(scratch_remaining+8, DAVINCI_HEAP_USER_SCRATCH);
    orgScratchHeap = scratch_heap;
    
       /* Aligning memory to 8Bytes boundary */
    if((int)scratch_heap%8)
    {
        int32_t align_offset = (8-(int)scratch_heap%8);
        scratch_heap = (UBYTE *)scratch_heap + align_offset;
    }


    decoder.cls         =   decoder_BM;
    decoder.pfGetPixel  =   pfGetPixel;
    decoder.pfWriteLine =   pfWriteLine;
    decoder.source      =   data;
    decoder.sourceLength=   length;
    decoder.bytesPerPixel = bytesPerPixel;
	decoder.pfGetPixelFormat = pfGetPixelFormat;

	
    pThis[0] = &decoder;

    return rc;
}

static
int32_t finalize(ImageDecoder *THIS)
{
    if(NULL != orgScratchHeap)
    {
        daVinciHEAP_free(orgScratchHeap);
        orgScratchHeap = NULL;
    }    
    unLockImageDecoder();
    
    return ERR_DAVINCI_OK;
}

static
int32_t getSize(ImageDecoder *THIS, int *pwidth, int *pheight)
{
	
	int32_t rc = ERR_DAVINCI_OK;

	BITMAP_IMAGE *image = (BITMAP_IMAGE *)decoder.source;
	const BITMAP *bm = image->bm; /* Bala - BUILD */
    if(decoder.source == NULL)
    {
        rc = 1; /*STATUS_BITMAP_IMAGE_INPUT_BUFFER_NULL_POINTER; */
    }
    else if( pwidth == NULL || pheight == NULL)
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    if( rc == ERR_DAVINCI_OK)
    {
    	pwidth[0] = (int) bm->width;
        pheight[0] = (int)bm->height;
    }
	
    return rc;
}

static
int32_t decode(ImageDecoder *THIS, void *pdata)
{
	BYTE         *input_image_buffer;
    ULONG        input_buffer_length;
    COLOUR_DEPTH colour_depth;
    int32_t rc = ERR_DAVINCI_OK;

   
 
    BITMAP_IMAGE *im = decoder.source;
    const BITMAP *bm = im->bm; /* Bala - BUILD */
    uint8_t hscale=1,vscale=1;
    ImageDecoderData *imd = NULL;
    uint8_t flag_copy_non_transp = 0;
    /* CQ-245258 */
    uint8_t true_color_support = 0 ;
	/********* Initialization ****************/
	input_image_buffer      = (BYTE *)decoder.source;
	input_buffer_length     = (ULONG)decoder.sourceLength;
    decoder.private1.ptr    = pdata;
    imd = (ImageDecoderData *)pdata;
    if(imd->mode == WRITEIMAGELINEMODE_DECODER_DEFAULT)
    {
        imd->mode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
    }
    if( imd->mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP)
    {
        flag_copy_non_transp = 1;
    }
    /* CQ-245258 */
    if ( imd->mode == WRITEIMAGELINEMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP)
    {
        /* The current Platform supports TRUE color , hence "colour_map" table contains the Actual 
        color and we dont refer to system/Custom Pallet for color */
        true_color_support = TRUE ;
        imd->mode = WRITEIMAGELINEMODE_COPY ; 
    }
    if(im->scale == SF_2_2 || im->scale == SF_2_1)
    {
        hscale = SCALE_2;
    }    
    if(im->scale == SF_2_2 || im->scale == SF_1_2)
    {
        vscale = SCALE_2;
    }
	switch(decoder.bytesPerPixel)
	{
		case 1: 
            colour_depth = TWO_FIVE_SIX_COLOURS; 
            break;
		case 2: 
            colour_depth = SIXTEEN_BIT_COLOURS; 
            break;
		case 3: 
            colour_depth = TWENTYFOUR_BIT_COLOURS; 
            break;
		case 4: 
            colour_depth = THIRTYTWO_BIT_COLOURS; 
            break; 
		default:
            colour_depth = THIRTYTWO_BIT_COLOURS; 
            break;
	}

	/********* End of Initialization ****************/

    /* Check if input image buffer pointer is valid or not */
    if(input_image_buffer == NULL) {
        return ERR_DAVINCI_BADPARAM;
    }

    /* Check if output colour depth is within the valid range */    
    if(colour_depth < TWO_FIVE_SIX_COLOURS || \
        colour_depth > THIRTYTWO_BIT_COLOURS) {
        return ERR_DAVINCI_BADPARAM;    
    }


    /* Decode the bitmap & form the 32bit raw data for each line*/

    {
        uint32_t inner=0;
        const uint8_t  *bm_data = bm->data;
        const uint8_t *act_bm_data= NULL;
        uint8_t         *tbm_data= NULL, *bpp8data= NULL;
        uint8_t  local_index=0;
      
        uint32_t *scratch_row = NULL ; 
        uint32_t *scratch_row16=NULL;
        uint32_t  *row_out32 = NULL;
        uint8_t  *row_out8 = NULL;
        uint32_t row_num=0;
        uint8_t *salpha= NULL, *sred= NULL, *sgreen= NULL, *sblue= NULL; 

        /* Get the system palette components */
        daVinci2D_DriverHook_getSystemPalettePointers(&salpha, &sred, 
	                                                  &sgreen, &sblue);

	    if( bm->bits_per_pixel == BPP8) /* Not much to be done in case of BPP8 */
        {   
	        bm_data = bm->data;
        }
	    else       /* Prepare 8-bit bitmap data for rendering */
	    {
	        uint32_t pixelsPerByte;
	        uint8_t byteRead ;
	        uint32_t datalength ;
            uint32_t i, j;
#ifdef ENABLE_LP64_SUPPORT
            bpp8data = (uint8_t *)user_malloc_fn((uintptr_t)(bm->width * bm->height));
#else
	        bpp8data = (uint8_t *)user_malloc_fn(bm->width * bm->height);
#endif /*ENABLE_LP64_SUPPORT*/

            if (bpp8data != NULL)
            {
                tbm_data = bpp8data;
            }
            else
            {
                return ERR_DAVINCI_NOMEM; 
            }
	        /* Get the 8bit data from 1bpp, 2bpp or 4bpp  */
	        switch(bm->bits_per_pixel)
	        {

	        case BPP1:

	            if(bm->compression == BMP_CMPR_NONE) 
	            {
	                uint32_t width = bm->width;
                    uint32_t padding = 0;
    	            pixelsPerByte = 8; /* 8/1 */
                    bm_data = tbm_data;
                    padding = (width%pixelsPerByte);
                    if(padding)
                    {
                        padding = (pixelsPerByte-padding);
                    }
    	            act_bm_data = bm->data;
                    datalength = ((bm->width+padding)* bm->height)/pixelsPerByte;
    	            for(i=0; i<datalength; i++) /* For each byte */
    	            {
    	                byteRead = *act_bm_data++;
    	                for(j = 0; j< pixelsPerByte && width; j++, width--)
    	                {
    	                    *tbm_data++ = 0x01 & (byteRead>>(7-j));
    	                }
    	                if(width==0)
    	                {   
    	                        width = bm->width;
    	                }
    	            }
                    bm_data = bpp8data;
                }

    	        else if (bm->compression == BMP_CMPR_RL1)
    	        {
    	            uint32_t i32loop=0;
    	            pixelsPerByte = 8; /* 8/1 */
                    bm_data = bpp8data;  /* same as tmb_data */
                    
                    act_bm_data = bm->data;
                    for(i32loop = 0, tbm_data = bpp8data; i32loop< bm->height; i32loop++, tbm_data+=bm->width) /* For each scanline */
                    {
                        Extract1BitCompressedLineFromData((bm->width),&act_bm_data,tbm_data );
                        
                    }    
    	        }
                
	            break;

	        case BPP2:
	            {
                    uint32_t width = bm->width;
                    uint32_t padding = 0;
    	            pixelsPerByte = 4; /* BitsPerByte/BitsPerPixel */
                    padding = (width%pixelsPerByte);
                    if(padding)
                    {
                        padding = pixelsPerByte-padding;
                    }
    	            act_bm_data = bm->data;
    	            datalength = ((bm->width+padding)*bm->height)/pixelsPerByte;
    	            for(i=0; i<datalength ; i++) /* For each byte read */
    	            {
	                    byteRead = *act_bm_data++;
    	                for(j=0; j< pixelsPerByte && width; j++,width--)
    	                {
                            *tbm_data++ = 0x03 & (byteRead>>((3-j)*2));
                        } 
                        if(width==0)
    	                {   
                            width = bm->width;
    	                }

    	            }
                    bm_data = bpp8data;
    	            break;
    	        }
	        case BPP4:
	            {
    	            uint32_t width = bm->width;
                    uint32_t padding = 0;
    	            pixelsPerByte = 2; /* 8/4 */

                    padding = (width%pixelsPerByte);
                    if(padding)
                    {
                        padding = pixelsPerByte-padding;
                    }

                    act_bm_data = bm->data;
    	            datalength = ((bm->width+padding)*bm->height)/pixelsPerByte;
    	            for(i=0; i<datalength ; i++) /* For each byte read */
    	            {  
    	                j=0;
                        byteRead = *act_bm_data++;
    	                for(j=0; (j< pixelsPerByte) && width; j++,width--)
    	                {
                            *tbm_data++ = 0x0F & (byteRead>>(j==0?4:0));
                        }
                        if(width==0)
    	                {   
                            width = bm->width;
    	                }
    	            }
                    bm_data = bpp8data;
    	            break;
    	        default:
    	            break;
	            }
	        }
	    } /*if BPP1, BPP2 or BPP4 */

	    
        switch(colour_depth) /* Colour Depth supported by the Canvas */
        {
            case SIXTEEN_BIT_COLOURS:
                scratch_row16 = (uint32_t *)user_malloc_fn(bm->width*2*hscale);
                if(scratch_row16 == NULL)
                {
                    rc = ERR_DAVINCI_NOMEM;
                    break;
                }
                /* otherwise, do not break here*/
            case TWENTYFOUR_BIT_COLOURS:
            case THIRTYTWO_BIT_COLOURS:

                scratch_row = (uint32_t *)user_malloc_fn(bm->width*4*hscale);
                if(scratch_row == NULL)
                {
                    rc = ERR_DAVINCI_NOMEM;
                    break;
                }
                
                for (row_num = 0; row_num < bm->height; row_num ++)
                {
                    row_out32 = scratch_row;
                    for(inner=0 ; inner< bm->width; inner++)
                    {
                        static uint32_t argb=0;
                        /* CQ-245258 */
                        if (true_color_support)
                        {
                            argb = *(((uint32_t *)(im->colour_map))+(*bm_data++));
                        }
                        else 
                        {
                            
                            if ( im->colour_map == NULL)
                                local_index = *bm_data++;
                            else
                                local_index = *(((UBYTE *)(im->colour_map))+(*bm_data++));

                            if( flag_copy_non_transp)
                            {
                                /* 0xFF is treated as transparent in case of CORE, But DV3 treates 0x00 as transparent */
                                if( local_index == 0xFF )
                                    local_index = 0;
                            }            

                            argb =  (uint32_t)(salpha[local_index]<<24) | (sred[local_index]<<16) | (sgreen[local_index]<<8) | sblue[local_index] ; 
                        }
                        
                        *row_out32++ = argb;
                        if(hscale==SCALE_2)
                        {
                            *row_out32++ = argb;
                        }
                    }
                    
                    render_row(row_num*vscale, scratch_row, hscale*bm->width ,scratch_row16, colour_depth);
                    if(vscale==SCALE_2)
                    {
                    render_row(row_num*vscale+1, scratch_row, hscale*bm->width ,scratch_row16, colour_depth);
                    } 
                 }

                break;

            case TWO_FIVE_SIX_COLOURS:

                scratch_row = (uint32_t *)user_malloc_fn(bm->width*hscale);
                if (scratch_row == NULL)
                    return ERR_DAVINCI_NOMEM;
                for (row_num = 0; row_num < bm->height; row_num ++)
                {
                    row_out8 = (uint8_t *)scratch_row;
                    for(inner=0 ; inner< bm->width; inner++)
                    {
                        if ( im->colour_map == NULL)
                            local_index = *bm_data++;
                        else
                            local_index = *(((UBYTE *)(im->colour_map))+(*bm_data++));
                        if( flag_copy_non_transp)
                        {
                            /* 0xFF is treated as transparent in case of CORE, But DV3 treates 0x00 as transparent */
                            if( local_index == 0xFF )
                               local_index = 0;
                        }       

                        if(hscale ==SCALE_2)
                        {
                            *row_out8++ =local_index;
                        }    
                        *row_out8++ = local_index;
                    }
                    
                    render_row(row_num*vscale, scratch_row, hscale*bm->width,NULL, colour_depth);
                    if(vscale==SCALE_2)
                    {
                        render_row((row_num*vscale)+1, scratch_row, hscale*bm->width,NULL, colour_depth);
                    }    
 
                }

                break; /* End of  case TWO_FIVE_SIX_COLOURS: */
            default: 
                break;  
                
        } /* End of switch(colour_depth)      */

    }/* if( rc == DAVINCI_OK */
    
    /* return Success */
    return rc;
}

static int32_t getImageType(void)
{
   return IMAGE_TYPE_NDS_BITMAP;
}
/* ************************************************************************ */







