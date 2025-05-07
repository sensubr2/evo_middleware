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
*  File Name           : jdfileparser.c
*  Author              : Balaguru R
*  Originated          :
*  Description         : This file contains helper functions used for parsing
*                      : header data from a compressed JPEG file
******************************************************************************/

#ifdef JPEGDECODE_USED
/* File Inclusions */
#include <stdio.h>
#include <stddef.h>
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"
#include "jdfileparser.h"

#include "jmorecfg.h"

/*Prototype of functions*/
STATUS extract_first_marker(BUFFER *in_buffer,int *unread_marker);
STATUS extract_next_marker(BUFFER *buffer,LONG *unread_marker);
STATUS process_dri_marker(BUFFER *buffer);
STATUS skip_bytes_in_input_buffer (BUFFER *buffer);
STATUS process_application_marker (BUFFER *buffer);
STATUS Extract_Image_Size(BUFFER *in_buffer,USHORT *image_height,USHORT *image_width);

/*****************************************************************************
 * Function    : extract_first_marker
 * Description : Extract the first 2 bytes from the image
 * Parameters  : in_buffer  - input image buffer containing data 
 *             :              in JPEG compressed format
 *             : unread_marker - marker value
 * Returns     : OK - if parsing is successful
 *             : STATUS_JPEG_INPUT_IMAGE_INVALID 
 *             :    - in case of corrupted input image
 ****************************************************************************/
STATUS extract_first_marker(BUFFER *in_buffer,int *unread_marker)
{
    LONG c, c2;

    GET_1_BYTE(in_buffer,c);
    GET_1_BYTE(in_buffer,c2);

    /* Check for Validity of JPEG file */
    if (c != 0xFF || c2 != 0xd8 /*M_SOI*/)
        return STATUS_JPEG_INPUT_IMAGE_INVALID;

    *unread_marker = (int)c2;

    return OK;
}


/*****************************************************************************
 * Function    : extract_next_marker
 * Description : Extract the bytes from a marker section of the image
 * Parameters  : buffer  - input image buffer containing data 
 *             :              in JPEG compressed format
 *             : unread_marker - marker value
 * Returns     : OK - if parsing is successful
 ****************************************************************************/
STATUS extract_next_marker(BUFFER *buffer,LONG *unread_marker)
{
    LONG c;

    for (;;) {
 
        GET_1_BYTE(buffer,c);

        /* Skip any non-FF bytes.
         * This may look a bit inefficient, but it will not occur in a valid
         * file.We sync after each discarded byte so that a suspending data 
         * source can discard the byte from its buffer.
         */
        while (c != 0xFF) {
            GET_1_BYTE(buffer,c);
        }

        /* This loop swallows any duplicate FF bytes.  Extra FFs are legal as
         * pad bytes, so don't count them in discarded_bytes.  We assume there
         * will not be so many consecutive FF bytes as to overflow a suspending
         * data source's input buffer.
         */
        do {
            GET_1_BYTE(buffer,c);
        } while (c == 0xFF);

        if (c != 0)
          break;            /* found a valid marker, exit loop */
        /* Reach here if we found a stuffed-zero data sequence (FF/00).
         * Discard it and loop back to try again.
         */
    }

    *unread_marker = c;

    return OK;
}


/*****************************************************************************
 * Function    : process_dri_marker
 * Description : Extract the dri marker from the header
 * Parameters  : buffer  - input image buffer containing data 
 *             :              in JPEG compressed format
 * Returns     : OK - if parsing is successful
 *             : STATUS_JPEG_INPUT_IMAGE_INVALID 
 *             :    - if the image contains invalid data
 *****************************************************************************/
STATUS process_dri_marker(BUFFER *buffer)
{
    LONG length;

    GET_2_BYTES(buffer,length);

    /* Check for validity of image */
    if (length != 4)
        return STATUS_JPEG_INPUT_IMAGE_INVALID;

    GET_2_BYTES(buffer,length);

    return OK;
}


/*****************************************************************************
 * Function    : skip_bytes_in_input_buffer
 * Description : Skip over an unknown or uninteresting variable-length marker
 * Parameters  : buffer  - input image buffer containing data 
 *             :              in JPEG compressed format
 * Returns     : OK - if parsing is successful
 *****************************************************************************/
STATUS skip_bytes_in_input_buffer (BUFFER *buffer)
{
    LONG length;

    GET_2_BYTES(buffer,length);

    length -= 2;

    if(length > 0) {
        SKIP_BYTES(buffer,length);
    }

    return OK;
}


/*****************************************************************************
 * Function    : process_application_marker
 * Description : Process an APP0 or APP14 marker
 * Parameters  : buffer  - input image buffer containing data 
 *             :              in JPEG compressed format
 * Returns     : OK - if parsing is successful
 *****************************************************************************/
STATUS process_application_marker (BUFFER *buffer)
{
    LONG length;
    ULONG numtoread;

    GET_2_BYTES(buffer,length);

    length -= 2;

    /* get the interesting part of the marker data */
    if (length >= 14/*APPN_DATA_LEN*/)
        numtoread = 14;
    else if (length > 0)
        numtoread = (ULONG) length;
    else
        numtoread = 0;

    SKIP_BYTES(buffer,numtoread);

    length -= numtoread;

    /* skip any remaining data -- could be lots */
    if(length > 0) {
      SKIP_BYTES(buffer,length);
    }

    return OK;
}


/*****************************************************************************
 * Function    : Extract_Image_Size
 * Description : Main Function for extracting the image width & height 
 *             : by reading the header
 * Parameters  : in_buffer  - input image buffer containing data 
 *             :              in JPEG compressed format
 *             : image_height - image height in pixels
 *             : image_width  - image width in pixels
 * Returns     : OK - if parsing is successful
 *****************************************************************************/
STATUS Extract_Image_Size(
                           BUFFER *in_buffer,
                           USHORT *image_height,
                           USHORT *image_width
                         )
{

    LONG  unread_marker = 0;
    LONG  saw_SOI = FALSE;
    LONG  saw_SOF = FALSE;
    ULONG length;
    LONG  data_precision;
    BYTE  num_components;
    STATUS status;

    /* Outer loop repeats once for each marker. */
    for (;;) {
    /* Collect the marker proper, unless we already did. */
    /* NB: first_marker() enforces the requirement that SOI appear first */
    if (unread_marker == 0) {
      if (saw_SOI != TRUE) {
        if ((status = extract_first_marker(in_buffer,(int *)&unread_marker)) \
                      != OK)
            return status;
      } else {
        if ((status = extract_next_marker(in_buffer,&unread_marker)) \
                      != OK)
            return status;
      }
    }

    /* At this point unread_marker contains the marker code and the
     * input point is just past the marker proper, but before any parameters.
     * A suspension will cause us to return with this state still true.
     */
    switch (unread_marker) {
    case 0xd8/*M_SOI*/:
        saw_SOI = TRUE;
        break;

    case 0xc0/*M_SOF0*/:        /* Baseline */
    case 0xc1/*M_SOF1*/:        /* Extended sequential, Huffman */
    case 0xc2/*M_SOF2*/:        /* Progressive, Huffman */
    case 0xc9/*M_SOF9*/:        /* Extended sequential, arithmetic */
    case 0xca/*M_SOF10*/:       /* Progressive, arithmetic */
        if(saw_SOI == TRUE){

            GET_2_BYTES(in_buffer,length);
            GET_1_BYTE(in_buffer,data_precision);
            GET_2_BYTES(in_buffer,*image_height);
            GET_2_BYTES(in_buffer,*image_width);
            GET_1_BYTE(in_buffer,num_components);
            saw_SOF = TRUE;
    
            return OK;
        } else {
            return STATUS_JPEG_INPUT_IMAGE_INVALID;
        }
        break;

    /* Currently unsupported SOFn types */
    case 0xc3/*M_SOF3*/:        /* Lossless, Huffman */
    case 0xc5/*M_SOF5*/:        /* Differential sequential, Huffman */
    case 0xc6/*M_SOF6*/:        /* Differential progressive, Huffman */
    case 0xc7/*M_SOF7*/:        /* Differential lossless, Huffman */
    case 0xc8/*M_JPG*/:         /* Reserved for JPEG extensions */
    case 0xcb/*M_SOF11*/:       /* Lossless, arithmetic */
    case 0xcd/*M_SOF13*/:       /* Differential sequential, arithmetic */
    case 0xce/*M_SOF14*/:       /* Differential progressive, arithmetic */
    case 0xcf/*M_SOF15*/:       /* Differential lossless, arithmetic */
        return STATUS_JPEG_INPUT_IMAGE_INVALID;
        break;

    case 0xda/*M_SOS*/:
        if(saw_SOF != TRUE)
           return STATUS_JPEG_INPUT_IMAGE_INVALID;
        break;

    case 0xd9/*M_EOI*/:
        if(saw_SOI != TRUE || saw_SOF != TRUE)
            return STATUS_JPEG_INPUT_IMAGE_INVALID;
        break;

    case 0xcc/*M_DAC*/:
        if((status = skip_bytes_in_input_buffer(in_buffer)) != OK)
            return status;
        break;

    case 0xc4/*M_DHT*/:
      if ((status = skip_bytes_in_input_buffer(in_buffer)) != OK) 
        return status;
      break;
  
    case 0xdb/*M_DQT*/:
      if ((status = skip_bytes_in_input_buffer(in_buffer)) != OK)       
        return status;
      break;
  
    case 0xdd/*M_DRI*/:
      if ((status = process_dri_marker(in_buffer)) != OK)
        return status;
      break;
                              
    case 0xe1 /*M_APP1*/:
    case 0xe2 /*M_APP2*/:
    case 0xe3 /*M_APP3*/:
    case 0xe4 /*M_APP4*/:
    case 0xe5 /*M_APP5*/:
    case 0xe6 /*M_APP6*/:
    case 0xe7 /*M_APP7*/:
    case 0xe8 /*M_APP8*/:
    case 0xe9 /*M_APP9*/:
    case 0xea /*M_APP10*/:
    case 0xeb /*M_APP11*/:
    case 0xec /*M_APP12*/:
    case 0xed /*M_APP13*/:
    case 0xef /*M_APP15*/:
        if((status = skip_bytes_in_input_buffer(in_buffer)) != OK)
            return status;
        break;
  
    case 0xe0 /*M_APP0*/:
    case 0xee /*M_APP14*/:
        if ((status = process_application_marker(in_buffer)) != OK)
            return status;
        break;

    case 0xfe/*M_COM*/:
      if ((status = skip_bytes_in_input_buffer(in_buffer)) != OK)
          return status;
      break;
    
    /* these are all parameterless */
    case 0xd0 /*M_RST0*/:
    case 0xd1 /*M_RST1*/:
    case 0xd2 /*M_RST2*/:
    case 0xd3 /*M_RST3*/:
    case 0xd4 /*M_RST4*/:
    case 0xd5 /*M_RST5*/:
    case 0xd6 /*M_RST6*/:
    case 0xd7 /*M_RST7*/:
    case 0x01/*M_TEM*/:
      /* The marker is Processed...so go ahead */
      break;

     /* Ignore DNL Marker */
    case 0xdc /*M_DNL*/:
      if ((status = skip_bytes_in_input_buffer(in_buffer)) != OK)
        return status;
      break;

    default:            /* must be DHP, EXP, JPGn, or RESn */
      /* For now, we treat the reserved markers as fatal errors since they are
       * likely to be used to signal incompatible JPEG Part 3 extensions.
       * Once the JPEG 3 version-number marker is well defined, this code
       * ought to change!
       */
       return STATUS_JPEG_INPUT_IMAGE_INVALID;
       break;
    }

    /* Successfully processed marker, so reset state variable */
    unread_marker = 0;

    } /* end loop */

    return OK;
}

#endif
