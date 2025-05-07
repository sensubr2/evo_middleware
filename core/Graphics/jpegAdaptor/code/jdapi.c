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
*  File Name           : jdapi.c
*  Author              : Balaguru R
*  Originated          :
*  Description         : This file contains JPEG Decoder APIs
*                      : used for decoding the compressed JPEG images
******************************************************************************/
/* file inclusions */
#include <stdio.h> 
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>

#include "type.h"
#include "hditype.h"
#include "hdiosd.h"

#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"

#ifdef JPEGDECODE_USED

#include "jdfileparser.h"
#include "jpeglib.h"
#include "jerror.h"
#include "jdinternals.h"
#include "jmemsys.h"

/*****************************************************************************
 * Function    : APIJPEGGetImageSize
 * Description : Parses the JPEG image header to extract the 
 *             : image height and width
 * Parameters  : input_image_buffer  - input image buffer containing 
 *             :                       data in JPEG compressed format
 *             : input_buffer_length - number of bytes in the input 
 *             :                       image buffer
 *             : image_height        - output image height in pixels
 *             : image_width         - output image width in pixels
 * Returns     : OK - if parsing is successful
 *             : STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER 
 *             :              - on input image buffer pointer being NULL
 *             : STATUS_JPEG_INPUT_IMAGE_INVALID 
 *             :              - in case of corrupted input image
 *             : STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT 
 *             :              - unexpected end of file 
 *             : STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED 
 *             :              - if the image size is more than allowed
 ****************************************************************************/

STATUS APIJPEGGetImageSize(
                            BYTE  *input_image_buffer,
                            ULONG input_buffer_length,
                            USHORT *image_width,
                            USHORT *image_height
                          )
{
    STATUS jdstatus  = OK;
    USHORT image_h = 0,image_w = 0;
    BUFFER buff;
    
    /* Check if input image buffer pointer is valid or not */
    if(input_image_buffer == NULL) {
        return STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER;
    }

    /* Initialize the internal structure members */
    buff.input_buffer           = input_image_buffer;
    buff.total_byte_in_buffer   = input_buffer_length;
    buff.current_byte_in_buffer = 0;
    
    /* Internal function for reading the file header 
     * to extract image height & width
     */
    jdstatus = Extract_Image_Size(&buff,&image_h,&image_w);

    /* Return the image height & width to the caller of this API */
    if(jdstatus == OK) {
        *image_height = image_h;
        *image_width = image_w;
    } 

    /* return the status message */
    return jdstatus;
}



/*****************************************************************************
 * Function    : APIJPEGDecodeIntoBuffer
 * Description : Decodes the JPEG compressed image and produces 
 *             : decompressed output in 24-bit or 16-bit or 8-bit format
 * Parameters  : input_image_buffer  - input image buffer containing 
 *             :                       data in JPEG compressed format
 *             : input_buffer_length - number of bytes in the input 
 *             :                       image buffer
 *             : colour_depth        - colour depth of the output data
 *             : input_palette       - colour palette provided 
 *             :                       by the application
 *             : output_image_buffer - output image buffer filled 
 *             :                       with the uncompressed data
 *             : output_buffer_length - length of the output image buffer
 *             : output_palette       - output colour palette 
 *             :                        created by the JPEG Decoder
 * Returns     : OK - if parsing is successful
 *             : STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER 
 *             :              - on input image buffer pointer being NULL
 *             : STATUS_JPEG_OUTPUT_COLOUR_DEPTH_INVALID 
 *             :              - colour depth being invalid
 *             : STATUS_JPEG_OUTPUT_IMAGE_BUFFER_NULL_POINTER 
 *             :              - output image buffer being NULL
 *             : STATUS_JPEG_INPUT_IMAGE_INVALID 
 *             :              - in case of corrupted input image
 *             : STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT 
 *             :              - unexpected end of file 
 *             : STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED 
 *             :              - if the image size is more than allowed
 *             : JPEG_INPUT_PALETTE_COLOURS_TRANSPARENT
 *             :              - if all the colours present in the Application 
 *             :                supplied palette are transparent
 *             : STATUS_JPEG_ARITHMETIC_DECODING_FEATURE_UNSUPPORTED
 *             :              - JPEG images encoded using arithmetic encoding 
 *             :                technique cant be decoded as the support for
 *             :                arithmetic decoding is not present
 *             : STATUS_JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY 
 *             :              - if the output image buffer size 
 *             :                is lesser than required
 *             : STATUS_JPEG_INSUFFICIENT_INTERNAL_MEMORY 
 *             :              - if the internal memory required for 
 *             :                decoding is not sufficient
 *             : STATUS_JPEG_INPUT_AND_OUTPUT_PALETTE_NULL_POINTERS
 *             :              - if both the input & output palette parameters
 *             :                are null(& colour_depth being 256 colours)
 *****************************************************************************/
STATUS APIJPEGDecodeIntoBuffer(
                                BYTE         *input_image_buffer,
                                ULONG        input_buffer_length,
                                COLOUR_DEPTH colour_depth,
                                OSDYUVCOLOUR *input_palette,
                                UBYTE        *output_image_buffer,
                                ULONG        output_buffer_length,
                                OSDYUVCOLOUR *output_palette
                              )
{

    struct jpeg_decompress_struct cinfo;
    struct my_error_mgr jerr;
    STATUS status = OK;

    JSAMPARRAY colormap  = NULL;
    JBUFFER    *inbuffer = NULL;
    JSAMPARRAY buffer    = NULL;  
    LONG  row_stride; 
    
    UBYTE internal_palette = FALSE;
    UBYTE *line_buffer_16bit_downsize = NULL;
    UBYTE no_of_output_components = 0;

#ifndef JPEG_SHARED_LIB	/*Shared Library - The following is not present in the shared version of the struct cinfo*/
    cinfo.total_memory_used = 0;
#endif	/*Shared Library*/

    /* Check if input image buffer pointer is valid or not */
    if(input_image_buffer == NULL) {
        return STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER;
    }

    /* Check if output colour depth is within the valid range */    
    if(colour_depth < TWO_FIVE_SIX_COLOURS || \
        colour_depth > TWENTYFOUR_BIT_COLOURS) {
        return STATUS_JPEG_OUTPUT_COLOUR_DEPTH_INVALID;    
    }
    
    /* Validation check for output image buffer pointer */
    if (output_image_buffer == NULL) {
        return STATUS_JPEG_OUTPUT_IMAGE_BUFFER_NULL_POINTER;
    }

    /* Check for validity of input and output palette pointers */
    if(colour_depth == TWO_FIVE_SIX_COLOURS && input_palette == NULL 
       && output_palette == NULL) {
        return STATUS_JPEG_INPUT_AND_OUTPUT_PALETTE_NULL_POINTERS;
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
            UBYTE i;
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

         return status;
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
    jpeg_stdio_src(&cinfo,inbuffer);
    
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
    if (output_buffer_length < \
        (cinfo.output_height * cinfo.output_width * no_of_output_components))
    {
        /* Return the status to the Application */
        ERREXIT(&cinfo,STATUS_JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY);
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
            jpeg_get_small((j_common_ptr)&cinfo,cinfo.output_width *2);
        if(line_buffer_16bit_downsize == NULL) {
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
      /*      ConvertJPEGRow24bitTo16bit(&cinfo, buffer[0], \
            output_image_buffer + ((cinfo.output_scanline - 1) * \
            cinfo.output_width * 2), \
            line_buffer_16bit_downsize);*/
        }else {
            memcpy(output_image_buffer + ((cinfo.output_scanline - 1) * \
                cinfo.output_width * cinfo.output_components),          \
                buffer[0],cinfo.output_width * cinfo.output_components);
        }
    }
    /* End of actual JPEG Decompression */

    /* Free the space allocated by the internal structure */
    if(colormap != NULL) {
        UBYTE i;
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

    /* return Success */
    return OK;
}

#else /* JPEGDECODE_USED */
#ifndef SHARED_LIBRARY_ENABLED

STATUS APIJPEGGetImageSize(
                             BYTE *input_image_buffer,
                             ULONG input_buffer_length,
                             USHORT *image_height,
                             USHORT *image_width
                          )
{
    return ILLEGAL_FEATURE;
}

STATUS APIJPEGDecodeIntoBuffer(
                                BYTE         *input_image_buffer,
                                ULONG        input_buffer_length,
                                COLOUR_DEPTH color_depth,
                                OSDYUVCOLOUR *input_palette,
                                UBYTE        *output_image_buffer,
                                ULONG        output_buffer_length,
                                OSDYUVCOLOUR *output_palette
                              )
{
    return ILLEGAL_FEATURE;
}

#endif	/*SHARED_LIBRARY_ENABLED*/
#endif

