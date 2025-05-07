/*****************************************************************************
*  Copyright (c) 1996 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : TV Portal
*  Task/Module Name    : GFX
*  File Name           : jdinternals.c
*  Author              : Balaguru R
*  Originated          :
*  Description         : This file contains helper functions used for decoding
******************************************************************************/

#ifdef JPEGDECODE_USED

/* File Inclusions */
#include <stdio.h> 
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

#include "type.h"
#include "hditype.h"
#include "hdiosd.h"

#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"

#include "jdfileparser.h"
#include "jpeglib.h"
#include "jerror.h"
#include "jdinternals.h"

/* Structure for holding transparent palette entries */
static struct _COLOUR_QUANT
{
    UBYTE  trans[256];          /* Max entries for 8-bit palette is 256 */
    USHORT no_of_entries_trans; /* Number of entries transparent */
}colour_quant;

/* Function Definitions */
/*****************************************************************************
 * Function    : CreateJPEGDecoder
 * Description : Creates Structures used by the JPEG Decoder 
 * Parameters  : j_decompress_ptr  - Pointer to the Decompression structure
 * Returns     : None
 ****************************************************************************/
void CreateJPEGDecoder(j_decompress_ptr cinfo)
{
    jpeg_create_decompress(cinfo);
}


/*****************************************************************************
 * Function    : DeleteJPEGDecoder
 * Description : Deletes Structures used by the JPEG Decoder 
 * Parameters  : j_decompress_ptr  - Pointer to the Decompression structure
 * Returns     : None
 ****************************************************************************/
void DeleteJPEGDecoder(j_decompress_ptr cinfo)
{
    jpeg_destroy_decompress(cinfo);
}


/*****************************************************************************
 * Function    : InitColorPaletteEntries
 * Description : Initialize the Array for holding the transparent 
 *             : palette entries to zero
 * Parameters  : void
 * Returns     : None
 ****************************************************************************/
void InitColorPaletteEntries(void)
{
    USHORT ui32Loop;

    /* Initializing the Transparency Array */
    colour_quant.no_of_entries_trans = 0;
    for(ui32Loop = 0; ui32Loop < 256;ui32Loop++)
    {
        colour_quant.trans[ui32Loop] = 0;
    }

    /* In case of using either Internal/External palette, the First Palette
     * entry is always transparent.So ignoring the first palette for Colour 
     * Quantization
     */
    colour_quant.trans[colour_quant.no_of_entries_trans] = 0;
    colour_quant.no_of_entries_trans++;
}


/*****************************************************************************
 * Function    : SetColorPaletteTransparentEntries
 * Description : Update the Transparency Array with the transparent palette 
 *             : entry
 * Parameters  : i32Loop - palette entry that is transparent
 * Returns     : None
 ****************************************************************************/
void SetColorPaletteTransparentEntries(LONG i32Loop)
{
    colour_quant.trans[colour_quant.no_of_entries_trans] = (UBYTE)i32Loop;
    colour_quant.no_of_entries_trans++;
}


/*****************************************************************************
 * Function    : IsEntryInColorPaletteTransparent
 * Description : Check the input palette entry is present in the transparency 
 *             : array. If present, it is transparent;else opaque
 * Parameters  : palette_index - palette entry that is to be checked for 
 *             :                 transparency
 * Returns     : OK - If the palette entry is transparent
 *             : STATUS_JPEG_FAILURE - If the palette entry is not transparent
 ****************************************************************************/
STATUS IsEntryInColorPaletteTransparent(LONG palette_index)
{
    ULONG ui32Loop;

    for(ui32Loop = 0;ui32Loop < colour_quant.no_of_entries_trans;ui32Loop++)
    {
        if(palette_index == colour_quant.trans[ui32Loop])
            return OK;
    }
    return STATUS_JPEG_FAILURE;
}


/*****************************************************************************
 * Function    : CheckColorPaletteFullyTransparent
 * Description : Function for checking whether all the palette entries are 
 *             : transparent
 * Parameters  : None
 * Returns     : OK - If atleast one palette entry is non-transparent
 *             : STATUS_JPEG_INPUT_PALETTE_COLORS_TRANSPARENT - 
 *             :      If all the palette entries are transparent
 *****************************************************************************/
STATUS CheckColorPaletteFullyTransparent(void)
{
    if(colour_quant.no_of_entries_trans == 256)
    {
        return STATUS_JPEG_INPUT_PALETTE_COLORS_TRANSPARENT;
    }

    return OK;
}


/*****************************************************************************
 * Function   : ConvertJPEGRow24bitTo16bit
 * Description: Down-converts a row of JPEG image from 24bit to 16bit 
 * Parameters : cinfo - JPEG info structure
 *            : input_line_buffer - pointer to the input row of pixels of 24bits
 *            : output_line_buffer - pointer to the output row of 
 *            :     pixels of 16bits (Must be allocated by the caller,
 *            :     no of bytes should be width*2
 *            : temp_line_buffer - Temporary buffer to apply dithering. 
 *            :     (Size: width*3 )
 * Returns    : None
 *****************************************************************************/

void ConvertJPEGRow24bitTo16bit(
                               struct jpeg_decompress_struct const *cinfo, 
                               void const * input_line_buffer,
                               void *output_line_buffer, 
                               void *temp_line_buffer,
                               OSD_FORMATS osdformat
                              )
{
    UBYTE *ilbuf = NULL;
    USHORT *olbuf = NULL;
    UBYTE *tlbuf = NULL;
    USHORT  width = 0;
    USHORT  height = 0;
    USHORT  scanline = 0;
    USHORT  ilbytes=0, olwords=0;

    USHORT diff=0;
    UBYTE color=0;
    UBYTE   rightdelta  =0  ; 
    UBYTE   bottomdelta =0  ;
    UBYTE   bottomleftdelta =0  ;
    UBYTE   bottomrightdelta =0;
    UBYTE  *bright, *bl, *bot; 

    USHORT carry[3]={0,0,0};
    USHORT carrybottom[3]={0,0,0};
    USHORT curr_color[3]={0,0,0};
    USHORT curr_color_pixel=0;
    LONG x=0;
    UBYTE mask[3];
    USHORT amask =0;
    UBYTE shift[3],deltamax=0;
    UBYTE mask_complement[3] = {0, 0, 0};

    if (cinfo == NULL || input_line_buffer == NULL || output_line_buffer == NULL || temp_line_buffer == NULL)
        return;
    
    width = cinfo->image_width;
    height = cinfo->image_height;
    scanline = cinfo->output_scanline;
    ilbuf = (UBYTE *)input_line_buffer;
    olbuf = (USHORT *)output_line_buffer;
    tlbuf = (UBYTE *)temp_line_buffer;
    
    ilbytes= width*3;
    olwords = width;

	switch(osdformat)
    {
    	case RGB_565:
				amask = 0;mask[0] = 0xF8;mask[1] = 0xFC;mask[2] = 0xF8;
				mask_complement[0] = 0x07;mask_complement[1] = 0x03;mask_complement[2] = 0x07;
				shift[0] = 8;shift[1] = 3;shift[2] = 3;
				deltamax = 8;
				break;
		case ARGB_1555:
			    amask = 0x8000;mask[0] = 0xF8;mask[1] = 0xF8;mask[2] = 0xF8;
				mask_complement[0] = 0x07;mask_complement[1] = 0x07;mask_complement[2] = 0x07;
               shift[0] = 7;shift[1] = 2;shift[2] = 3;
				deltamax = 8;
				break;
		case ARGB_4444:
        case ABGR_4444:
			    amask = 0xF000;mask[0] = 0xF0;mask[1] = 0xF0;mask[2] = 0xF0;
				mask_complement[0] = 0x0F;mask_complement[1] = 0x0F;mask_complement[2] = 0x0F;
			    shift[0] = 4;shift[1] = 0;shift[2] = 4;
				deltamax = 16;
			    break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 			    
/*mask[0]=mask[1]=mask[2]=F0 as we need to pick highest Nibble of Red ,Green and blue for RGBA4444 format*/
/*(curr_color[0] & mask[0]) gives Red in Last but one nibble of short(2 bytes) as mask[0] is F0.
         So it should be right shifted by 8 bits to get it in first nibble place-ie RGBA.Same Logic for Green and blue*/
        case RGBA_4444:
            amask = 0x000F;mask[0] = 0xF0;mask[1] = 0xF0;mask[2] = 0xF0;
            mask_complement[0] = 0x0F;mask_complement[1] = 0x0F;mask_complement[2] = 0x0F;
            shift[0] = 8;shift[1] = 4;shift[2] = 0;
            deltamax = 16; 
            break;
#endif         
		default:
			break;
    }

    for(x=0;x<3;x++)
    {
        carry[x] = carrybottom[x] = 0;
    }
    tlbuf = (UBYTE *)temp_line_buffer;
    if(scanline==1 ) memset(temp_line_buffer,0,width*3);
    for(x=0; x<width; x++) /* for every byte */
    {
           
        /* TAKE CARE OF THE LAST COLUMN, FIRST COLUMN AND LAST LINE */
        for(color=0;color<3 ; ilbuf+=1,tlbuf+=1,color++)
        {

            bot =  tlbuf  ;   /* bottom pixel */
            bl = (tlbuf -3);  /* pixel that is left to the bottom pixel */
            bright = (tlbuf +3); /* pixel that is right to the bottom pixel */
            if(x==0 || x== (width-1) || (scanline-1)== (height-1) )
            {
                curr_color[color] = (UBYTE)*ilbuf;
                *bot = 0;
                continue;
            }
            /* COMPUTE THE COLOR FOR THE CURRENT PIXEL  */
            curr_color_pixel = (*ilbuf) +((USHORT) carry[color]) + 
                ((USHORT)carrybottom[color]); 

            /* CARRYS HAVE BEEN READ AND GET THEM READY FOR THE NEXT PIXEL */
            carry[color]= 0;
            carrybottom[color]=0;
            diff= 0;
						
            if(curr_color_pixel > 0xff)
            {
            	  /* Deltamax represents the error value contributed by neighbouring pixels */
                if (curr_color_pixel -0xff > deltamax)
	                diff = deltamax;
				  else
    	            diff = curr_color_pixel -0xff;
						
                curr_color_pixel = 0xff;
            }

            /* ASSIGN THE COLOR VALUE TO THE OUTPUT BUFFER */
            /* COMPUTE THE DIFF (DELTA) */						
			 curr_color[color] =mask[color] & ((UBYTE) curr_color_pixel);
			 diff = diff + (mask_complement[color] & curr_color_pixel) ;

            /* STORE THE BOTTOM RIGHT VALUE FOR THE NEXT PIXEL */
            carrybottom[color]=*bright;

            /* COMPUTE ALL THE DELTAS (ERRORS TO BE PROPAGATED) */
            /* affects right green value */
            rightdelta          = (UBYTE)(diff* 0.4375); 
            /* affects bottom green value */
            bottomdelta         = (UBYTE)(diff* 0.3125); 
            /* affects left to bottom green value */
            bottomleftdelta     = (UBYTE)(diff* 0.1875); 
            /* affects right to bottom green value */
            bottomrightdelta    = (UBYTE)(diff* 0.0625); 

            /* PROPAGATE THE ERROR (DIFF or DELTAS) */
            carry[color]=rightdelta; 
            *bot += *bot + bottomdelta;  
            *bright = bottomrightdelta; /* make sure that *br has been saved in carrybottom[] */
            *bl += *bl + bottomleftdelta;

        }
        if(osdformat == ABGR_4444)
        {
            *olbuf = ( amask | ((curr_color[0] & mask[0]) >> shift[0])  | \
            ((curr_color[1] & mask[1]) << shift[1]) | ((curr_color[2] & mask[2]) << shift[2]));
        }
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444 	
        /*(curr_color[0] & mask[0]) gives Red in Last but one nibble of short(2 bytes) as mask[0] is F0.
         So it should be right shifted by 8 bits to get it in first nibble place-ie RGBA.Same Logic for Green and blue*/
        else if (osdformat == RGBA_4444)
        {
            *olbuf = (amask | ((curr_color[0] & mask[0]) << shift[0]) | \
            ((curr_color[1] & mask[1]) << shift[1]) | ((curr_color[2] & mask[2]) << shift[2]));
        }
#endif        
        else
        {
            *olbuf = ( amask | ((curr_color[0] & mask[0]) << shift[0])  | \
            ((curr_color[1] & mask[1]) << shift[1]) | ((curr_color[2] & mask[2]) >> shift[2]));
        }

        olbuf++;

    }

}


/*****************************************************************************
 * Function    : my_error_exit
 * Description : Error Handling Function 
 *             : from the backup store
 * Parameters  : j_common_ptr - pointer to the common decoder structure 
 * Returns     : None
 *****************************************************************************/
void my_error_exit(j_common_ptr cinfo)
{
    /* cinfo->err really points to a my_error_mgr struct, so coerce pointer */
    my_error_ptr myerr = (my_error_ptr) cinfo->err;

    /* Display the Error Message. */
    (*cinfo->err->output_message) (cinfo);

    /* Return control to the setjmp point to free the structure/object 
     * used by the JPEG Decoder & return to the Application 
     */
    longjmp(myerr->setjmp_buffer, 1);
}


/*****************************************************************************
 * Function    : errcode_conversion_from_jpeg_to_application
 * Description : Function for converting the JPEG error codes to Application 
 *             : understandable error codes
 * Parameters  : msg_code - JPEG error code
 * Returns     : STATUS_JPEG_FAILURE - decoding unsuccessful
 *             : STATUS_JPEG_INPUT_IMAGE_INVALID 
 *             :              - in case of corrupted input image
 *             : STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT
 *             :              - unexpected end of file 
 *             : STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED 
 *             :              - if the image size is more than allowed
 *             : STATUS_JPEG_ARITHMETIC_DECODING_FEATURE_UNSUPPORTED
 *             :              - JPEG images encoded using arithmetic encoding 
 *             :                technique cant be decoded as the support for
 *             :                arithmetic decoding is not present
 *             : STATUS_JPEG_INSUFFICIENT_INTERNAL_MEMORY 
 *             :              - if the internal memory required for 
 *             :                decoding is not sufficient
 *             : STATUS_JPEG_FEATURE_UNSUPPORTED - feature unsupported
 *****************************************************************************/
STATUS errcode_conversion_from_jpeg_to_application(LONG msg_code)
{
    STATUS status = STATUS_JPEG_FAILURE;
    switch(msg_code)
    {
    /* Arithmetic Decoding feature not supported by the JPEG Decoder */
#ifndef JPEG_SHARED_LIB	/*Shared Library - The following case is not present in the JPEG version 9A*/
    case JERR_ARITH_NOTIMPL:
        status = STATUS_JPEG_ARITHMETIC_DECODING_FEATURE_UNSUPPORTED;
        break;
#endif	/*Shared Library*/
    /* Features not supported by the JPEG Decoder */
    case JERR_CCIR601_NOTIMPL:
    case JERR_CONVERSION_NOTIMPL: 
    case JERR_FRACT_SAMPLE_NOTIMPL:
    case JERR_NOTIMPL:
    case JERR_QUANT_FEW_COLORS:
    case JERR_QUANT_MANY_COLORS:
        status = STATUS_JPEG_FEATURE_UNSUPPORTED;
        break;

    /* Internal memory required for JPEG decoding not available */
    case JERR_OUT_OF_MEMORY:
        status = STATUS_JPEG_INSUFFICIENT_INTERNAL_MEMORY;
        break;

    /* Errors due to improper internal settings */
    case JERR_BAD_ALIGN_TYPE:
    case JERR_BAD_ALLOC_CHUNK:
    case JERR_BAD_BUFFER_MODE:
    case JERR_BAD_COMPONENT_ID:
    case JERR_BAD_DCT_COEF:
    case JERR_BAD_DCTSIZE:
    case JERR_BAD_LIB_VERSION:
    case JERR_BAD_POOL_ID:
    case JERR_BAD_STATE:
    case JERR_BAD_STRUCT_SIZE:
    case JERR_BAD_VIRTUAL_ACCESS:
    case JERR_BUFFER_SIZE:
    case JERR_CANT_SUSPEND:
    case JERR_MODE_CHANGE:
    case JERR_NOT_COMPILED:
    case JERR_NO_BACKING_STORE: /* Not supported */
    case JERR_QUANT_COMPONENTS:
    case JERR_TOO_LITTLE_DATA:
    case JERR_VIRTUAL_BUG:
    case JERR_WIDTH_OVERFLOW:
        status = STATUS_JPEG_UNABLE_TO_DECODE;
        break;

    /* Error occurs when input image contains meager/no 
     * data at all for feeding to JPEG Decoder 
     */
    case JERR_EMPTY_IMAGE:
    case JERR_INPUT_EMPTY:
    case JERR_NO_IMAGE:
        status = STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT;
        break;
        
    /* Error occurs due to invalid input image */
    case JERR_BAD_HUFF_TABLE:
    case JERR_BAD_J_COLORSPACE:
    case JERR_BAD_LENGTH:
    case JERR_BAD_MCU_SIZE:
    case JERR_BAD_PRECISION:
    case JERR_BAD_PROGRESSION:
    case JERR_BAD_PROG_SCRIPT:
    case JERR_BAD_SAMPLING:
    case JERR_BAD_SCAN_SCRIPT:
    case JERR_COMPONENT_COUNT:
    case JERR_DAC_INDEX:
    case JERR_DAC_VALUE:
    case JERR_DHT_INDEX:
    case JERR_DQT_INDEX:
    case JERR_EOI_EXPECTED:
    case JERR_NO_HUFF_TABLE:
    case JERR_NO_QUANT_TABLE:
    case JERR_NO_SOI:
    case JERR_SOF_DUPLICATE:
    case JERR_SOF_NO_SOS:
    case JERR_SOF_UNSUPPORTED:
    case JERR_SOI_DUPLICATE:
#ifndef JPEG_SHARED_LIB        
    case JERR_SOS_NO_SOF:   
#endif	/*Shared Library*/
    case JERR_UNKNOWN_MARKER:
        status = STATUS_JPEG_INPUT_IMAGE_INVALID;
        break;

    /* Error occurs due to invalid input image size being 
     larger than supported by JPEG standard - 
     max size supported is 64K(width) x 64K(height) pixels*/
    case JERR_IMAGE_TOO_BIG:
        status = STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED;
        break;

    /* Insufficient Output image memory */
    case STATUS_JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY:
        status = STATUS_JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY;
        break;

    /* Input palette colours transparent */
    case STATUS_JPEG_INPUT_PALETTE_COLORS_TRANSPARENT:
        status = STATUS_JPEG_INPUT_PALETTE_COLORS_TRANSPARENT;
        break;
    }
    return status;
}

#endif

