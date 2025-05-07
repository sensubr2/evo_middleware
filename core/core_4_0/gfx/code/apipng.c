/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : GFX
*  File Name           : apipng.c
*  Author              : Steve Taylor
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   Karthickr  $$Date:   Apr 17 2007 12:30:38  $
*
******************************************************************************/

/* Turn this on to see an interlaced image drawn using the 'sparkle' effect. Otherwise the 'block'
   effect is used, but this draws more pixels and is therefore typically slower on a STB */
#undef PNG_RENDER_SPARKLE

/* Turn this on to display the lines of interlaced PNG images as per the interlacing scheme. This will
   reduce the number of pixels displayed but will have a slight computational overhead (mod). The
   display with this turned off looks much nicer. */
#undef PNG_RENDER_LINES

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiosd.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "scrnman.h"
#include "coretask.h"
#include "coregui.h"

/* Intramodule includes */
#include "gfx.h"
#include "gfxevent.h"
#ifdef PNGDECODE_USED
#include "png.h"
#endif /* PNGDECODE_USED   */


#ifdef PNGDECODE_USED

OSDRGBCOLOUR rgb_palette[256]; /* ??? semaphore protection needed */
/*
 * Removed setjmp.h inclusion. png.h includes pngconf.h.
 * In pngconf.h there is a error derivative stating not to include setjmp before pngconf.h
 * and setjmp.h is included with in pngconf.h So no need for including it here.
 */
/*#include <setjmp.h>  used by PNG libraries */

static void DisplayMessage(UBYTE *message);
static void RemapColours(UBYTE *lb, USHORT num_osd_cols, USHORT x_offset, USHORT width, USHORT num_image_cols);

static void PngError(png_structp png_ptr, png_const_charp error_msg);
static void PngWarning(png_structp png_ptr, png_const_charp warning_msg);
static void PngReadDataP(png_structp png_ptr, png_bytep data, png_size_t length);

/* ifndef CMM_USED
extern void *PNG_malloc(size_t size);
extern void PNG_free(void *memblock);
endif*/

#define PNG_MAX_WIDTH 720
static UBYTE lut[256];
static USHORT f_pngID=1;

typedef struct file_emulator
{
    UBYTE *first_byte;
    ULONG file_position;
} FILE_EMULATOR;


STATUS APIGetPngSize(const UBYTE *png_data, USHORT *width, USHORT *height)
{
    FILE_EMULATOR png_file;
    png_structp png_ptr;
    png_infop   info_ptr;

    png_file.file_position = 0;     /* emulate opening a file */
    png_file.first_byte = (UBYTE *)png_data;

    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING,
        (png_voidp)NULL, PngError, PngWarning);
    if (png_ptr == NULL)
    {
        return(ERROR);
    }

    info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL)
    {
        png_destroy_read_struct(&png_ptr, (png_infopp)NULL, (png_infopp)NULL);
        return(ERROR);
    }

    if(setjmp(png_ptr->jmpbuf))
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
        /* If we get here, we had a problem reading the file */
        PngZfreeAll(); /* Free all memory after a longjmp to avoid memory leakage ERTLM */

        return(ERROR);
    }

    /* initialize the structures, info first for error handling */
    png_set_read_fn(png_ptr, &png_file, PngReadDataP);

    /* read the file information */
    png_read_info(png_ptr, info_ptr);

    *width = (USHORT)info_ptr->width;
    *height = (USHORT)info_ptr->height;
    png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);

    return (OK);
}

STATUS APIDrawBitmapPng(TAG area, USHORT x, USHORT y, const UBYTE *png_data, TAG *png_tag)
{
    STATUS retstate=OK;
    STATUS status;
    GFX_PL_DECODE_PNG payload;

    if (png_data==NULL)
    {
        retstate = ILLEGAL_PARAMETER;
    }
    else
    {
        *png_tag = (TAG)f_pngID++; /* This should be a unique ID per PNG */
        if (f_pngID==0)
        {
            f_pngID++;
        }
        payload.area = area;
        payload.x = x;
        payload.y = y;
        payload.png_data = png_data;
        payload.png_tag = *png_tag;

        status = GFXSendMessage(GFX_EV_DECODE_PNG, &payload, sizeof(payload), GFX_EV_QUEUE);
        if (status!=OK)
        {
            retstate = ERROR;
        }
    }

    return(retstate);
}

/*****************************************************************************
Function:      DecodePng

Description:   Processes the PNG stream and displays image at the co-ordinates
               provided.

Parameters:    payload - payload of message sent to decode png containing required data

Returns:       OK all images drawn, GFX task informed to start animating.
               ERROR - Problem processing GIF - image may be corrupted on screen
*****************************************************************************/
STATUS DecodePng(GFX_PL_DECODE_PNG *payload)
{
    static UBYTE line_buf[PNG_MAX_WIDTH];
    UBYTE *lb;
    png_structp png_ptr;
    png_infop   info_ptr;
    int number_passes, pass;
    int i;
    BPP area_bpp;
    OSDRGBCOLOUR rgb;
    OSDYUVCOLOUR *palette;
    USHORT num_osd_cols;
    USHORT loop;
    FILE_EMULATOR png_file;
    TAG hw_area_tag;
    USHORT exclude= 0xFFFF; /* Palette entry containing transparent colour initially invalid */
    USHORT image_height;
    png_bytep row_pointers;
    MEMORY_TAG png_mem_tag;
    USHORT rowbytes;
    ULONG bufindex=0;
    UBYTE tmp_row[PNG_MAX_WIDTH];
    UBYTE last_r=0, last_g=0, last_b=0, last_lut=0;

    png_file.file_position = 0;     /* emulate opening a file */
    png_file.first_byte = (UBYTE *)payload->png_data;

    if(GetAreaBitsPerPixel(payload->area, &area_bpp) != OK) return(ERROR);
    if(GetAreaHardwareTag(payload->area, &hw_area_tag) != OK) return(ERROR); /* Get current page tag */

    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING,
        (png_voidp)NULL, PngError, PngWarning);
    if (png_ptr == NULL)
    {
#ifdef _INC_CLI
        cli_print("PNG ERROR - Failed to create read struct\n");
#endif
        return(ERROR);
    }

    info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL)
    {
        png_destroy_read_struct(&png_ptr, (png_infopp)NULL, (png_infopp)NULL);
#ifdef _INC_CLI
        cli_print("PNG ERROR - Failed to create info struct\n");
#endif
        return(ERROR);
    }

    if(setjmp(png_ptr->jmpbuf))
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
        /* If we get here, we had a problem reading the file */
        PngZfreeAll(); /* Free all memory after a longjmp to avoid memory leakage ERTLM */
#ifdef _INC_CLI
        cli_print("PNG ERROR - Returning through a longjmp call!\n");
#endif
        return(ERROR);
    }

    /* initialize the structures, info first for error handling */
    png_set_read_fn(png_ptr, &png_file, PngReadDataP);

    /* read the file information */
    png_read_info(png_ptr, info_ptr);

    /* check width and height against space (USHORT)info_ptr->width, height */
    if(info_ptr->width > PNG_MAX_WIDTH)
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
#ifdef _INC_CLI
        cli_print("PNG INFORMATIONAL - image is too wide!\n");
#endif
        return(ERROR);
    }

    switch (area_bpp)
    {
        case BPP2:
            num_osd_cols = 4;  /* Not supported */
            break;

        case BPP4:
            num_osd_cols = 16;
            payload->x = payload->x & 0xFFFE; /* ??? Note The png library does not take account of images to be drawn on odd x coordinates so make even! */
            break;

        case BPP8:
        default:
            num_osd_cols = 256;
            break;
    }
    if((info_ptr->color_type != 3) || (info_ptr->bit_depth>8))
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
#ifdef _INC_CLI
        cli_print("PNG ERROR - cannot display non-paletted PNG images\n");
#endif
        return(ERROR);
    }
    /* convert the region palette to RGB */
    GetOSDAreaPalette(payload->area, &palette);
    for (loop = 0; loop < num_osd_cols; loop++)
    {
        Yuv2Rgb(&(palette[loop]), &(rgb_palette[loop])); /* fill in the rgb palette */
        if (palette[loop].transp == 0) /* fully transparent colour */
        {
            exclude = loop;
        }
    }

    /* Map the PNG palette onto the regions RGB palette */
    for(i=0; i<info_ptr->num_palette; i++)
    {
        if (i != exclude)
        {
            /* If the PNG has been optimised to the palette, don't waste time doing nearest colour lookups */
            /* SteveT: aim for +/- 3 of the actual palette colour, since YUV->RGB conversion is rather inexact */
            if ((num_osd_cols >= info_ptr->num_palette)
                && (i != exclude)
                && (((info_ptr->palette[i].red >= (rgb_palette[i].r - 3)) && (info_ptr->palette[i].red <= (rgb_palette[i].r + 3)))
                         && ((info_ptr->palette[i].green >= (rgb_palette[i].g - 3)) && (info_ptr->palette[i].green <= (rgb_palette[i].g + 3)))
                         && ((info_ptr->palette[i].blue >= (rgb_palette[i].b - 3)) && (info_ptr->palette[i].blue <= (rgb_palette[i].b + 3))))
                )
            {
                lut[i] = i;
            }
            /* Check to see whether this is the same as the last colour (i.e. a series of the same colour in the palette) */
            /* (This might occur for default colours or non-used colours) */
            else if ((info_ptr->palette[i].red == last_r)
                        && (info_ptr->palette[i].red == last_r)
                        && (info_ptr->palette[i].red == last_r))
            {
                lut[i] = last_lut;
            }
            else
            {
                rgb.r = info_ptr->palette[i].red;
                rgb.g = info_ptr->palette[i].green;
                rgb.b = info_ptr->palette[i].blue;
                lut[i] = NearestColourRgb(&rgb, rgb_palette, num_osd_cols, exclude);
            }
            last_r = info_ptr->palette[i].red;
            last_g = info_ptr->palette[i].green;
            last_b = info_ptr->palette[i].blue;
            last_lut = lut[i];
        }
    }
    /* exclude is the palette index in the OSD's YUV palette of the transparent colour.*/

    png_set_packing (png_ptr);	/* JamesW, this allows us to correctly deal with 1,2,4 & 8 bpp images */

    /* turn on interlace handling if you are not using png_read_image() */
    number_passes = png_set_interlace_handling(png_ptr);

    png_read_update_info(png_ptr, info_ptr);

    image_height=(USHORT)info_ptr->height;
    png_ptr->num_rows = image_height; /* Make sure this is set correctly */

    if (info_ptr->num_trans)
    {
        lut[info_ptr->num_trans-1] = (UBYTE)exclude;
    }

    if (number_passes > 1)
    {
        /* We have an interlaced image. Allocate enough memory to hold the entire image. It appears that
            there is no way to get an accurate image using less memory */
        rowbytes = (USHORT)png_get_rowbytes(png_ptr, info_ptr);
/*ifdef CMM_USED*/

		if (CMIMemoryRequest(&png_mem_tag, LOW_DISCARD_PRIORITY, rowbytes*image_height) != 0)
	    {
	    	png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
#ifdef _INC_CLI
	        cli_print("PNG ERROR - Failed to allocate buffer for image using CMM\n");

#endif
	        return(ERROR);
		}
	    if(CMIMemoryLock(png_mem_tag, (void **)&row_pointers) == OK)
		{
		/*
		else
		        row_pointers = PNG_malloc(rowbytes*image_height);
		        if (!row_pointers)
		        {
		            png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
#ifdef _INC_CLI
		            cli_print("PNG ERROR - Failed to allocate buffer for image using PNG_malloc\n");
#endif
		            return(ERROR);
		        }
		endif
		CMM_USED */

			for (pass = 0; pass < number_passes; pass++)
		    {
		    	bufindex=0;
		         for (i = 0; i < image_height; i++)
		         {
#ifdef PNG_RENDER_SPARKLE
		         	png_read_row(png_ptr, &row_pointers[bufindex], NULL);
#else
		            png_read_row(png_ptr, NULL, &row_pointers[bufindex]);
#endif
		                /* have to copy the row data as remapping the colours corrupts the row data and this causes
		                the interlacing scheme to get broken */
#ifdef PNG_RENDER_LINES
		            if(i%(number_passes-pass)==0)
		            {
		            	memcpy (tmp_row,&row_pointers[bufindex],rowbytes);
		                RemapColours(tmp_row, num_osd_cols, (USHORT) x, (USHORT)(info_ptr->width), info_ptr->num_palette);
		                HDIDrawOSDRow (hw_area_tag, (USHORT) x, (USHORT) (y+i), (UBYTE *)tmp_row, (USHORT)(info_ptr->width));
		            }
#else
		            memcpy (tmp_row,&row_pointers[bufindex],rowbytes);
		            RemapColours(tmp_row, num_osd_cols, (USHORT) payload->x, (USHORT)(info_ptr->width), info_ptr->num_palette);
		            HDIDrawOSDRow (hw_area_tag, (USHORT) payload->x, (USHORT) (payload->y+i), (UBYTE *)tmp_row, (USHORT)(info_ptr->width));
#endif
		            bufindex += rowbytes;
		        }
		    }

		    CMIMemoryUnlock(png_mem_tag);
		}
			
	    CMIMemoryRelease(&png_mem_tag);
			
/*
else
        PNG_free(row_pointers);
endif
*/
    }
    else
    {
        /* Deal with non-interlaced images in a straight forward manner */
        lb = line_buf;
        if (num_osd_cols == 256)
        {
            USHORT image_width = (USHORT)info_ptr->width;
            for (i = 0; i < image_height; i++)
            {
                USHORT pixloop;
                png_read_row(png_ptr, lb, NULL);
                /* JamesW, inlined code from RemapColours for 8bit-8bit case */
                for (pixloop=0; pixloop < image_width; pixloop++)
                {
                    *lb = lut[*lb];
                    lb++;
                }
                lb = line_buf;
                HDIDrawOSDRow (hw_area_tag, (USHORT) payload->x, (USHORT) (payload->y+i), (UBYTE *)lb, (USHORT)(info_ptr->width));
            }
        }
        else
        {
            for (i = 0; i < image_height; i++)
            {
                png_read_row(png_ptr, lb, NULL);
                RemapColours(lb, num_osd_cols, (USHORT) payload->x, (USHORT)(info_ptr->width), info_ptr->num_palette);
                HDIDrawOSDRow (hw_area_tag, (USHORT) payload->x, (USHORT) (payload->y+i), (UBYTE *)lb, (USHORT)(info_ptr->width));
            }
        }
    }
    /* read the rest of the file, getting any additional chunks in info_ptr */
    png_read_end(png_ptr, info_ptr);

    /* clean up after the read, and free any memory allocated */
    png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);

    /* that's it */
    return(OK);
}

static void PngError(png_structp png_ptr, png_const_charp error_msg)
{
    DisplayMessage((UBYTE *)error_msg);
    longjmp(png_ptr->jmpbuf, 1);
}

static void PngWarning(png_structp png_ptr, png_const_charp warning_msg)
{
    DisplayMessage((UBYTE *)warning_msg);
}


/******************************************************************************

   Function:    RemapColours

   Description: Convert line buffer colours using the supplied look up table
                and up sample if going from 4 bit image to 8 bit OSD

   Parameters:  lb = line buffer containing pixels
                num_osd_colours = no. cols in OSD area
                x_offset = position of line to be drawn in osd
                width = number of pixels to convert

*******************************************************************************/

static void RemapColours(UBYTE *lb, USHORT num_osd_cols, USHORT x_offset, USHORT width, USHORT num_image_cols)
{
    USHORT pix_loop,nibble_loop=0;
    UBYTE *orig_lb=lb;

    switch (num_osd_cols)
    {
    case 16:
        for (pix_loop = 0; pix_loop < width; pix_loop++)
        {
            if (((pix_loop + x_offset) & 1) == 1) /* pixel is on LS nibble */
            {
                /* Get pre-mapped colour of pixel and convert colour using look up table */
                orig_lb[nibble_loop] = (orig_lb[nibble_loop] & 0xf0) | lut[*lb++]; /* Put colour in LS nibble */
                nibble_loop++;
            }
            else /* pixel is on MS nibble */
            {
                /* Get pre-mapped colour of pixel and convert colour using look up table */
                orig_lb[nibble_loop] = (UBYTE)((orig_lb[nibble_loop] & 0x0f) | (lut[*lb++] << 4)); /* Put colour in MS nibble */
            }
        }
        break;

    case 256:
        for (pix_loop=0; pix_loop < width; pix_loop++)
        {
            *lb = lut[*lb];
            lb++;
        }
        break;

    default:
        /* ??? other colour depth  not handled yet */
        break;
    }
}

/******************************************************************************

   Function:    PngReadDataP - PngRead function for a data pointer
                               Another function is needed if the data comes via DSMCC.

   Description: Copy 'length' bytes of PNG data from the PNG file into the buffer 'data'
                The PNG file is embedded in png_ptr which is not available for modification
                by the Core. It may be accessed via the function png_get_io_ptr.

   Parameters:  png_ptr - pointer to the png_struct (containing the io stream)
                data    - buffer where data should be copied to.
                length  - number of bytes to be read from the 'file'

*******************************************************************************/
static void PngReadDataP(png_structp png_ptr, png_bytep data, png_size_t length)
{
    ULONG loop;
    FILE_EMULATOR *png_file;

    png_file = png_get_io_ptr(png_ptr); /* Get the pointer to the Png file */

    for (loop = 0; loop < length; loop++)
    {
      *data = *(png_file->first_byte + png_file->file_position);
      png_file->file_position ++;
      data ++;
    }
}

static void DisplayMessage(UBYTE *message)
{
  /* NULL */
}

#else /* not PNGDECODE_USED */

STATUS APIDrawBitmapPng(TAG area, USHORT x, USHORT y, const UBYTE *png_data, TAG *png_tag)
{
  return (ILLEGAL_FEATURE);
}

STATUS APIGetPngSize(const UBYTE *png_data, USHORT *width, USHORT *height)
{
  return (ILLEGAL_FEATURE);
}

#endif /* PNGDECODE_USED   */

/*
void InitPng()
{
}
*/


static ULONG GetPngLong(const UBYTE *inbytes, ULONG *bits_processed);
static UBYTE GetPngByte(const UBYTE *inbytes, ULONG *bits_processed);

const UBYTE PNGSigniture[] = {137,80,78,71,13,10,26,10};


BOOLEAN GuiIsImageTypeSupportedPng(const UBYTE *image_data, ULONG length)
{
    ULONG bits_processed = 0;
    int x;

    for(x= 0; x < 8; x++)
    {
        if(PNGSigniture[x] != GetPngByte(image_data, &bits_processed))
        {
            return(FALSE);
        }
    }

    return(TRUE);
}



STATUS GuiRenderImagePng(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length)
{

#ifdef PNGDECODE_USED
    GFX_PL_DECODE_PNG payload;

    payload.area = area_tag;
    payload.x = x;
    payload.y = y;
    payload.png_data = image_data;

    return(DecodePng(&payload));

#else
  return (ILLEGAL_FEATURE);
#endif /* PNGDECODE_USED */
}



#define typeIHDR (('I' * 256 * 256 * 256) + ('H' * 256 * 256) + ('D' * 256) + ('R'))

STATUS GuiGetImageSizePng(const UBYTE *image_data, ULONG length, USHORT *width, USHORT *height)
{
    ULONG bits_processed= 0;
    ULONG chunk_length;
    STATUS status = ERROR;

    /* jump signature */
    bits_processed = (8 * 8);
    chunk_length = GetPngLong(image_data, &bits_processed);
    /* IHDR has to be first chunk */

    /* don't bother with CRC as takes to long for this  and checked in decode anyway*/
    if(GetPngLong(image_data, &bits_processed) == typeIHDR)
    {
        if(chunk_length >= 13)
        {
            *width = (USHORT)GetPngLong(image_data, &bits_processed);
            *height = (USHORT)GetPngLong(image_data, &bits_processed);
            status = OK;
        }
    }

    return(status);
}



static UBYTE GetPngByte(const UBYTE *inbytes, ULONG *bits_processed)
{
	UBYTE outval;

	outval = inbytes[(bits_processed[0] >> 3)];
    bits_processed[0] += 8;

	return (outval);
}


static ULONG GetPngLong(const UBYTE *inbytes, ULONG *bits_processed)
{
	ULONG outval;
    ULONG bit_byte = (bits_processed[0] >> 3);

	outval = (ULONG)((inbytes[bit_byte] * 16777216)
			+ (inbytes[bit_byte + 1] * 65536)
			+ (inbytes[bit_byte + 2] * 256)
			+ (inbytes[bit_byte + 3]));

    bits_processed[0] += 32;

	return (outval);
}

