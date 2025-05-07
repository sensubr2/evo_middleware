/* stgetlin.c.c */
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*              
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  stgetlin.c
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |16/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |18/03/96|K Weatherhead SSL|OBS7529 speed up bitmap decoding.
* |21/03/96|K Weatherhead SSL|OBS7535 do not include I186L.h if ucos.h used.
* |25/03/96|K Weatherhead SSL|OBS7539 return number of pixels not no of bits.
* |01/04/96|K Weatherhead SSL|OBS7547 return status through GetLineFromBlock.
* |02/04/96|K Weatherhead SSL|OBS7548 remove segment storage buffer usage.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
* |16/04/96|K Weatherhead SSL|OBS7559 Use bitmap data twice if bottom field=0
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   HAYESA  $$Date:   20 Jul 1999 14:06:36  $
*
****************************************************************************/

#include <string.h>
#include "type.h"  
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"       
#include "stadtob.h"
#include "ststoutl.h"
#include "stbmrle.h"

static USHORT top_field_length;   /* Length of the top field */
static USHORT bottom_field_length;/* Length of the bottom field */
static USHORT bytes_processed;    /* Number of bytes we've processed so far */
static USHORT process_origin;     /* Bytes extracted before we start .. */
                                  /* .. extracting bitmap data */
static UBYTE  map_2to4[2];
static UBYTE  map_2to8[4];
static UBYTE  map_4to8[16];

/***************************************************************************
 *
 * Function Name: OBGetLineFromBlock
 * 
 * Description: Gets a line of pixel data from the data store and decodes it
 *              This function is used exclusively by OBGetNextLine 
 *
 ***************************************************************************/

STATUS OBGetLineFromBlock(DATAPTR io_ptr_line_of_data,
                          USHORT  bits_per_pixel,
                          USHORT  *line_number,
                          USHORT  *o_output_length,
                          BOOLEAN *double_line_data,
                          BOOLEAN first_line_flag)
{
   STATUS status;               /* status returned by the function */
   UBYTE  data_type;            /* stores the data_type field */
   USHORT output_length  = 0;   /*used in call to conversion functions */
   UBYTE  *ptr_2TO4MAP   = NULL,/* pointers to clut conversion maps */
          *ptr_2TO8MAP   = NULL,
          *ptr_4TO8MAP   = NULL;

   if (first_line_flag)
   {
      /*beginning of the block, so top field data block length */
      /* and bottom field data block length need to be         */
      /* extracted                                             */
      StreamExtract16(16, &top_field_length);
      StreamExtract16(16, &bottom_field_length);
      bytes_processed = 0;
      process_origin = (USHORT) (StreamProcessedSoFar() / 8);
      *line_number = 0;

      /* if there is no bottom field use top field data for bottom field */
      if (bottom_field_length == 0)
      {
         *double_line_data = TRUE;
      }
      else
      {
         *double_line_data = FALSE;
      }
   }
   else
   {
      *line_number += 2;
   }

   /* top and bottom fields in a bitmap are interleaved, so when */
   /* top field data block has been exhausted, start the line    */
   /* numbering from 1 (then 3,5,7 etc )                         */  
   if (bytes_processed == top_field_length)
   {                                                   
      *line_number = 1;
   }
   /* If finished data set status */      
   if (bytes_processed == (top_field_length + bottom_field_length))
   {
      status = EST_OB_END_OF_DATA;
   }
   else
   {
      /* extract the data_type field in the pixel data sub-block */
      StreamExtract08(8, &data_type);
   
      /* data_type can be either end_of_line,2,4,8 bit string,2-4,2-8,4-8 map */
      /* 0xF0 0x10 0x11 0x12 0x20 0x21 0x22 (refer to DVB Subtitles spec)     */
   
      status = OK;
   }

   while ((status    == OK)   &&
          (data_type != 0xF0)   ) /* 0xF0 indicates the end of a line */
   {                                 
      pixel_conversion_buffer_offset   = 0;
      pixel_conversion_buffer_odd_bits = 0;
      
      if (data_type == 0x10)/*2bit/pixel string*/
      {                                
         /* grab the next run of pixels or rle blocks */
         /* rle converted into the pixel_conversion_buffer */
         status = RLEDecode2bit(pixel_conversion_buffer,
                                GC_SUB_OB_BUFFER_SIZE,
                                &output_length);
                                
         if (status == OK)
         {
            pixel_run_buffer_odd_bits = 0;
            pixel_run_buffer_offset = 0;
            pixel_conversion_buffer_offset = (USHORT)(output_length/8);
            pixel_conversion_buffer_odd_bits = (USHORT)(output_length%8);

            /* stuff bits are added until the data is byte aligned, so these */
            /* need to be stripped                                           */
            StreamAlign( );
            
            OBNewConversion2Bit(bits_per_pixel,
                                ptr_2TO4MAP,
                                ptr_2TO8MAP);
         }
      }
      else if (data_type == 0x11) /* 4bit/pixel string */
      {             
         /* now rle convert the run */
         status = RLEDecode4bit(pixel_conversion_buffer,
                                GC_SUB_OB_BUFFER_SIZE,
                                &output_length);
                                       
         if (status == OK)
         {
            pixel_run_buffer_odd_bits = 0;
            pixel_run_buffer_offset = 0;
            pixel_conversion_buffer_offset = (USHORT)(output_length/8);
            pixel_conversion_buffer_odd_bits = (USHORT)(output_length%8);

            /* stuff bits are added until the data is byte aligned, so these */
            /* need to be stripped                                           */
            StreamAlign( );                               
          
            OBNewConversion4Bit(bits_per_pixel,
                                ptr_4TO8MAP);
         }
      }
      else if (data_type == 0x12)/*8bit/pixel string*/
      {
         /* grab the next run of pixels or rle blocks */
         status = RLEDecode8bit(pixel_conversion_buffer,
                                GC_SUB_OB_BUFFER_SIZE,
                                &output_length);
                                       
         if (status == OK)
         {
            pixel_run_buffer_odd_bits = 0;
            pixel_run_buffer_offset = 0;
            pixel_conversion_buffer_offset = (USHORT)(output_length/8);
            pixel_conversion_buffer_odd_bits = (USHORT)(output_length%8);
          
            OBNewConversion8Bit(bits_per_pixel);
         }
      }
      else if (data_type == 0x20)/*2-4 map table*/
      {                                             
         status = OBExtractMap(map_2to4, 2);
         ptr_2TO4MAP = &map_2to4[0];  
      }
      else if (data_type == 0x21)/*2-8 map table*/
      {
         status = OBExtractMap(map_2to8, 4);
         ptr_2TO8MAP = &map_2to8[0];  
      }
      else if (data_type == 0x22)/*4-8 map table*/
      {  
         status = OBExtractMap(map_4to8, 16);
         ptr_4TO8MAP = &map_4to8[0];  
      }
      else
      {
         status = EST_OB_UNKNOWN_DATA_TYPE;
      }
      StreamExtract08(8, &data_type);
   } /* end of while != 0xF0 loop */
                                               
   if (status == OK)
   {
      bytes_processed = 
         ((USHORT) (StreamProcessedSoFar() / 8)) - process_origin;

      /* copy the resulting line to the output */

      memcpy((void *)io_ptr_line_of_data,
             (void *)pixel_line_buffer,
             (size_t)(pixel_line_buffer_offset + 1));
             
      *o_output_length = pixel_line_buffer_offset * 8
                       + pixel_line_buffer_odd_bits;
                      
      /* this output length is in bits, so now has to be converted to pixels
      * depending on the target environment */
      *o_output_length /= bits_per_pixel;
                      
   }
   else
   {
      *o_output_length = 0;
   }
      
   pixel_line_buffer_offset         = 0;       
   pixel_line_buffer_odd_bits       = 0;
   pixel_run_buffer_offset          = 0;
   pixel_run_buffer_odd_bits        = 0;
   pixel_conversion_buffer_offset   = 0;
   pixel_conversion_buffer_odd_bits = 0;
   
   return status;
}
