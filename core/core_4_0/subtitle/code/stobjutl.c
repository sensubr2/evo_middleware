/* stobjutl.c */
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
*  Description         :  stobjutl.c
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |16/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |18/03/96|K Weatherhead SSL|OBS7529 renamed and added parameters
* |        |                 |        to three routines.
* |        |A McDowell    SSL|OBS7529 speeded up OBBitCopy.      
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7556 define maximum size of pixel buffer.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   ROSSB  $$Date:   Mar 24 1997 18:54:24  $
*
****************************************************************************/

#include <string.h>  
#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"       
#include "stadtob.h"
#include "ststoutl.h"
#include "stbmmap.h"                  

/*USHORT rle_conversion_buffer_offset = 0;
USHORT rle_conversion_buffer_odd_bits = 0;*/

/***************************************************************************
 *
 * Function Name: OBNewConversion2Bit
 *
 * Description: Used exclusively by OBGetLineFromBlock, and deals with the
 *              situation where there is no map table provided to convert a
 *              block of data, so the default is used.         
 *              copies the data into the pixel_line_buffer from the 
 *              pixel_conversion_buffer using the pixel_run_buffer as an
 *              intermediary.
 *
 ***************************************************************************/

void OBNewConversion2Bit(USHORT bits_per_pixel,
                         const UBYTE  *ptr_2TO4MAP,
                         const UBYTE  *ptr_2TO8MAP)
{
   USHORT output_length = 0;

   /*store the 2bit/pixel string and convert it */
   if (bits_per_pixel == 4)/************ Convert2To4Bit***********/
   {                                                       
      Convert2To4Bit(ptr_2TO4MAP,
                     pixel_conversion_buffer,
                     ((pixel_conversion_buffer_offset*8) 
                      + pixel_conversion_buffer_odd_bits),
                     pixel_run_buffer,
                     GC_MAX_LINE_LENGTH,
                     &output_length);                  

      pixel_run_buffer_offset = (USHORT)(output_length/8);
      pixel_run_buffer_odd_bits = (USHORT)(output_length%8);
               
      OBBitCopy(pixel_run_buffer,
                &pixel_run_buffer_offset,
                &pixel_run_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
      pixel_run_buffer_offset          = 0;
      pixel_run_buffer_odd_bits        = 0;
      pixel_conversion_buffer_offset   = 0;
      pixel_conversion_buffer_odd_bits = 0;
   }
   else if (bits_per_pixel == 8) /*********** Convert2To8Bit ***********/
   {           
      Convert2To8Bit(ptr_2TO8MAP,
                     pixel_conversion_buffer,
                     ((pixel_conversion_buffer_offset*8) 
                      + pixel_conversion_buffer_odd_bits),
                     pixel_run_buffer,
                     GC_MAX_LINE_LENGTH,
                     &output_length);                  
               
      pixel_run_buffer_offset = (USHORT)(output_length/8);
      pixel_run_buffer_odd_bits = 0;
               
      OBBitCopy(pixel_run_buffer,
                &pixel_run_buffer_offset,
                &pixel_run_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
      pixel_run_buffer_offset          = 0;
      pixel_run_buffer_odd_bits        = 0;
      pixel_conversion_buffer_offset   = 0;
      pixel_conversion_buffer_odd_bits = 0;
   }                 
   else
   {   
      /* mapping 2 TO 2                                         */
      /* no mapping necessary, just copy the data to the buffer */
      /* copy pixel_run_buffer  of size pixel_run_buffer_size   */
      /* to pixel_line_buffer of size pixel_line_buffer_size    */
      OBBitCopy(pixel_conversion_buffer,
                &pixel_conversion_buffer_offset,
                &pixel_conversion_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
                           
      pixel_conversion_buffer_offset = 0;
      pixel_conversion_buffer_odd_bits = 0;
   }
}

/***************************************************************************
 *
 * Function Name: OBNewConversion4Bit
 *
 * Description: Used exclusively by OBGetLineFromBlock, and deals with the 
 *              situation where there is no map table provided to convert a
 *              block of data, so the default is used.                  
 *              Copies the data into the pixel_line_buffer from the   
 *              pixel_conversion_buffer using the pixel_run_buffer as an 
 *              intermediary.
 *                 
 * PARAMETERS:                        
 *    input USHORT   bits_per_pixel -  the bit resolution of the IRD
 *
 ***************************************************************************/

void OBNewConversion4Bit(USHORT bits_per_pixel,
                         const UBYTE  *ptr_4TO8MAP)
{
   USHORT    output_length = 0;
   
   if (bits_per_pixel == 2)/************ Convert4To2Bit***********/
   {                                                       
      Convert4To2Bit(pixel_conversion_buffer,
                     ((pixel_conversion_buffer_offset*8)
                      +pixel_conversion_buffer_odd_bits),
                     pixel_run_buffer,
                     GC_MAX_LINE_LENGTH,
                     &output_length);                  

      pixel_run_buffer_offset = (USHORT)(output_length/8);
      pixel_run_buffer_odd_bits = (USHORT)(output_length%8);
               
      OBBitCopy(pixel_run_buffer,
                &pixel_run_buffer_offset,
                &pixel_run_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
      pixel_run_buffer_offset          = 0;
      pixel_run_buffer_odd_bits        = 0;
      pixel_conversion_buffer_offset   = 0;
      pixel_conversion_buffer_odd_bits = 0;
   }
   else if (bits_per_pixel == 8) /*********** Convert4To8Bit ***********/
   {           
      Convert4To8Bit(ptr_4TO8MAP,
                     pixel_conversion_buffer,
                     ((pixel_conversion_buffer_offset*8)
                      +pixel_conversion_buffer_odd_bits),
                     pixel_run_buffer,
                     GC_MAX_LINE_LENGTH,
                     &output_length);        
               
      pixel_run_buffer_odd_bits = 0;
      pixel_run_buffer_offset = (USHORT)(output_length/8);
      OBBitCopy(pixel_run_buffer,
                &pixel_run_buffer_offset,
                &pixel_run_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
                           
      pixel_run_buffer_offset          = 0;
      pixel_run_buffer_odd_bits        = 0;
      pixel_conversion_buffer_offset   = 0;
      pixel_conversion_buffer_odd_bits = 0;                          

   }                 
   else
   {   
      /* mapping 4 TO 4                                         */
      /* no mapping necessary, just copy the data to the buffer */
      /* copy pixel_run_buffer  of size pixel_run_buffer_size   */
      /* to pixel_line_buffer of size pixel_line_buffer_size          */
      OBBitCopy(pixel_conversion_buffer,
                &pixel_conversion_buffer_offset,
                &pixel_conversion_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
                           
      pixel_conversion_buffer_offset = 0;
      pixel_conversion_buffer_odd_bits = 0;                
   }
}   

/***************************************************************************
 *
 * Function Name: OBNewConversion8Bit
 *
 * Description: Used exclusively by OBGetLineFromBlock, and deals with the
 *          situation where there is no map table provided to convert a
 *          block of data, so the default is used.
 *          Copies the data into the pixel_line_buffer from the
 *          pixel_conversion_buffer using the pixel_run_buffer as an
 *          intermediary.
 *
 ***************************************************************************/

void OBNewConversion8Bit(USHORT bits_per_pixel)
{
   USHORT   output_length = 0;
   
   if (bits_per_pixel == 4)/************ Convert8To4Bit***********/
   {                                                       
      Convert8To4Bit(pixel_conversion_buffer,
                     ((pixel_conversion_buffer_offset*8)
                      +pixel_conversion_buffer_odd_bits),
                     pixel_run_buffer,
                     GC_MAX_LINE_LENGTH,
                     &output_length);                  
               
      pixel_run_buffer_offset = (USHORT)(output_length/8);
      pixel_run_buffer_odd_bits = (USHORT)(output_length%8);
               
      OBBitCopy(pixel_run_buffer,
                &pixel_run_buffer_offset,
                &pixel_run_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
      pixel_run_buffer_offset          = 0;
      pixel_run_buffer_odd_bits        = 0;
      pixel_conversion_buffer_offset   = 0;
      pixel_conversion_buffer_odd_bits = 0;
   }
   else if (bits_per_pixel == 2) /*********** Convert8To2Bit ***********/
   {           
      Convert8To2Bit(pixel_conversion_buffer,
                     ((pixel_conversion_buffer_offset*8)
                      +pixel_conversion_buffer_odd_bits),
                     pixel_run_buffer,
                     GC_MAX_LINE_LENGTH,
                     &output_length);        
               
      pixel_run_buffer_odd_bits = 0;
      pixel_run_buffer_offset = (USHORT)(output_length/8);
      OBBitCopy(pixel_run_buffer,
                &pixel_run_buffer_offset,
                &pixel_run_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
                           
      pixel_run_buffer_offset          = 0;
      pixel_run_buffer_odd_bits        = 0;
      pixel_conversion_buffer_offset   = 0;
      pixel_conversion_buffer_odd_bits = 0;                          
   }                 
   else
   {   
      /* mapping 8 TO 8                                         */
      /* no mapping necessary, just copy the data to the buffer */
      /* copy pixel_run_buffer  of size pixel_run_buffer_size   */
      /* to pixel_line_buffer of size pixel_line_buffer_size          */
      OBBitCopy(pixel_conversion_buffer,
                &pixel_conversion_buffer_offset,
                &pixel_conversion_buffer_odd_bits,
                pixel_line_buffer,
                &pixel_line_buffer_offset,
                &pixel_line_buffer_odd_bits);
                           
      pixel_conversion_buffer_offset = 0;
      pixel_conversion_buffer_odd_bits = 0;
   }
}

/****************************************************************************
 * Function:   OBExtractMap
 *
 * Description: extracts the some bits from the stream which make up a
 *              map table
 *
 *
 ***************************************************************************/
STATUS OBExtractMap(UBYTE *map, USHORT size)
{                                   
   UBYTE  byte1 = 0x00;
   USHORT i;
   
   for (i=0; i<size; i++)
   {
      StreamExtract08(8, &byte1);
      map [i] = byte1;
   }                
   return OK;
}

/***************************************************************************
 *
 * Function Name: OBBitCopy
 *
 * Description: This function is for copying bits from one buffer into
 *              another buffer where data is not byte-aligned
 *              where a memcpy will not suffice.
 *              May access data one byte past the end of the input data                    
 *              We do all this on a chunk size of one byte. On a 68000, but
 *              NOT on an 8x86 (because of byte order within word) we could
 *              get more speed at the cost of more complexity by working on
 *              a chunk size of one word.
 *
 ***************************************************************************/

void OBBitCopy(UBYTE  *input_buffer,
               USHORT *input_buffer_offset,
               USHORT *input_buffer_odd_bits,
               UBYTE  *output_buffer,
               USHORT *output_buffer_offset,
               USHORT *output_buffer_odd_bits)
{
   UINT inbytes = *input_buffer_offset;      /* Local copy of # of bytes to move */
   UINT inoff = 0;                           /* Byte offset into input buffer */
   UINT inbits = *input_buffer_odd_bits;     /* Local copy of # of bits to move  */
   UINT inbitoff = 0;                        /* Bit offset into input buffer */
   UINT outoff = *output_buffer_offset;      /* Local copy of target offset in bytes */
   UINT outbitoff = *output_buffer_odd_bits; /* Local copy of target offset in bits */
   UINT firstbits;                           /* First chunk is this many bits long */
   
   
   /* First do all bits up to the end of the first output byte */
   firstbits = inbits + (inbytes << 3);      /* Bits wanted */
   if (firstbits > (8 - outbitoff))            /* but only room for this many */
      firstbits = 8 - outbitoff;                                              
   if (firstbits == 8)                       /* do this as part of main move */
      firstbits = 0;                                                         
   if (firstbits > 0)
   {
      /* Mark the bits we want to modify */   
      UBYTE mask = 0xff << (8 - firstbits);
      mask = mask >> outbitoff;
      output_buffer[outoff] = (output_buffer[outoff] & ~mask) +
                              ((input_buffer[inoff] >> outbitoff) & mask);          
      outbitoff += firstbits;
      outoff += outbitoff >> 3;
      outbitoff &= 7;
      /* inbitoff was 0 before this */
      inbitoff = firstbits;
      if (firstbits > inbits)
      {
        inbits = 8 + inbits - firstbits;
        inbytes--;
      }
      else
      {
        inbits -= firstbits;
      }
   }                                             
   /* Now handle all the whole bytes of output */
   if (inbytes > 0)
   {
      if (inbitoff == 0)
      {  /* We can do this with memcpy */
         memcpy(&output_buffer[outoff], &input_buffer[inoff], inbytes);
      }
      else
      { 
         UBYTE byte1, byte2;        /* two bytes of input containing bits we want */
         UBYTE *target = &output_buffer[outoff];
         UBYTE *src = &input_buffer[inoff];
         UINT  s2 = 8 - inbitoff;    /* shift for second byte */
         UINT  i; /* loop counter */
         byte1 = *src++;
         for (i=0; i < inbytes; i++)
         {  /* Work out what one byte of output buffer should be and put it in place */
            byte2 = *src++;
            *target++ = (byte1 << inbitoff) + (byte2 >> s2);
            byte1 = byte2;
         }
      }
   }
   outoff += inbytes;
   inoff += inbytes;
   if (inbits > 0)
   {  /* Handle last partial word */
      /* get input data aligned */
      UBYTE data = (input_buffer[inoff] << inbitoff) + (input_buffer[inoff+1] >> (8 - inbitoff));
      UBYTE mask = 0xff << (8 - inbits); /* We want to alter these bits of the output byte */
      output_buffer[outoff] = (output_buffer[outoff] & ~mask) + (data & mask);           
      outbitoff = inbits;
   }
   /* Update arguments passed by address */
   *output_buffer_offset = outoff;
   *output_buffer_odd_bits = outbitoff;
  /* *input_buffer_offset = 0;
   *input_buffer_odd_bits = 0;   */
}

/***************************************************************************/
