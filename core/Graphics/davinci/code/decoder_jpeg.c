/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: decoder_jpeg.c,v 1.0 2007/01/03 Balaguru.R $

*************************************************************************** */
#ifdef JPEGDECODE_USED
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "hdiosd.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciglob.h"
#include "davinciheap.h"
#include "davincidecoder.h"
#include "davinciconfig.h"


#include "apigfx.h"

#include "jdfileparser.h"
#include "jpeglib.h"
#include "jerror.h"
#include "jdinternals.h"
#include "jmemsys.h"

#ifdef JPEG_SHARED_LIB
#include "jpegSharedAdaptor.h"
#endif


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
int32_t jpeg_sig_cmp(UBYTE *sig, ULONG start, ULONG num_to_check);
static int32_t getImageType(void);
static int32_t jpeg_exif_cmp(UBYTE *sig, ULONG start, ULONG num_to_check);
/***************************************************************/
/*****************************Shared Library**********************************/
#ifdef JPEG_SHARED_LIB
#define jpeg_get_small      jGetSmallMem
#define jpeg_free_small     jFreeSmallMem
#endif


/* ************************************************************************ */

static
ImageDecoderClass _decoder_JPEG = { recognize, init, finalize, getSize, getImageType, decode  };

ImageDecoderClass *decoder_JPG = &_decoder_JPEG;


/****************************************************************************/

/* Checks whether the supplied bytes match the JPEG signature.  We allow
 * checking less than the full 10-byte signature so that those apps that
 * already read the first few bytes of a file to determine the file type
 * can simply check the remaining bytes for extra assurance.  Returns
 * an integer less than, equal to, or greater than zero if sig is found,
 * respectively, to be less than, to match, or be greater than the correct
 * JPEG signature (this is the same behaviour as strcmp, memcmp, etc).
 */
int32_t
jpeg_sig_cmp(UBYTE *sig, ULONG start, ULONG num_to_check)
{
   UBYTE jpeg_jfif_signature[10] = {0xFF,0xD8,0xFF,0xE0,0x00,0x10,0x4A,0x46,0x49,0x46};
   int32_t retValue = 0;
   
   if (num_to_check > 10)
      num_to_check = 10;
   else if (num_to_check < 1)
      return (-1);

   if (start > 9)
      return (-1);

   if (start + num_to_check > 10)
      num_to_check = 10 - start;

   retValue = memcmp(&sig[start], &jpeg_jfif_signature[start], num_to_check);
   if (retValue != 0) 
   {
        retValue = jpeg_exif_cmp(sig, start, num_to_check);
   }
   return retValue;
}

/* Check for JPEG with EXIF data. Do not compare the 5th and 6th bytes since it can be different for 
   different images */
static int32_t jpeg_exif_cmp(UBYTE *sig, ULONG start, ULONG num_to_check)
{
    UBYTE jpeg_exif_signature[10] = {0xFF,0xD8,0xFF,0xE1,0x00,0x00,0x45,0x78,0x69,0x66};
    if ((start + num_to_check) >= 6)
    {
        jpeg_exif_signature[4] = sig[4];
        jpeg_exif_signature[5] = sig[5];
    }
    return memcmp(&sig[start], &jpeg_exif_signature[start], num_to_check);    
}

static void
render_row(ULONG row, void *data,ULONG width, ImageDecoder *THIS, UBYTE *output_buffer)
{
	ULONG i;
	UBYTE *inbuf = NULL;
	uint32_t *outbuf = NULL;

	switch(THIS->bytesPerPixel)
	{
		case 1:
		case 2:
		case 3:
		    THIS->pfWriteLine(THIS->private1.ptr, data, width, row);
			break;
		case 4:
			inbuf = (UBYTE *)data;
			outbuf = (uint32_t *)output_buffer;

			for(i=0;i<(width *3);i+=3)
			{
				 *outbuf = 0xFF000000;
				 *outbuf |= (inbuf[i] << 16);
				 *outbuf |= (inbuf[i+1] << 8);
				 *outbuf |= (inbuf[i+2]);
				 outbuf++;
			}
		    THIS->pfWriteLine(THIS->private1.ptr, (void*)output_buffer, width, row);
			break;
	}
}


/* ************************************************************************ */

static
BOOLEAN recognize(void *data, int length)
{
	if(data==NULL) return FALSE;
    if (jpeg_sig_cmp((UBYTE*)data, 0, 10) != 0) return FALSE;
    return TRUE;
}

static
int32_t init(void *data, int length, int bytesPerPixel,
             DECODER_PROC_GETPIXEL pfGetPixel,
             DECODER_PROC_WRITELINE pfWriteLine,
             ImageDecoder **pThis,
             DECODER_PROC_GETPIXELFORMAT pfGetPixelFormat)
{
	int32_t davinci_ret_status = ERR_DAVINCI_OK;
	ImageDecoder *decoder = NULL;

	decoder =(ImageDecoder *)daVinciHEAP_allocate(sizeof(ImageDecoder), 
                                                DAVINCI_HEAP_USER_IMAGE_DECODE);
    


    decoder->cls         =   decoder_JPG;
    decoder->pfGetPixel  =   pfGetPixel;
    decoder->pfWriteLine =   pfWriteLine;
    decoder->source      =   data;
    decoder->sourceLength=   length;
    decoder->bytesPerPixel = bytesPerPixel;
	decoder->pfGetPixelFormat = pfGetPixelFormat;

    pThis[0] = decoder;

    return davinci_ret_status;
}

static
int32_t finalize(ImageDecoder *THIS)
{
    daVinciHEAP_free((void *)THIS);
    
    return ERR_DAVINCI_OK;
}

static
int32_t getSize(ImageDecoder *THIS, int *pwidth, int *pheight)
{

	USHORT width,height;
	STATUS status = OK;
	int32_t davinci_ret_status = ERR_DAVINCI_OK;

	status = APIJPEGGetImageSize((BYTE *)THIS->source, (ULONG)THIS->sourceLength, (USHORT*)&width,(USHORT*)&height);
	if(status == OK)
	{
	    pwidth[0] = (int)width;
    	pheight[0] = (int)height;
	}
	else
	{
		switch(status)
		{
			case  	STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER:
				davinci_ret_status = ERR_DAVINCI_BADPARAM;
				break;
			case  	STATUS_JPEG_INPUT_IMAGE_INVALID:
				davinci_ret_status = ERR_DAVINCI_IMAGE_DECODE;
				break;
			case   STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT:
				davinci_ret_status = ERR_DAVINCI_ILLEGAL_SIZE;
				break;
			default:
				davinci_ret_status = ERR_DAVINCI_FAILED;
				break;
		}
	}
    return davinci_ret_status;
}

static
int32_t decode(ImageDecoder *THIS, void *pdata)
{
	int32_t davinci_ret_status = ERR_DAVINCI_OK;
	OSD_FORMATS osdformat = 1;

    BYTE         *input_image_buffer;
    ULONG        input_buffer_length;
    COLOUR_DEPTH colour_depth;
    OSDYUVCOLOUR *input_palette = NULL;
    OSDYUVCOLOUR *output_palette =NULL;
    uint8_t *salpha, *sred, *sgreen, *sblue;
	USHORT i;
	OSDYUVCOLOUR system_palette[256];

    struct jpeg_decompress_struct cinfo = {NULL};
    struct my_error_mgr jerr = {{NULL}};
    STATUS status = OK;

    JSAMPARRAY colormap  = NULL;
    JBUFFER    *inbuffer = NULL;
    JSAMPARRAY buffer    = NULL;
    LONG  row_stride;


    UBYTE internal_palette = FALSE;
    UBYTE *line_buffer_16bit_downsize = NULL;
    UBYTE no_of_output_components = 0;
    ImageDecoderData * imd = NULL;

	UBYTE *output_buffer = NULL;
    THIS->private1.ptr = pdata;

	/********* Initialization ****************/
    imd = (ImageDecoderData *)pdata;
    if(imd->mode == WRITEIMAGELINEMODE_DECODER_DEFAULT)
    {
        imd->mode = WRITEIMAGELINEMODE_COPY;
    }

#ifndef JPEG_SHARED_LIB
    cinfo.total_memory_used = 0;
#endif

	input_image_buffer = 	(BYTE *)THIS->source;
	input_buffer_length = (ULONG)THIS->sourceLength;

	 switch(THIS->bytesPerPixel)
	{
		case 1: colour_depth = TWO_FIVE_SIX_COLOURS; break;
		case 2: colour_depth = SIXTEEN_BIT_COLOURS; break;
		case 3: colour_depth = TWENTYFOUR_BIT_COLOURS; break;
		case 4: colour_depth = TWENTYFOUR_BIT_COLOURS; break;
		default:colour_depth = THIRTYTWO_BIT_COLOURS; break;
	}

	if(colour_depth == TWO_FIVE_SIX_COLOURS)
	{
	   daVinci2D_DriverHook_getSystemPalettePointers(&salpha, &sred,
	                                                        &sgreen, &sblue);

		for(i=0;i<256;i++)
		{
			OSDYUVCOLOUR yuv;
			OSDRGBCOLOUR rgb;
			rgb.r = sred[i];
			rgb.g= sgreen[i];
			rgb.b = sblue[i];

			APIRgb2Yuv(&rgb, &yuv);

			system_palette[i].y = yuv.y;
			system_palette[i].u = yuv.u;
			system_palette[i].v = yuv.v;
			system_palette[i].transp= salpha[i];
		}

		input_palette = system_palette;

	}

	if(colour_depth == SIXTEEN_BIT_COLOURS)
	{
		/* get the OSD Format used  & provide that as input to jpeg decoder */
		switch( THIS->pfGetPixelFormat(THIS->private1.ptr))
        {
            case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            	osdformat = ARGB_4444;
            	break;
            case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
            	osdformat = ABGR_4444;
            	break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444             	
            case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
            	osdformat = RGBA_4444;
            	break;
#endif            	
            case DAVINCI_PIXEL_FORMAT_RGB565_PACKED:
            	osdformat = RGB_565;
            	break;
            case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:   /* Balaguru - 1555ARGB */
            	osdformat = ARGB_1555;
            	break;
            default:
            	return ERR_DAVINCI_FAILED;
        }
	}
	/********* End of Initialization ****************/

    /* Check if input image buffer pointer is valid or not */
    if(input_image_buffer == NULL) {
        return ERR_DAVINCI_BADPARAM;
    }

    /* Check if output colour depth is within the valid range */
    if(colour_depth < TWO_FIVE_SIX_COLOURS || \
        colour_depth > TWENTYFOUR_BIT_COLOURS) {
        return ERR_DAVINCI_BADPARAM;
    }

    /* Check for validity of input and output palette pointers */
    if(colour_depth == TWO_FIVE_SIX_COLOURS && input_palette == NULL
       && output_palette == NULL) {
        return ERR_DAVINCI_BADPARAM;
    }

    /* Initialize the Array(of size 256 elements)for holding transparent indexes
     * present in the palette to zero
     */
    InitColorPaletteEntries();

    /* Setting up normal JPEG error routines,then override error_exit
     * function with my_error_exit function
     */
    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = my_error_exit;

    /* Establish the setjmp return context for my_error_exit to use. */
    if (setjmp(jerr.setjmp_buffer)) {
        /* If control reaches here, the JPEG code has signaled an error.
         * So clean up the JPEG object,perform error code
         * conversion from JPEG codes to Application understandable error codes
         * and return the Application understandable error code back to the caller
         */

        /* Mapping JPEG decoder error codes to caller(or this API user)
         * understandable error codes
         */
         status = errcode_conversion_from_jpeg_to_application(cinfo.err->msg_code);

         /* Cleaning up the JPEG objects */
         DeleteJPEGDecoder(&cinfo);

         if(colormap != NULL) {
           
            for(i =0;i<3;i++) {
                if(colormap[i] != NULL) {
                   jpeg_free_small((j_common_ptr)&cinfo,(void *)colormap[i],0);
                }
            }
            jpeg_free_small((j_common_ptr)&cinfo,(void *)colormap,0);
         }

         if(inbuffer != NULL)
            jpeg_free_small((j_common_ptr)&cinfo,(void *)inbuffer,0);

         if(line_buffer_16bit_downsize != NULL)
            jpeg_free_small((j_common_ptr)&cinfo,\
                 (void *)line_buffer_16bit_downsize,0);

			switch(status)
			{
				case STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER:
				case STATUS_JPEG_OUTPUT_COLOUR_DEPTH_INVALID:
				case STATUS_JPEG_OUTPUT_IMAGE_BUFFER_NULL_POINTER:
				case STATUS_JPEG_INPUT_AND_OUTPUT_PALETTE_NULL_POINTERS:
					davinci_ret_status = ERR_DAVINCI_BADPARAM;
					break;

				case STATUS_JPEG_INPUT_IMAGE_INVALID:
					davinci_ret_status = ERR_DAVINCI_IMAGE_DECODE;
					break;

				case STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT:
				case STATUS_JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY:
					davinci_ret_status = ERR_DAVINCI_ILLEGAL_SIZE;
					break;

				case STATUS_JPEG_INSUFFICIENT_INTERNAL_MEMORY:
					davinci_ret_status = ERR_DAVINCI_NOMEM;
					break;

				case STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED:
				case STATUS_JPEG_ARITHMETIC_DECODING_FEATURE_UNSUPPORTED:
					davinci_ret_status = ERR_DAVINCI_NOT_SUPPORTED;
					break;

			/*case STATUS_JPEG_INPUT_PALETTE_COLOURS_TRANSPARENT:
					davinci_ret_status = ERR_DAVINCI_FAILED;
					break;

				case STATUS_JPEG_OSD_FORMAT_INVALID:
					davinci_ret_status = ERR_DAVINCI_BADPARAM;
					break;
		    */
				default:
					davinci_ret_status = ERR_DAVINCI_FAILED;
					break;
			}
	   	   return davinci_ret_status;
    }

    /* Create the JPEG decoder object */
    CreateJPEGDecoder(&cinfo);

    /* Allocate memory for the internal structure holding the input image */
    inbuffer = (JBUFFER *)jpeg_get_small((j_common_ptr)&cinfo,sizeof(JBUFFER));
    if(inbuffer == NULL) {
        /* Return the status to the Application */
        ERREXIT(&cinfo,JERR_OUT_OF_MEMORY);
    }
    inbuffer->data = (BYTE *)input_image_buffer;
    inbuffer->size = input_buffer_length;
    inbuffer->CurrentLocation=0;

    /* Store the input image pointer onto the decompression structure */   
#ifdef JPEG_SHARED_LIB
    initialiseSource(&cinfo,inbuffer);
#else
    jpeg_stdio_src(&cinfo,inbuffer);
#endif  /*SHARED_LIBRARY_ENABLED*/

    /* JPEG Header parser */
    jpeg_read_header(&cinfo, TRUE);

    /* Set the Output Colour Space */
    cinfo.out_color_space = JCS_RGB;

        /* Set the decompression parameters for 8-bit output */
    if(colour_depth == TWO_FIVE_SIX_COLOURS)
    {
        /* Set the parameter quantize_colors to TRUE for 8-bit output */
        cinfo.quantize_colors = TRUE;
        /* Enable dithering in case of 8-bit output for better quality */
        cinfo.dither_mode     = JDITHER_FS;
        /* Set the number of colours present or to be present in the palette */
        cinfo.actual_number_of_colors = 256;
        cinfo.desired_number_of_colors = 256;

        /* Decide between using Application supplied (External) palette or
         * creating an Internal palette by the JPEG Decoder & using it for
         * Colour Quantization to produce 8-bit output
         */
        if(input_palette != NULL)
        {
            /* Use Application supplied (External) palette */
            int i32Loop;
            OSDRGBCOLOUR rgb;


            /* Convert the palette from YUV to RGB
             * as the JPEG Decoder expects the Application supplied
             * palette in RGB format
             */
            colormap = (JSAMPARRAY) \
                jpeg_get_small((j_common_ptr)&cinfo,3 * sizeof(BYTE *));
            if(colormap == NULL) {
                /* Return the status to the Application */
                ERREXIT(&cinfo,JERR_OUT_OF_MEMORY);
            }

            for(i32Loop = 0;i32Loop <3;i32Loop ++)
            {
                colormap[i32Loop] = NULL;
                colormap[i32Loop] = (JSAMPROW)\
                    jpeg_get_small((j_common_ptr)&cinfo,sizeof(BYTE) * 256);

                if(colormap[i32Loop] == NULL) {
                    /* Return the status to the Application */
                    ERREXIT(&cinfo,JERR_OUT_OF_MEMORY);
                }
            }

            for ( i32Loop = 0; i32Loop < 256; i32Loop++ )
            {
                APIYuv2Rgb(&input_palette[i32Loop], &rgb);
                colormap[0][i32Loop] = rgb.r;
                colormap[1][i32Loop] = rgb.g;
                colormap[2][i32Loop] = rgb.b;

                /* Transparency check for colours present in the palette */
                if((input_palette[i32Loop].transp < 254) & (i32Loop > 0))
                {
                    /* Set the transparent palette entry onto the Array
                     * used for storing Transparency indexes
                     */
                    SetColorPaletteTransparentEntries(i32Loop);
                }
            }

            /* Check if all the colours in the palette are transparent.If so,
             * stop processing and return failure
             */
            if((status = CheckColorPaletteFullyTransparent()) != OK)
               ERREXIT(&cinfo,status);

            /* Set internal palette to FALSE as Application supplied
             * (External) palette is used
             */
            internal_palette = FALSE;

            /* Set Application provided palette as the colourmap to be used */
            cinfo.colormap = colormap;
        } else {
            /* Allow the JPEG Decoder to create a palette(Internal) and
             * use it for Colour Quantization
             */
            internal_palette = TRUE;
        }
    }

    /* Start decompression - initialize the internal structures & buffers */
    (void) jpeg_start_decompress(&cinfo);

    /* Create YUV palette from JPEG created cinfo.colormap and
     * store it in output_palette parameter provided by the application
     */
    if(internal_palette == TRUE && output_palette != NULL)
    {
        OSDRGBCOLOUR stRGBColor;
        ULONG i32Loop;

        for(i32Loop=0;i32Loop < (ULONG)cinfo.actual_number_of_colors;i32Loop++)
        {
            stRGBColor.r = cinfo.colormap[0][i32Loop];
            stRGBColor.g = cinfo.colormap[1][i32Loop];
            stRGBColor.b = cinfo.colormap[2][i32Loop];

            APIRgb2Yuv ( &stRGBColor, output_palette + i32Loop );
            output_palette[i32Loop].transp = 255;
        }
    }

    /* Validation check for Output Buffer Length */
    if(colour_depth == TWO_FIVE_SIX_COLOURS || \
       colour_depth == TWENTYFOUR_BIT_COLOURS)
    {
        no_of_output_components = cinfo.output_components;
    } else if (colour_depth == SIXTEEN_BIT_COLOURS)
    {
        no_of_output_components = 2;
    }

    /* Create a buffer of size output image width for holding
     * the output of row of pixels
     */
    row_stride = cinfo.output_width * cinfo.output_components;
    buffer = (*cinfo.mem->alloc_sarray)
        ((j_common_ptr) &cinfo, JPOOL_IMAGE, row_stride, 1);


    /* Allocate a buffer of size output image width needed by
     * 24-bit to 16-bit down coversion algorithm
     */
    if( colour_depth == SIXTEEN_BIT_COLOURS)
    {
        line_buffer_16bit_downsize = (UBYTE *)\
            jpeg_get_small((j_common_ptr)&cinfo,cinfo.output_width * 3);
        if(line_buffer_16bit_downsize == NULL) {
            /* Return the status to the Application */
            ERREXIT(&cinfo,JERR_OUT_OF_MEMORY);
        }
    }

	if(THIS->bytesPerPixel == 4)
	{
	    output_buffer =(UBYTE *)daVinciHEAP_allocate((cinfo.output_width * THIS->bytesPerPixel),DAVINCI_HEAP_USER_IMAGE_DECODE);
        if(output_buffer == NULL) {
            /* Return the status to the Application */
            ERREXIT(&cinfo,JERR_OUT_OF_MEMORY);
        }
	}

    /* Start of actual JPEG Decompression */
    /* Read one row of input pixels and perform Decompression (and
     * Colour Quantization in case of 8-bit output) and produce output
     * of row of pixels
     */
    while (cinfo.output_scanline < cinfo.output_height)
    {
        (void)jpeg_read_scanlines(&cinfo, buffer, 1);
        if( colour_depth == SIXTEEN_BIT_COLOURS)
        {
            ConvertJPEGRow24bitTo16bit(&cinfo, buffer[0],buffer[0],line_buffer_16bit_downsize,osdformat);
        }
		render_row(cinfo.output_scanline - 1 ,buffer[0],cinfo.output_width, THIS, output_buffer);
    }
    /* End of actual JPEG Decompression */

    /* Free the space allocated by the internal structure */
    if(colormap != NULL) {
       
        for(i =0;i<3;i++) {
            if(colormap[i] != NULL) {
                jpeg_free_small((j_common_ptr)&cinfo,(void *)colormap[i],0);
            }
        }
        jpeg_free_small((j_common_ptr)&cinfo,(void *)colormap,0);
    }

    if(inbuffer != NULL)
        jpeg_free_small((j_common_ptr)&cinfo,(void *)inbuffer,0);

    if(line_buffer_16bit_downsize != NULL) {
        jpeg_free_small((j_common_ptr)&cinfo,\
            (void *)line_buffer_16bit_downsize,0);
    	}

    /* Finish decompression */
    (void) jpeg_finish_decompress(&cinfo);

    /* Delete the JPEG Decoder objects */
    DeleteJPEGDecoder(&cinfo);

	daVinciHEAP_free((void *)output_buffer);
    /* return Success */
    return ERR_DAVINCI_OK;
}

static int32_t getImageType(void)
{
   return IMAGE_TYPE_JPEG;
}
#endif /* JPEGDECODE_USED */
/* ************************************************************************ */



