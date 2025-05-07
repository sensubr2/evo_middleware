/* stbmrle.c */ 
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
*  Description         :  stbmrle.c Converts Run Length Encoded bitmaps into
*                      :  strings of colour codes.
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |22/03/96|A.G.McDowell  SSL|crf7529 various modifications for speed.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   ROSSB  $$Date:   Jun 12 1997 14:19:42  $
*
****************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"
#include "stbmrle.h"

#ifdef TRACE_OUTPUT                               
#include <stdio.h>
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif            

/* Global data to access data stream */
extern ULONG stream_ptr;
extern ULONG stream_limit;
extern ULONG stream_bit;
extern ULONG  stream_processed_length;
extern ULONG  stream_length;
extern UBYTE *storage_buffer;


#define NEW
#ifdef NEW
/* Macro to extract eight bits of input data from the input stream set up by an
   earlier call to StreamInitialise().
   This extract macro relies on the stream_ stuff being made global (was static).
   It is a macro to avoid subroutine-call overhead and hopefully keep stuff in
   registers between successive calls. It doesn't cope with either chunks crossing
   bytes or running out of input, so we check for those inside RLEDecode8bit */
   
/* This could be streamlined further by getting rid of stream_processed_length
   completely and working it out from stream_bit and stream_ptr on demand */  
   
#define STREAM_EXTRACT_08(output)\
{\
   output = storage_buffer[stream_ptr++];\
   stream_processed_length += 8;\
   if (stream_ptr >= stream_limit)\
   {\
      stream_ptr = 0;\
   }\
}    
#else
/* Macro to extract two bits of input data from the input stream set up by an
   earlier call to StreamInitialise().
   This extract macro relies on the stream_ stuff being made global (was static).
   It is a macro to avoid subroutine-call overhead and hopefully keep stuff in
   registers between successive calls. It doesn't cope with either streams on odd
   bits or running out of input, so we check for those inside RLEDecode2bit */
   
/* This has been streamlined further by getting rid of stream_processed_length
   completely and working it out again before we exit */
   
#define STREAM_EXTRACT_02(output)\
{\
    output = (*bufptr >> (6 - stream_bit)) & 3;\
    stream_bit += 2;\
    bufptr += stream_bit >> 3;\
    stream_bit &= 7;\
}
 #endif
  


/****************************************************************************
 *
 * Function Name: RLEDecode2bit : decodes RLE encoded 2 bit pixel codes
 * 
 * Description: extracts each successive 2 bit code from the data. Using this
 *          code, sets certain number of pixels to a colour. The output data
 *          consists of the 2 bit colour value repeated pixel_num times.
 *          The first value will be in the MSB position of the output byte.
 *          For streams of input data, the output for the next decoded value
 *          will be added where the previous codes output left off.
 * 
 * Inputs:  
 *          ptr_output_buffer : pointer to output buffer.
 *          buffer_length : length of output buffer in bytes.  
 *
 * Outputs: ptr_output_length : the number of output bits.  
 *       
 * Returns: status flag. This could be either OK, ERROR
 *
 ***************************************************************************/

/* Structure of 2 bit/pixel code string
 * 01                         one pixel in colour 1
 * 10                         one pixel in colour 2
 * 11                         one pixel in colour 3
 * 00 01                      one pixel in colour 0
 * 00 00 01                   two pixels in colour 0
 * 00 1L LL CC                L pixels (3 - 10) in colour C
 * 00 00 10 LL LL CC          L pixels (12 - 27) in colour C
 * 00 00 11 LL LL LL LL CC    L pixels (29 - 284) in colour C
 * 00 00 00                   end of 2 bit/pixel code string
 */
 
/* We provide here two variants of RLEDecode2Bit. The table-driven version
can decode up to 4 single-pixel runs with one byte lookup and should be
noticably faster when the data contains many short runs. It may be fractionally
slower for easy cases where the data consists of a few long runs, and it is
probably more opaque, so I retain the old version, which uses a switch
statement. #define TLU here to switch on the table-lookup code */
               
#define TLU
#ifdef TLU 
/* Table for RLEDecode2bit control. Format is
<3 bits consume> <4 bits run length> <1 bit type>
where type = 0 =>
  3 bits consume are number of dibits to consume from input
  4 bits run length are number of valid pixels to put in output
value = 1 =>
  Run length 12-27 stuff
value = 3 =>
  Run length 29-284 stuff
value = 5 =>
  End marker
*/                      
#define C(x) (x*32)
#define R(x) (x*2)

static UBYTE control_table[256] =
{                      
  /* 00 00 00 xx is end marker */
  5, 5, 5, 5,
  /* 00 00 01 xx is 2 pixels in colour 0, consume 3
     If xx is not 0 we can consume it as well and consume 4,
     producing a run of length 3 */
  C(3)+R(2), C(4)+R(3), C(4)+R(3), C(4)+R(3),
  /* 00 00 10 xx marks 12-27 stuff */
  1, 1, 1, 1,
  /* 00 00 11 xx marks 29-284 stuff */
  3, 3, 3, 3,
  /* 00 01 xx xx marks 1 pixel in colour 0, consume 2
     xx not zero => handle that as well */
  C(2)+R(1), C(2)+R(1), C(2)+R(1), C(2)+R(1),
  C(3)+R(2), C(4)+R(3), C(4)+R(3), C(4)+R(3),
  C(3)+R(2), C(4)+R(3), C(4)+R(3), C(4)+R(3),
  C(3)+R(2), C(4)+R(3), C(4)+R(3), C(4)+R(3),
  
  /* 00 1a bc de marks run length 3-10, then 2-bit pixel
     code. */
  C(4)+R(3), C(4)+R(3), C(4)+R(3), C(4)+R(3),
  C(4)+R(4), C(4)+R(4), C(4)+R(4), C(4)+R(4),
  C(4)+R(5), C(4)+R(5), C(4)+R(5), C(4)+R(5),
  C(4)+R(6), C(4)+R(6), C(4)+R(6), C(4)+R(6),
  C(4)+R(7), C(4)+R(7), C(4)+R(7), C(4)+R(7),
  C(4)+R(8), C(4)+R(8), C(4)+R(8), C(4)+R(8),
  C(4)+R(9), C(4)+R(9), C(4)+R(9), C(4)+R(9),
  C(4)+R(10), C(4)+R(10), C(4)+R(10), C(4)+R(10),
                                              
  /* Now handle as many single-pixel codes as we can */
  /* 01 xx xx xx marks one pixel, colour 1, shift by 2 */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 01 00 00 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 01 00 01 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 01 00 10 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 01 00 11 xx */           
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 01 01 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 01 01 xx */ 
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 01 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 01 11 xx */
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 01 10 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 10 01 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 10 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 10 11 xx */
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 01 11 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 11 01 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 11 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 01 11 11 xx */

  /* 10 xx xx xx marks one pixel, colour 2, shift by 2 */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 10 00 00 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 10 00 01 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 10 00 10 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 10 00 11 xx */           
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 10 01 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 01 01 xx */ 
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 01 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 01 11 xx */
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 10 10 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 10 01 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 10 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 10 11 xx */
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 10 11 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 11 01 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 11 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 10 11 11 xx */
 
  /* 11 xx xx xx marks one pixel, colour 3, shift by 2 */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 11 00 00 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 11 00 01 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 11 00 10 xx */
  C(1)+R(1), C(1)+R(1), C(1)+R(1), C(1)+R(1),  /* 11 00 11 xx */           
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 11 01 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 01 01 xx */ 
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 01 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 01 11 xx */
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 11 10 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 10 01 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 10 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 10 11 xx */
  
  C(2)+R(2), C(2)+R(2), C(2)+R(2), C(2)+R(2),  /* 11 11 00 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 11 01 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4),  /* 11 11 10 xx */
  C(3)+R(3), C(4)+R(4), C(4)+R(4), C(4)+R(4)   /* 11 11 11 xx */

}; 

static UBYTE colour_table[256] =
{                      
  /* 00 00 00 xx is end marker */
  0, 0, 0, 0,
  /* 00 00 01 xx is 2 pixels in colour 0, consume 3
     If xx is not 0 we can consume it as well and consume 4,
     producing a run of length 3 */
  0x00, 0x04, 0x08, 0x0c,
  /* 00 00 10 xx marks 12-27 stuff */
  0, 0, 0, 0,
  /* 00 00 11 xx marks 29-284 stuff */
  0, 0, 0, 0,
  /* 00 01 xx xx marks 1 pixel in colour 0, consume 2
     xx not zero => handle that as well */
  0x00, 0x00, 0x00, 0x00,
  0x10, 0x14, 0x18, 0x1c,
  0x20, 0x24, 0x28, 0x2c,
  0x30, 0x34, 0x38, 0x3c,
  
  /* 00 1a bc de marks run length 3-10, then 2-bit pixel
     code. */           
  0x00, 0x54, 0xa8, 0xfc, /* 3 */
  0x00, 0x55, 0xaa, 0xff, /* 4 and on solid colour */
  0x00, 0x55, 0xaa, 0xff, /* 5 */
  0x00, 0x55, 0xaa, 0xff, /* 6 */
  0x00, 0x55, 0xaa, 0xff, /* 7 */
  0x00, 0x55, 0xaa, 0xff, /* 8 */
  0x00, 0x55, 0xaa, 0xff, /* 9 */
  0x00, 0x55, 0xaa, 0xff, /* 10 */
                                              
  /* Now handle as many single-pixel codes as we can */
  /* 01 xx xx xx marks one pixel, colour 1, shift by 2 */
  0x40, 0x40, 0x40, 0x40,  /* 01 00 00 xx */
  0x40, 0x40, 0x40, 0x40,  /* 01 00 01 xx */
  0x40, 0x40, 0x40, 0x40,  /* 01 00 10 xx */
  0x40, 0x40, 0x40, 0x40,  /* 01 00 11 xx */           
  
  0x50, 0x50, 0x50, 0x50,  /* 01 01 00 xx */
  0x54, 0x55, 0x56, 0x57,  /* 01 01 01 xx */ 
  0x58, 0x59, 0x5a, 0x5b,  /* 01 01 10 xx */
  0x5c, 0x5d, 0x5e, 0x5f,  /* 01 01 11 xx */
  
  0x60, 0x60, 0x60, 0x60,  /* 01 10 00 xx */
  0x64, 0x65, 0x66, 0x67,  /* 01 10 01 xx */
  0x68, 0x69, 0x6a, 0x6b,  /* 01 10 10 xx */
  0x6c, 0x6d, 0x6e, 0x6f,  /* 01 10 11 xx */
  
  0x70, 0x70, 0x70, 0x70,  /* 01 11 00 xx */
  0x74, 0x75, 0x76, 0x77,  /* 01 11 01 xx */
  0x78, 0x79, 0x7a, 0x7b,  /* 01 11 10 xx */
  0x7c, 0x7d, 0x7e, 0x7f,  /* 01 11 11 xx */

  /* 10 xx xx xx marks one pixel, colour 2, shift by 2 */
  0x80, 0x80, 0x80, 0x80,  /* 10 00 00 xx */
  0x80, 0x80, 0x80, 0x80,  /* 10 00 01 xx */
  0x80, 0x80, 0x80, 0x80,  /* 10 00 10 xx */
  0x80, 0x80, 0x80, 0x80,  /* 10 00 11 xx */           
  
  0x90, 0x90, 0x90, 0x90,  /* 10 01 00 xx */
  0x94, 0x95, 0x96, 0x97,  /* 10 01 01 xx */ 
  0x98, 0x99, 0x9a, 0x9b,  /* 10 01 10 xx */
  0x9c, 0x9d, 0x9e, 0x9f,  /* 10 01 11 xx */
  
  0xa0, 0xa0, 0xa0, 0xa0,  /* 10 10 00 xx */
  0xa4, 0xa5, 0xa6, 0xa7,  /* 10 10 01 xx */
  0xa8, 0xa9, 0xaa, 0xab,  /* 10 10 10 xx */
  0xac, 0xad, 0xae, 0xaf,  /* 10 10 11 xx */
  
  0xb0, 0xb0, 0xb0, 0xb0,  /* 10 11 00 xx */
  0xb4, 0xb5, 0xb6, 0xb7,  /* 10 11 01 xx */
  0xb8, 0xb9, 0xba, 0xbb,  /* 10 11 10 xx */
  0xbc, 0xbd, 0xbe, 0xbf,  /* 10 11 11 xx */
  
 
  /* 11 xx xx xx marks one pixel, colour 3, shift by 2 */
  0xc0, 0xc0, 0xc0, 0xc0,  /* 11 00 00 xx */
  0xc0, 0xc0, 0xc0, 0xc0,  /* 11 00 01 xx */
  0xc0, 0xc0, 0xc0, 0xc0,  /* 11 00 10 xx */
  0xc0, 0xc0, 0xc0, 0xc0,  /* 11 00 11 xx */           
  
  0xd0, 0xd0, 0xd0, 0xd0,  /* 11 01 00 xx */
  0xd4, 0xd5, 0xd6, 0xd7,  /* 11 01 01 xx */ 
  0xd8, 0xd9, 0xda, 0xdb,  /* 11 01 10 xx */
  0xdc, 0xdd, 0xde, 0xdf,  /* 11 01 11 xx */
  
  0xe0, 0xe0, 0xe0, 0xe0,  /* 11 10 00 xx */
  0xe4, 0xe5, 0xe6, 0xe7,  /* 11 10 01 xx */
  0xe8, 0xe9, 0xea, 0xeb,  /* 11 10 10 xx */
  0xec, 0xed, 0xee, 0xef,  /* 11 10 11 xx */
  
  0xf0, 0xf0, 0xf0, 0xf0,  /* 11 11 00 xx */
  0xf4, 0xf5, 0xf6, 0xf7,  /* 11 11 01 xx */
  0xf8, 0xf9, 0xfa, 0xfb,  /* 11 11 10 xx */
  0xfc, 0xfd, 0xfe, 0xff,  /* 11 11 11 xx */
  

};        
#ifdef NEW
/* We actuall only use entries 2, 4 and 6 in this table but we have */
/* the whole table to reduce mathematics need to look value up */
static UBYTE left_mask [8] = {0x00, 
                              0x01, 
                              0x03, 
                              0x07,
                              0x0F,
                              0x1F,
                              0x3F,
                              0x7f};
#endif
#endif
   
STATUS RLEDecode2bit(UBYTE *ptr_output_buffer,
                     UINT  buffer_length,
                     UINT  *ptr_output_length)
{
   BOOLEAN end_of_code = FALSE; /* indicates progress through the code */
   STATUS  status = OK; /* status returned by the function */
   UINT    num_bits;            /* how many bits to fill with colour */
   UBYTE   colour;              /* colour to set the bits to */
   UINT    output_index = 0;    /* indexes the output data buffer pointer */
   UINT    trailing_bits = 0;   /* number of bits in any final partial byte */
   UBYTE   partial = 0;         /* partial byte held here */
#ifndef NEW
   UBYTE   *bufptr= &storage_buffer[stream_ptr]; /* Used in stream extraction */
   UBYTE   *bufpast= &storage_buffer[(stream_length+7)/8]; /* Beyond last byte in stream */
#endif
#ifdef TLU
   UINT    original_bits;       /* Length of original chunk of bits */ 
#ifdef NEW
   UBYTE b0;
   UBYTE b1 = 0;
   short left = 0;
#endif
#else
   UINT    buffer_bits = buffer_length * 8; /* Room for this many bits in buffer */
   UBYTE   new_code;            /* return value data from extract_2_bits */
   UBYTE   new_code2;           /* return value data from extract_2_bits */
   UBYTE   new_code3;           /* return value data from extract_2_bits */
   UBYTE   new_code4;           /* return value data from extract_2_bits */
   UBYTE   bit_three;           /* used to calculate of number of pixels */
#endif                            
   
   /* Check that stream_bit hasn't somehow got out of alignment */
#ifdef NEW
   if (stream_bit != 0)
#else
   if (stream_bit & 1)
#endif
   {
       end_of_code = TRUE;
       status = ERROR;
   }

#ifdef TLU
#ifdef NEW
   STREAM_EXTRACT_08(b0);
#endif
#endif
   
   while (end_of_code != TRUE)
   {                                                          
   
#ifndef TLU
/* Traditional */
      /* extract the first two bits of the next code string */
      STREAM_EXTRACT_02(new_code);      
      switch (new_code)  /* switch 1 */
      {
         case 0:       /* LEVEL 00 ...... Need more codes */
            STREAM_EXTRACT_02(new_code);
            switch (new_code)  /* switch 2 */
            {
               case 0:     /* LEVEL 00 00 .... Need more codes */
                  STREAM_EXTRACT_02(new_code);      
                  switch (new_code)  /* switch 3 */
                  {
                     case 0:  /* LEVEL 00 00 00 = end of code */
                        end_of_code = TRUE;
                        break;
                     case 1:/* LEVEL 00 00 01 = 2 pixels, colour 0 */
                        num_bits = 4;
                        colour = 0;
                        break;
                        /* LEVEL 00 00 10 = (12 - 27) pixels, colour C.
                         * The following 2 codes are number of pixels,
                         * third code is the colour value. */
                     case 2:                  
                           STREAM_EXTRACT_02(new_code);
                           STREAM_EXTRACT_02(new_code2);
                           /* code numbers are offset by 12 */
                           num_bits = new_code2 * 2 + 24 + (new_code * 8);
                           STREAM_EXTRACT_02(new_code);
                           colour = new_code;
                           break;
                        /* LEVEL 00 00 11 ..= (29-284) pixels, colour C */
                     case 3:  
                        /* the following 4 codes are number of pixels*/
                        /* fifth code is the colour value            */
                        STREAM_EXTRACT_02(new_code);
                        STREAM_EXTRACT_02(new_code2);
                        STREAM_EXTRACT_02(new_code3);
                        STREAM_EXTRACT_02(new_code4);
         /******************************************************************
          * calculate the total number of bits using the four 2-bit codes.
          * An offset of 58 is needed because the value 0 coresponds to 29
          * pixels and so on.
          ******************************************************************/
                        num_bits = 58 + (new_code  * 128)
                                      + (new_code2 *  32)
                                      + (new_code3 *   8)
                                      +  new_code4 *   2;
                        STREAM_EXTRACT_02(new_code);
                        colour = new_code;
                        break;
                     }  /* end of switch 3 */
   
                  break;   /* break from level 00 00.. case 0 */  
                  case 1:  /* LEVEL 00 01 = one pixel in colour 0 */
                     num_bits = 2;
                     colour = 0;
                     break;
                  /**********************************************************
                   * The following are both level 00 1L LL CC = (3 - 10)
                   * pixels, colour C.
                   * The pixel value is received as three bits. To calculate
                   * this, extract bit 1 of the current data and multiply by
                   * 4 to make it the MSB of the pixel num. Then get the next
                   * 2 bit code from the data stream and add. An offset of 3
                   * is also required as a value of 0 received corresponds to
                   * 3 pixels. We want # of bits, so twice this.
                   *********************************************************/
                  case 2:
                  case 3:
                     bit_three = (new_code - 2) * 8;
                     STREAM_EXTRACT_02(new_code);
                     num_bits = new_code * 2 + bit_three + 6;
                     /* next code is the colour value */
                     STREAM_EXTRACT_02(new_code);
                     colour = new_code;
                  break;  /* end of level 00 1L LL CC */
               }   
               break;   /* end of switch 2 (LEVEL 00 ... case 0) */
            case 1:  /* LEVEL 01 = one pixel in colour 1 */
               num_bits = 2;
               colour = 1;
               break;
            case 2:     /* LEVEL 10 = one pixel in colour 2 */
               num_bits = 2;
               colour = 2;
               break;
            case 3:     /* LEVEL 11 = one pixel in colour 3 */
               num_bits = 2;
               colour = 3;
               break;
         } /* end of switch one */
 
 #else 
 
         {  /* table - driven extract routine */
            USHORT control;
#ifndef NEW
            UINT move;
            UBYTE extract;
            UBYTE b0 = bufptr[0];
            UBYTE b1 = bufptr[1];
            
            extract = (b0 << stream_bit) + (b1 >> (8 - stream_bit));
            control = control_table[extract];
            colour  = colour_table[extract]; 
#else
            short move;

            control = control_table[b0];
            colour  = colour_table[b0]; 
#endif
            /* printf("Byte %02x control %02x colour %02x\n", extract, control, colour); */
            if ((control & 1) == 0)
            {  /* Control has all the info we need. This handles short bursts,
                  possibly more than one */
               num_bits = control & 0x1e;
               move = (control >> 4) & 0xe;
            }                        
            else if (control == 1)
            {  /* run length from range 12-27 */
#ifndef NEW
               UBYTE b2 = bufptr[2];
               UBYTE extend = (b1 << stream_bit) + (b2 >> (8 - stream_bit));
               num_bits = ((extract & 3) << 3) + ((extend >> 5) & 6) + 24;
               colour = extend & 0x30;
               move = 12;
#else
               num_bits = (b0 & 3) << 3;
               b0 = b1 << (8 - left);
               STREAM_EXTRACT_08(b1);
               if (left != 0)
               {
                  b0 += (b1 >> (left));
                  b1 &= left_mask[left];
/*                  b1 = ((b1 << (8 - left)) & 0xff) >> (8 - left);*/
               }
               else
               {
                  b0 = b1;
                  b1 = 0;
               }
               num_bits += ((b0 >> 5) & 0x06) + 24;
               colour = b0 & 0x30;
               move = 4;
#endif
               colour += colour << 2;
               colour += colour >> 4;
            }              
            else if (control == 3)
            {  /* run length from range 29 - 284 */   
#ifndef NEW
               UBYTE b2 = bufptr[2];                        
               UBYTE extend = (b1 << stream_bit) + (b2 >> (8 - stream_bit));
               num_bits = ((extract & 3) << 7) + ((extend >> 1) & 0x7e) + 58;
               colour = extend & 3;
               move = 16;
#else
               num_bits = (b0 & 3) << 7;
               b0 = b1 << (8 - left);
               STREAM_EXTRACT_08(b1);
               if (left != 0)
               {
                  b0 += (b1 >> (left));
                  b1 &= left_mask[left];
/*                  b1 = ((b1 << (8 - left)) & 0xff) >> (8 - left);*/
               }
               else
               {
                  b0 = b1;
                  b1 = 0;
               }
               num_bits += ((b0 >> 1) & 0x7e) + 58;
               colour = b0 & 0x03;
               move = 8;
#endif
               colour += colour << 2;
               colour += colour << 4;
            }           
            else
            {  /* End Marker */
               num_bits = 0;
               colour = 0;
               end_of_code = TRUE;
               move = 6;
            }                                                     
            /* printf("Stream bit %d bufptr %lx move %d\n",stream_bit,bufptr,move); */
#ifdef NEW
            if (end_of_code == FALSE)
            {
               if (left > move)
               {
                  b0 = (b0 << move) + (b1 >> (left - move));
               }
               else
               {
                  b0 = (b0 << move) + (b1 << (move - left));
               }
               left -= move;
               if (left < 0)
               {
                  if ((left == -2) &&
                      (b0 == 0)      )
                  {
                     b1 = 0;
                  }
                  else
                  {
                     STREAM_EXTRACT_08(b1);
                  }
                  left += 8;
                  if (left != 0)
                  {
                     b0 += (b1 >> (left));
                     b1 &= left_mask[left];
/*                     b1 = ((b1 << (8 - left)) & 0xff) >> (8 - left);*/
                  }
                  else
                  {
                     b0 = b1;
                     b1 = 0;
                  }
               }
               else if (left == 0)
               {
                  b1 = 0;
               }
               else
               {
                  b1 &= left_mask[left];
/*                  b1 = ((b1 << (8 - left)) & 0xff) >> (8 - left);*/
               }
            }
#else
            stream_bit += move;
            bufptr += stream_bit >> 3;
            stream_bit &= 7;
#endif
         }
#endif
         /* printf("Run length %d bits colour %02x\n",num_bits,colour); */
         /* Check after the fact to see if we have read more data than was
            actually there */
#ifdef NEW
         if (stream_processed_length >= stream_length)
#else
         if(bufptr > bufpast)
#endif
         {
   /*         printf("Processed %d of %d bits\n",stream_processed_length, stream_length); */
            end_of_code = TRUE;
            status= ERROR;
         }
         
/************************************************************************
 * Data is output as a 2-bit colour value. There are num_bits valid in
 * the current run, present in variable colour. This may be multicoloured
 * if the TLU switch is on and num_bits <= 8
 ************************************************************************/
 
         if (end_of_code == FALSE)
         {
            
            /* make sure there is still space in the output buffer 
             * to write data to */
#ifdef NEW
            if(output_index < buffer_length)
#else
            if(bufptr < bufpast)
#endif
            {             
#ifndef TLU      
               UBYTE solid; /* One byte of solid colour */
#endif
               UINT first_bits; /* Bits needed to finish current byte */
               UINT middle_bytes; /* Number of bytes of solid colour */                     
#ifdef TLU
               original_bits = num_bits;
#else
               solid = colour + (colour << 2);
               solid = solid + (solid << 4);
#endif
               first_bits = num_bits;
               if (first_bits > (UINT) (8 - trailing_bits))
                  first_bits = 8 - trailing_bits;
               if(first_bits > 0)
               {  /* Finish off partial byte */
#ifndef TLU              
                  UBYTE mask1;
                  /* Mark bits now valid in partial byte */
                  mask1 = 0xff << (8 - trailing_bits - first_bits);
                  partial += (solid >> trailing_bits) & mask1;
#else                                         
                  /* printf("Trailing %d partial %02x\n",trailing_bits,partial); */
                  partial += colour >> trailing_bits;                  
#endif
                  num_bits -= first_bits;
                  trailing_bits += first_bits;  
                  if(trailing_bits & ~7)
                  {
                    /* printf("Write byte %d\n",output_index); */
                    ptr_output_buffer[output_index++] = partial;
                    partial = 0;
                  }
                  trailing_bits &= 7;                                               
               }
               middle_bytes = num_bits >> 3;
               if (middle_bytes)
               {
#ifdef TLU
                  /* On the (Pentium) host at least, it IS faster to call memset
                     than to have an in-line for loop */
                  memset(&ptr_output_buffer[output_index],colour,middle_bytes);
#else                  
                  memset(&ptr_output_buffer[output_index],solid,middle_bytes);
#endif          
                  output_index += middle_bytes;
                  num_bits &= 7;
               }
               if (num_bits > 0)
               {  /* end with partial byte */ 
#ifdef TLU
                  if (original_bits > 8)
                  {  /* came from stream of solid colour */
                     partial = colour << (8 - num_bits);
                  }
                  else
                  {  /* Came from possibly multicoloured chunk, of which first_bits
                        have been used */
                     partial = colour << first_bits;
                  }
#else
                  partial = solid << (8 - num_bits);
#endif             
                  trailing_bits = num_bits;
               }
            }
            else /* no more space available in the buffer. Exit with error */
            {
 /*              printf("No output space output_bits=%d num_pixels=%d buffer_length=%d\n",
                   output_bits, num_pixels, buffer_length);     */
               end_of_code = TRUE;
               status = ERROR;
            }
         } /* end of if (end_of_code == FALSE) */
      } /* end of main while loop */                 

   if (trailing_bits)
   {  /* flush partial */
      ptr_output_buffer[output_index] = partial;
   }
   
   *ptr_output_length = output_index * 8 + trailing_bits; /* set output data length in bits */
#ifndef NEW
   /* Fix up stream stuff */
   stream_ptr = (USHORT) (bufptr - storage_buffer);
   stream_processed_length = stream_ptr * 8 + stream_bit;
#endif
   return (status);
}

/* Macro to extract four bits of input data from the input stream set up by an
   earlier call to StreamInitialise().
   This extract macro relies on the stream_ stuff being made global (was static).
   It is a macro to avoid subroutine-call overhead and hopefully keep stuff in
   registers between successive calls. It doesn't cope with either chunks crossing
   bytes or running out of input, so we check for those inside RLEDecode4bit */
   
/* This could be streamlined further by getting rid of stream_processed_length
   completely and working it out from stream_bit and stream_ptr on demand */                  
                                            
#ifdef NEW
static BOOLEAN get=TRUE;
static UBYTE se04byte;
#define STREAM_EXTRACT_04(output)\
{\
   if (get == TRUE)\
   {\
      STREAM_EXTRACT_08(se04byte);\
      output = se04byte >> 4;\
      get=FALSE;\
   }\
   else\
   {\
      output = se04byte & 0x0f;\
      get=TRUE;\
   }\
}
/*   stream_processed_length += 4;\*/
/*   output = (storage_buffer[stream_ptr] >> (4 - stream_bit)) & 0xf;\*/
/*   stream_bit += 4;\*/
/*   stream_ptr += stream_bit >> 3;\*/
/*   stream_bit &= 7;\*/
/*   if (stream_ptr >= stream_limit)\*/
/*   {\*/
/*      stream_ptr = 0;\*/
/*   }\*/
#else
#define STREAM_EXTRACT_04(output)\
{\
   stream_processed_length += 4;\
   output = (storage_buffer[stream_ptr] >> (4 - stream_bit)) & 0xf;\
   stream_bit += 4;\
   stream_ptr += stream_bit >> 3;\
   stream_bit &= 7;\
}
#endif
                        
/****************************************************************************
 *                        
 * Function Name: RLEDecode4bit : decodes RLE encoded 4 bit pixel codes
 * 
 * Description: extracts each successive 4 bit code from the data. Using this
 *          code, sets certain number of pixels to a colour. For the number
 *          of pixels to set, 4 bits of the output buffer will be set to the
 *          colour value.
 * 
 * Inputs:  ptr_output_buffer : pointer to output buffer.
 *          buffer_length : length of output buffer in bytes.  
 *
 * Outputs: ptr_output_length : the number of output bits.  
 *
 * Returns: status flag. This could be either OK, ERROR
 *
 ***************************************************************************/

/* Structure of 4 bit/pixel code string 
 * 0001                       one pixel in colour 1
 * ||||                        |   |     |      |  |
 * 1111                       one pixel in colour 15
 * 0000 1100                  one pixel in colour 0
 * 0000 1101                  two pixels in colour 0
 * 0000 0LLL                  L pixels (3 - 9) in colour 0 (L > 0)
 * 0000 10LL CCCC             L pixels (4 - 7) in colour C
 * 0000 1110 LLLL CCCC        L pixels (9 - 24) in colour C
 * 0000 1111 LLLL LLLL CCCC   L pixels (25 - 280) in colour C
 * 0000 0000                  end of 4 bit/pixel code string
 */
       
STATUS RLEDecode4bit(UBYTE *ptr_output_buffer,
                     UINT  buffer_length,
                     UINT  *ptr_output_length)
{
   BOOLEAN end_of_code = FALSE;/* indicates the end of the data string */
   STATUS status = OK; /* function return value */   
   UINT num_pixels = 0;            /* pixels to set to the colour value */
   UBYTE colour = 0;               /* the colour to set the output code to */
   UBYTE new_code;             /* the current code to be decoded */
   UBYTE new_code2;            /* the current code to be decoded */
   UINT output_index = 0;      /* indexes the output data buffer pointer */
   UINT trailing_pixels = 0;   /* number of pixels in any final partial byte */
   UINT output_bits = 0;       /* number of bits in the output data */
   
#ifdef NEW
   get = TRUE;
#endif
   /* Check that stream_bit hasn't somehow got out of alignment */
#ifdef NEW
   if (stream_bit != 0)
#else
   if (stream_bit & 3)
#endif
   {
       end_of_code = TRUE;
       status = ERROR;
   }
                    
   while (end_of_code != TRUE)
   {  
      /* extract the first two bits of the code */
      STREAM_EXTRACT_04(new_code);
      switch (new_code)
      {
         case 0:  /* LEVEL 0000 ..... - NEED MORE CODES */
            STREAM_EXTRACT_04(new_code);
            switch (new_code)
            {
               case 0:  /* LEVEL 0000 0000 - END OF CODE */
                  end_of_code = TRUE;
                  status = OK;
                  break;
               /*********************************************************
                * The following are all LEVELS 0000 0LLL - L pixels (3-9)
                * in colour 0 (L > 0).
                * Need to offset the codes so that a value of 1 = 3 etc.
                * This requires the value of 2
                 to be added to the decoded
                * LLL values  
                *********************************************************/
               case 1:    
               case 2:
               case 3:
               case 4:
               case 5: 
               case 6:
               case 7:
                  num_pixels = new_code + 2;
                  colour = 0;
                  break;
               /*********************************************************
                * The following are all level 0000 10LL CCCC - L pixels
                * (4 - 7) in colour C. An offset is needed so that a 
                * value of LL = 0 = 4 pixels.
                *********************************************************/
               case 8:       
               case 9:
               case 10:
               case 11:  
                  num_pixels = new_code - 4;
                  /* get the next code to obtain the C colour value */
                  STREAM_EXTRACT_04(new_code);
                  colour = new_code;
                  break;
               case 12: /* LEVEL 0000 1100 - one pixel colour 0 */
                  num_pixels = 1;
                  colour = 0;
                  break;
               case 13: /* LEVEL 0000 1101 - 2 pixels colour 0 */
                  num_pixels = 2;
                  colour = 0;
                  break;
      /********************************************************************
       * LEVEL 0000 1110 LLLL CCCC - L pixels (9-24), colour C. The next 
       * code gives the number of pixels (LLLL). This code needs to be 
       * offset by 9 so that value LLLL = 0 is equivalent to 9 pixels.
       * The second code gives the colour CCCC value. 
       ********************************************************************/
               case 14:
                  STREAM_EXTRACT_04(new_code);
                  num_pixels = new_code + 9;
                  STREAM_EXTRACT_04(new_code);
                  colour = new_code;
                  break;
      /********************************************************************
       * LEVEL 0000 1111 LLLL LLLL CCCC - L PIXELS (25-280), colour C. An 
       * offset is needed so that (LLLL LLLL)=0 is equivalent to 25 pixels. 
       ********************************************************************/
               case 15:
                  STREAM_EXTRACT_04(new_code);
                  STREAM_EXTRACT_04(new_code2);
                  num_pixels = (new_code * 16) + new_code2 + 25;
                  STREAM_EXTRACT_04(new_code);
                  colour = new_code;
                  break;

      /********************************************************************
       * Should never realy get here
       ********************************************************************/
               default:
                  end_of_code = TRUE;
                  status = ERROR;
                  break;
            }
            break;
      /* LEVEL 0001 TO 1111. The code gives the colour value for 1 pixel. */
         default: 
            num_pixels = 1;
            colour = new_code;
            break;
      }  
         
      /* Check after the fact to see if we have read more data than was
         actually there */
      if(stream_processed_length > stream_length)
      {
          end_of_code = TRUE;
          status = ERROR;
      }

      if (end_of_code == FALSE)
      {            
         /* make sure there is still space in the output buffer to write 
          * data to */
         if ((output_bits + num_pixels * 4) <= (buffer_length * 8))
         {                                                         
            UBYTE solid; /* One byte of solid colour */
            UINT first_pixels; /* Pixels needed to finish current byte */
            UINT middle_bytes; /* Number of bytes of solid colour */
            output_bits += num_pixels * 4;
            solid = colour + (colour << 4);
            first_pixels = num_pixels;
            if (first_pixels > (UINT) (2 - trailing_pixels))
               first_pixels = 2 - trailing_pixels;
            if (first_pixels == 2) /* Might as well treat full byte as in middle region */
               first_pixels = 0;
            if (first_pixels > 0)
            {  /* Finish off partial byte */
               UBYTE mask1, mask2;
               /* Mask bits we might want to zap */
               mask1 = 0xff >> (trailing_pixels * 4);
               /* Add zeros for unused bits off end */
               mask2 = 0xff << (8 - (trailing_pixels + first_pixels) * 4); 
               ptr_output_buffer[output_index] = 
                  ((solid & mask1) + (ptr_output_buffer[output_index] & ~mask1)) & mask2;
               num_pixels -= first_pixels;
               trailing_pixels += first_pixels;
               output_index += trailing_pixels >> 1;
               trailing_pixels &= 1;
            }                 
            middle_bytes = num_pixels >> 1;
            if (middle_bytes)
            {
               memset(&ptr_output_buffer[output_index],solid,middle_bytes);
               output_index += middle_bytes;
            }
            num_pixels &= 1;
            if (num_pixels)
            { /* end with partial byte */
               ptr_output_buffer[output_index] = colour << 4;
               trailing_pixels = 1;
            }
         }
         else
         {
            end_of_code = TRUE;
            status = ERROR;
         }
      }
   }
   *ptr_output_length = output_bits;   /* output data length in bits */
   return (status);
}

#ifndef NEW
/* Macro to extract eight bits of input data from the input stream set up by an
   earlier call to StreamInitialise().
   This extract macro relies on the stream_ stuff being made global (was static).
   It is a macro to avoid subroutine-call overhead and hopefully keep stuff in
   registers between successive calls. It doesn't cope with either chunks crossing
   bytes or running out of input, so we check for those inside RLEDecode8bit */
   
/* This could be streamlined further by getting rid of stream_processed_length
   completely and working it out from stream_bit and stream_ptr on demand */  
   
#define STREAM_EXTRACT_08(output)\
{\
   output = storage_buffer[stream_ptr++];\
   stream_processed_length += 8;\
}    
#endif

/****************************************************************************
 *
 * Function Name: RLEDecode8bit : decodes RLE encoded 8 bit pixel codes
 * 
 * Description: extracts each successive 8 bit code from the data. Using this
 *          code, sets certain number of pixels to a colour. For the number
 *          of pixels to set, 8 bits of the output buffer will be set to the  
 *          colour value.
 * 
 * Inputs:  ptr_encoded_data : pointer to input data.
 *          input_length : length of input code in bits.
 *          ptr_output_buffer : pointer to output buffer.
 *          buffer_length : length of output buffer in bytes.  
 *
 * Outputs: ptr_output_length : the number of output bits.  
 *
 * Returns: status flag. This could be either OK, ERROR
 *
 ***************************************************************************/
  
/* Structure of 8 bit/pixel code string
 * 00000001                      one pixel in colour 1
 * ||||||||                       |   |     |       | |
 * 11111111                      one pixel in colour 255
 * 00000000 0LLLLLLL             L pixels (1 - 127) in colour 0 (L > 0)
 * 00000000 1LLLLLLL CCCCCCCC    L pixels (3 - 127) in colour C (L > 2)
 * 00000000 00000000             end of 8 bit/pixel code string
 */ 
 
 
STATUS RLEDecode8bit(UBYTE *ptr_output_buffer,
                     UINT  buffer_length,
                     UINT  *ptr_output_length)
{
   BOOLEAN end_of_code = FALSE;  /* flag to determine if any more codes */
   STATUS  status = OK;          /* function status */ 
   UINT    num_pixels = 0;           /* number of pixels in each code string */
   UBYTE   colour = 0;               /* colour value to set */
   UBYTE   new_code;             /* code extracted */
   UINT    output_index = 0;     /* index for the output buffer */
   
   /* Check that stream_bit hasn't somehow got out of alignment */
   if (stream_bit & 7)
   {
      end_of_code = TRUE;
      status = ERROR;
   }
                    
   while (end_of_code != TRUE)
   {  
      STREAM_EXTRACT_08(new_code);
      switch (new_code)
      {
         case 0:  /* LEVEL 00000000 .... need more data. */
            STREAM_EXTRACT_08(new_code);
            if (new_code == 0) /* LEVEL 00000000 00000000 - end of code */
            {
               end_of_code = TRUE;
               status = OK;
            }
            else if (new_code < 128)   
            {
            /* LEVEL 00000000 0LLLLLLL - L pixels (1-127) colour 0. (L>0).
             * Code LLLLLLL = 1 is equivalent to 1 pixel, etc. */
               num_pixels = new_code;
               colour = 0;
            }
            else              
            /* LEVEL 00000000 1LLLLLLL CCCCCCCC - L pixels (3 - 127) colour
             * C (L > 2). To extract the pixel number subtract 128. */
            {
               num_pixels = new_code - 128;
               STREAM_EXTRACT_08(new_code);
               colour = new_code;
            }
            break;
         /* LEVEL 00000001 TO 11111111. The code gives the colour value */
         default:    
            num_pixels = 1;
            colour = new_code;
            break;
      }            
      
      /* Check after the fact to see if we have read more data than was actually there */
      if (stream_processed_length > stream_length)
      {
         end_of_code = TRUE;
         status = ERROR;
      }                      
      
      if (end_of_code == FALSE)
      {
      /* Make sure there is space in the output buffer to write data to. */
         if ((output_index + num_pixels) < buffer_length)
         {
            memset(&ptr_output_buffer[output_index],colour,num_pixels);
            output_index += num_pixels;
         }
         else   /* no more buffer space available */
         {
            end_of_code = TRUE;
            status = ERROR;
         }
      }
   }
   *ptr_output_length = (output_index * 8);  /* output data length in bits */
   return(status);
}
