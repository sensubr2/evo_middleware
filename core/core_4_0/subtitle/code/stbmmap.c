/* stbmmap.c */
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
*  Description         :  stbmmap.c Conversion routines for colour codes of
*                      :  the wrong number of bits for the target environment
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |14/03/96|K Weatherhead SSL|crf7514 insert missing "=" signs.
* |22/03/96|A.G.McDowell  SSL|crf7524 alter bit order used in reductions.
* |22/03/96|A.G.McDowell  SSL|crf7529 various modifications for speed.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   ROSSB  $$Date:   Jun 12 1997 14:19:42  $
*
****************************************************************************/

/* Header definitions */

#include "type.h"
#include "apitype.h" 
#include "sttype.h"
#include "stbmmap.h"

static MAP_ENTRY map2to4[4];
static MAP_ENTRY map2to8[4]; 
static MAP_ENTRY map4to8[16];


/* ********************************************************************** */
/* CLUT Conversion functions. Up conversion and down conversion           */
/* ********************************************************************** */


/****************************************************************************
 *
 * Function Name:  * Convert2To4Bit : up converts 2 bit CLUT to 4 bit CLUT
 * 
 * Description: extracts each successive 2 bit code from the data. 
 * 
 * Inputs:  ptr_2To4Map : points to map table if one has been transmitted 
 *                        with code    
 *          ptr_input : pointer to input data.
 *          input_length : length of input code in bits.
 *          buffer_size : size of the output buffer in bytes
 *          ptr_output_buffer : pointer to output buffer.
 *
 * Outputs: ptr_output_length : the number of output bits.  
 *          status - either  OK or ERROR.
 *
 * Returns: OK
 *          ERROR
 ***************************************************************************/
  
/* The data is 
 * The default 2 to 4 map table contents are:
 * input output
 *  00    0000
 *  01    0111
 *  10    1000
 *  11    1111
 * The data is listed with their MSB left.
 */
 
STATUS Convert2To4Bit(const UBYTE *ptr_2To4Map,
                         UBYTE *ptr_encoded_data,
                         UINT  input_length,
                         UBYTE *ptr_output_buffer,
                         UINT  buffer_size,
                         UINT  *ptr_output_length)
{
   STATUS status = OK;     /* function return value */

   UINT n;                    /* loop counter */
   UINT fullbytes;            /* Number of full bytes of output to produce */
   UINT pairs;                /* Number of pairs of bytes to produce: each pair of output
                                 bytes is the result of a single byte of input data */
   UBYTE table[16];           /* Maps 2 ditbits in 2-bit format to a byte in 4-bit format */
                           
                   
   if ((input_length * 2) > (buffer_size * 8))
   {  /* There will not be room to convert this much data */
      status = ERROR;
   }
   else if (input_length & 1)
   {  /* How can we have an odd number of bits when we're converting dibits? */
      status = ERROR;
   }
   else
   {
   
      /* If the CLUT tables have been updated, a pointer to the tables will be 
       * provided. The flags for each decoded value are set and are looked for
       * further down the function. The data is extracted from the general CLUT
       * table and inserted into a local structure */
      /* converts two bytes of data from the from aaaabbbb ccccdddd into
       * four array elements of the from 0000aaaa 0000bbbb 0000cccc 0000dddd */
      /* Also set up the first 4 entries of the table to map the second dibit only */
      if (ptr_2To4Map != NULL)
      {
         UBYTE buffer;
         map2to4[0].mapflag = TRUE;
         map2to4[1].mapflag = TRUE;
         map2to4[2].mapflag = TRUE;
         map2to4[3].mapflag = TRUE;  
      
         buffer = *ptr_2To4Map;
         map2to4[0].map_value = buffer;
         map2to4[0].map_value >>= 4;
         table[0] = map2to4[0].map_value;

         map2to4[1].map_value = buffer;
         map2to4[1].map_value <<= 4;
         map2to4[1].map_value >>= 4;
         table[1] = map2to4[1].map_value;
      
         buffer = *(ptr_2To4Map + 1);
         map2to4[2].map_value = buffer;
         map2to4[2].map_value >>= 4;
         table[2] = map2to4[2].map_value;

         map2to4[3].map_value = buffer;
         map2to4[3].map_value <<= 4;
         map2to4[3].map_value >>= 4;
         table[3] = map2to4[3].map_value;
      }
      else
      {
         for (n = 0; n < 4; n++)
         {
            if (map2to4[n].mapflag == TRUE)
            {  /* Mapping exists in table */
              table[n] = map2to4[n].map_value;
            }
            else
            {   /* Set up the default conversion */
               UINT and1;
               and1 = n & 1;
               table[n] = (UBYTE) (((n & 2) << 2) + and1 + (and1 << 1) + (and1 << 2));
            }
         }
      }  
      
      /* Now enlarge the table to map pairs of dibits to bytes */
      for (n = 0; n < 16; n++)
      {
         UINT left = table[n >> 2] & 0xf; /* table[n >> 2] may or may not be a full byte */
         UINT right = table[n & 3] & 0xf;
         table[n] = (UBYTE) ((left << 4) + right); 
      }                         
      
      /* Turn input_length from a count of bits to a count of dibits */
      input_length = input_length >> 1;

      fullbytes = input_length >> 1;
      pairs = fullbytes >> 1;
      
      /* Handle main body of data as pairs of output bytes */
      for (n = 0; n < pairs; n++)
      {
         UBYTE value = ptr_encoded_data[n];
         *ptr_output_buffer++ = (UBYTE) table[value >> 4]; 
         *ptr_output_buffer++ = (UBYTE) table[value & 0xf];
      }                                               
      
      /* final full byte, not part of a pair */
      if (fullbytes & 1)
         *ptr_output_buffer++ = (UBYTE) table[ptr_encoded_data[pairs] >> 4];
      
      /* Final partial byte produced by a single dibit */
      if (input_length & 1)
      {
         UINT final = input_length - 1;
         UBYTE inval = ptr_encoded_data[final >> 2]; /* Contains final dibit */
         UBYTE outval;                                      /* will be result 4-bit value */
         inval = (inval >> (6 - (final & 3) * 2)) & 3;
         outval = (UBYTE) table[inval] & 0xf;
         *ptr_output_buffer = (*ptr_output_buffer & 0xf) + (outval << 4);
      }
      
      *ptr_output_length = 4 * input_length; /* Input length now in dibits so 4 output bits
                                                 per dibit */
   }
   return(status);
} 

/****************************************************************************
 *
 * Function Name: Convert2To8Bit : up converts 2 bit CLUT to 8 bit CLUT
 * 
 * Description: extracts each successive 2 bit code from the data. 
 * 
 * Inputs:  ptr_2To8Map : points to map table if one has been transmitted 
 *                        with code    
 *          ptr_input : pointer to input data.
 *          input_length : length of input code in bits.
 *          ptr_output_buffer : pointer to output buffer.
 *          buffer_size : size of the output buffer in bytes
 *
 * Outputs: ptr_output_length : the number of output bits.  
 *          status - either  OK or ERROR
 *
 * Returns: OK
 *          ERROR     
 ***************************************************************************/
  
/* The default 2 to 8 bitmap table is:
 * input output
 *  00   0000 0000
 *  01   0111 0111
 *  10   1000 1000
 *  11   1111 1111
 * The data is listed with MSB first.
 * 
 */
   
STATUS Convert2To8Bit(const UBYTE *ptr_2To8Map,
                         UBYTE *ptr_encoded_data,
                         UINT  input_length,
                         UBYTE *ptr_output_buffer,
                         UINT  buffer_size,
                         UINT  *ptr_output_length)
{
   STATUS status = OK;   /* function return value */
   UINT n;               /* loop counter */
   UINT quads;           /* Number of 4-byte chunks of output to produce */
   UBYTE table[4];       /* Maps dibit in 2-bit format to byte in 8-bit format */
   
   if ((input_length * 4) > (buffer_size * 8))
   {  /* There will not be room to convert this much data */
      status = ERROR;
   }
   else if (input_length & 1)
   {  /* How can we have an odd number of bits when we're converting dibits? */
      status = ERROR;
   }
   else
   { 
   
      /* If the CLUT tables have been updated, a pointer to the tables will be 
       * provided. The flags for each decoded value are set and are looked for
       * further down the function. The data is extracted from the general CLUT
       * table and inserted into a local structure */
      if (ptr_2To8Map != NULL)
      {
         map2to8[0].mapflag = TRUE;
         map2to8[1].mapflag = TRUE;
         map2to8[2].mapflag = TRUE;
         map2to8[3].mapflag = TRUE;
      
         map2to8[0].map_value = *ptr_2To8Map;
         map2to8[1].map_value = *(ptr_2To8Map + 1);
         map2to8[2].map_value = *(ptr_2To8Map + 2);
         map2to8[3].map_value = *(ptr_2To8Map + 3);
         
         table[0] = map2to8[0].map_value;
         table[1] = map2to8[1].map_value;
         table[2] = map2to8[2].map_value;
         table[3] = map2to8[3].map_value;
      
         
      }
      else
      {
         for (n = 0; n < 4; n++)
         {
            if (map2to8[n].mapflag == TRUE)
            {  /* Mapping exists in table */
               table[n] = map2to8[n].map_value;
            }
            else
            {  /* Set up the default conversion */
               UINT and1;
               and1 = n & 1;
               table[n] = (UBYTE) (((n & 2) << 2) + and1 + (and1 << 1) + (and1 << 2));
               table[n] += table[n] << 4;
            }
         }
      }
      
      /* Turn input_length from a count of bits to a count of dibits */
      input_length = input_length >> 1;
      quads = input_length >> 2;
      
      /* Handle main body of data as one input byte producing 4 output bytes */
      for (n = 0; n < quads; n++)
      {
         UBYTE value = ptr_encoded_data[n];
         *ptr_output_buffer++ = table[value >> 6];
         *ptr_output_buffer++ = table[(value >> 4) & 3];
         *ptr_output_buffer++ = table[(value >> 2) & 3];
         *ptr_output_buffer++ = table[value & 3];
      }                                          
      
      /* Process any end bytes */
      for (n = input_length & ~3; n < input_length; n++)
      {
         UBYTE dibit = ptr_encoded_data[n >> 2];
         dibit = (dibit >> (6 - (n & 3) * 2)) & 3;
         *ptr_output_buffer++ = table[dibit];
      }                                     
      /* Input length now in dibits so 8 output bits per dibit */ 
      *ptr_output_length = 8 * input_length;
   
   }
   return(status);
}


/****************************************************************************
 *
 * Function Name: Convert4To8Bit : up converts 4 bit CLUT to 8 bit CLUT  
 * 
 * Description: extracts each successive 4 bit code from the data. 
 * 
 * Inputs:  ptr_4To8Map : points to map table if one has been transmitted 
 *                        with code      
 *          ptr_input : pointer to input data.
 *          input_length : length of input code in bits.
 *          ptr_output_buffer : pointer to output buffer.
 *          buffer_size : size of the output buffer in bytes
 *
 * Outputs: ptr_output_length : the number of output bits.  
 *          status - either  OK or ERROR.
 *
 * Returns: OK
 *          ERROR     
 ***************************************************************************/

/* The 4 to 8 bit map table is :
 * Input    Output
 *  0000    0000 0000
 *  0001    0001 0001
 *  0010    0010 0010
 *  0011    0011 0011
 *  0100    0100 0100
 * etc.
 * The conversion process is:
 * Extract the lower four bits of the code.
 * Shift these to be the upper four bits.
 * Add the shifted bits to the original code.
 */
   
STATUS Convert4To8Bit(const UBYTE *ptr_4To8Map,
                         UBYTE *ptr_encoded_data,
                         UINT  input_length,
                         UBYTE *ptr_output_buffer,
                         UINT  buffer_size,
                         UINT  *ptr_output_length)
{
   STATUS status = OK;   /* function return value */
   UINT  n;                         /* loop counter */
   UBYTE table[16];                 /* Maps 4-bit input to 8-bit result */
   UINT pairs;                      /* Number of pairs of pixels to convert */
   
   if((input_length * 2) > (buffer_size * 8))
   {  /* There will not be room to convert this much data */
      status = ERROR;
   }
   else if (input_length & 3)
   {  /* not got a whole number of pixels to convert */
      status = ERROR;
   }
   else
   {
   
      /* If the CLUT tables have been updated, a pointer to the tables will be 
       * provided. The flags for each decoded value are set and are looked for
       * further down the function. The data is extracted from the general CLUT
       * table and inserted into a local structure */
      if (ptr_4To8Map != NULL)
      {           
         for (n = 0; n < 16; n++)
         {
            map4to8[n].mapflag = TRUE;
            map4to8[n].map_value = *(ptr_4To8Map + n);
            table[n] = map4to8[n].map_value;
         }
      }
      else
      {
         for (n = 0; n < 16; n++)
         {
            if (map4to8[n].mapflag == TRUE)
            {  /* mapping exists in table */
               table[n] = map4to8[n].map_value;
            }
            else
            {
              table[n] = (UBYTE)(n + (n << 4));
            }
         }
      }
      
      /* turn input_length from a count of bits to a count of pixels */
      input_length = input_length >> 2;
      pairs = input_length >> 1;
      
      /* Handle main body of data as pairs of output bytes */
      for (n = 0; n < pairs; n++)
      {
        UBYTE value = ptr_encoded_data[n];
        *ptr_output_buffer++ = table[value >> 4];
        *ptr_output_buffer++ = table[value & 0xf];
      }                                           
      
      /* final full byte, not part of a pair */
      if (input_length & 1)
      {
         *ptr_output_buffer = table[ptr_encoded_data[pairs] >> 4];
      }
      /* input_length now in pixels so 8 output bits per pixel */
      *ptr_output_length = 8 * input_length;
   }
   return(status);
}
  
/* Table for 4-bit to 2-bit conversion. We convert two 4-bit
chunks in a byte to two dibits, head as the top 4 bits in a
byte.
Definition is
Bo1 = Bi1
Bo2 = Bi2 | Bi3 | Bi4
   Will also use this table to do 8-bit to 2-bit conversion.
*/
  

static UBYTE down4to2[256] =
{                                              
/* 0-7: non-zero low three bits => set low bit of first 4 */
0x00, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,           
/* 8-f: top bit comes in now so set 2s bit in top 4 */
0x20, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
/* 10-17: now 4s bit (lowest of high 2) comes in */
0x40, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50,
/* 17-1f as 8-f plus 4s bit */
0x60, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
/* 20 - 7f as before */
0x40, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50,
0x60, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
0x40, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50,
0x60, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
0x40, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50,
0x60, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
0x40, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50,
0x60, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
0x40, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50,
0x60, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
0x40, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50,
0x60, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
/* 80 on - as above but with top bit set */ 

0x80, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,           

0xa0, 0xb0, 0xb0, 0xb0, 0xb0, 0xb0, 0xb0, 0xb0,

0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,

0xe0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0,

0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
0xe0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0,
0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
0xe0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0,
0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
0xe0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0,
0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
0xe0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0,
0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
0xe0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0,
0xc0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
0xe0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0};


/****************************************************************************
 *
 * Function Name: Convert4To2Bit : down converts 4 bit CLUT to 2 bit CLUT
 * 
 * Description: extracts each successive 4 bit code from the data. 
 * 
 * Inputs:     ptr_input : pointer to input data.
 *             input_length : length of input code in bits.
 *             ptr_output_buffer : pointer to output buffer.
 *             buffer_size : size of the output buffer in bytes
 *
 * Outputs:    ptr_output_length : the number of output bits.  
 *             status - either  OK or ERROR.
 *
 * Returns: OK
 *          ERROR
 *
 ***************************************************************************/
 
/* The relation between input and output is:
 * bit1_out = bit1_in
 * bit2_out = bit2_in | bit3_in | bit4_in
 */
  
STATUS Convert4To2Bit(const UBYTE *ptr_encoded_data,
                         UINT input_length,
                         UBYTE *ptr_output_buffer,
                         UINT buffer_size,
                         UINT *ptr_output_length)
{
   STATUS status = OK;   /* function return value */
   UINT n;                          /* loop counter */
   UINT quads;                      /* Number of sets of 4 dibits to convert: each produces one
                                       whole byte of output */                                                 
      
   UINT end_dibits;                 /* Number of valid dibits in the last byte of output */                                                 
   if (input_length & 3)
   {  /* Not got a whole number of pixels */
      status = ERROR;
   }
   else if ((input_length / 2) > (buffer_size * 8))
   {  /* Not enough room to convert this much data */
      status = ERROR;
   }
   else
   {                                    
      /* Convert input length to number of pixels */
      input_length = input_length >> 2;                       
      quads = input_length >> 2;
      for (n = 0; n < quads; n++)
      {
         UBYTE a = down4to2[*ptr_encoded_data++];
         UBYTE b = down4to2[*ptr_encoded_data++];                
         *ptr_output_buffer++ = a + (b>>4);
      }
      end_dibits = input_length & 3;
      if (end_dibits)
      {  /* Handle partial result byte */
         UBYTE value = 0;
         UBYTE mask;
         for (n = 0; n < end_dibits; n++)
         {
           /* Pull out a 4-bit pixel as the high 4 bits of in */
           UBYTE in = ptr_encoded_data[n >> 1] << ((n & 1) * 4);
           in = in & 0xf0;
           /* Convert to get 2-bit value as the high 2 bits of a byte */
           in = down4to2[in];
           value += in >> (n * 2);
         }
         /* Mark the bits we wish to change */          
         mask = 0xff << ((4 - end_dibits) * 2);        
         *ptr_output_buffer = (value & mask) + (*ptr_output_buffer & ~mask);
      }                               
      /* input length now in pixels, output is 2 bits per pixel */
      *ptr_output_length = input_length * 2;
   } 
   return(status);
}                                        


/****************************************************************************
 *
 * Function Name: Convert8To4Bit : down converts 8 bit CLUT to 4 bit CLUT
 * 
 * Description: extracts each successive 8 bit code from the data. 
 * 
 * Inputs:     ptr_input : pointer to input data.
 *             input_length : length of input code in bits.
 *             ptr_output_buffer : pointer to output buffer.
 *             buffer_size : size of the output buffer in bytes
 *
 * Outputs:    ptr_output_length : the number of output bits.  
 *             status - either  OK or ERROR.
 *
 * Returns: OK
 *          ERROR     
 ***************************************************************************/
  
/* The relation between input and output is:
 * bit1_out = bit1_in
 * bit2_out = bit2_in
 * bit3_out = bit3_in
 * bit4_out = bit4_in
 * that is: we want the 4 high order bits
 */
 
STATUS Convert8To4Bit(const UBYTE *ptr_encoded_data,
                         UINT  input_length,
                         UBYTE *ptr_output_buffer,
                         UINT  buffer_size,
                         UINT  *ptr_output_length)
{
   STATUS status = OK;      /* function return value */
   UINT n;                             /* loop counter */
   UINT pairs;                         /* number of 2-byte pairs of input data, each making
                                          a full byte of output data */
   if (input_length & 7)
   {  /* Not a whole number of 8-bit pixels */
      status = ERROR;
   }
   else if ((input_length / 2) > (buffer_size * 8))
   {  /* Not enough room for output data */
      status = ERROR;
   }
   else
   {
      /* Turn input_length from a count of bits to a count of 8-bit pixels */
      input_length = input_length >> 3;                                
      pairs = input_length >> 1;
      for (n = 0; n < pairs; n++)
      {
        UBYTE a = *ptr_encoded_data++;
        UBYTE b = *ptr_encoded_data++;
        *ptr_output_buffer++ = (a & 0xf0) + (b >> 4);
      }                                          
      if (input_length & 1)
      {  /* Final partial byte */
         *ptr_output_buffer = (*ptr_encoded_data & 0xf0) +
                              (*ptr_output_buffer & 0x0f);
      }          
      /* input length now in pixels, output is 4 bits per pixel */                                           
      *ptr_output_length = input_length * 4;
   }

   return(status);
}

/****************************************************************************
 *
 * Function Name: Convert8To2Bit : down converts 8 bit CLUT to 2 bit CLUT
 * 
 * Description: extracts each successive 8 bit code from the data. 
 * 
 * Inputs:     ptr_input : pointer to input data.
 *             input_length : length of input code in bits.
 *             ptr_output_buffer : pointer to output buffer.
 *             buffer_size : size of the output buffer in bytes
 *
 * Outputs:    ptr_output_length : the number of output bits.  
 *             status - either  OK or ERROR.
 *
 * Returns: OK
 *          ERROR                                                      
 *
 ***************************************************************************/
 
/* The relationship between input and output is:
 * bit1_out = bit1_in
 * bit2_out = bit2_in | bit3_in | bit4_in
 * we can use the tables we have for 4-bit to 2-bit
 * conversion to do this.
 */
   
STATUS Convert8To2Bit(const UBYTE *ptr_encoded_data,
                         UINT input_length,
                         UBYTE *ptr_output_buffer,
                         UINT buffer_size,
                         UINT *ptr_output_length)
{
   STATUS status = OK; /* return value for the function */
   UINT n;                        /* loop counter */
   UINT quads;                    /* number of chunks of 4 pixels, each chunk
                                     producing a single output byte */
   UINT end_dibits;               /* Number of valid dibits in the last byte of output */ 
    
   if (input_length & 7)
   {  /* Not a whole number of 8-bit pixels */
      status = ERROR;  
   }
   else if ((input_length / 4) > (buffer_size * 8))
   {  /* Not enough room to hold output data */
      status = ERROR;
   }                         
   else
   {
      /* Turn input length into a count of 1-byte pixels */
      input_length = input_length >> 3;                               
      quads = input_length >> 2;
      
      /* Handle the main body of the data */
      for(n = 0; n < quads; n++)
      {
        UBYTE a = *ptr_encoded_data++;
        UBYTE b = *ptr_encoded_data++;
        UBYTE c = *ptr_encoded_data++;
        UBYTE d = *ptr_encoded_data++;
        /* we only need the top 4 bits of each byte - merge a,b c,d */
        a = (a & 0xf0) + (b >> 4);
        c = (c & 0xf0) + (d >> 4);
        /* Map down to pairs of dibits and put together to form 
           output byte */
        *ptr_output_buffer++ = down4to2[a] + (down4to2[c] >> 4);
      }                           
      
      end_dibits = input_length & 3;
      if (end_dibits)
      {  /* Handle partial output word from last few input bytes */
         UBYTE value = 0; /* Accumulate final byte here */                           
         UBYTE mask;      /* Mark the bits we want to write out */
         for(n = 0; n < end_dibits; n++)
         {
            value += (down4to2[*ptr_encoded_data++] & 0xc0)  >> (n * 2);
         }
         mask = 0xff << ((4 - end_dibits) * 2);
         *ptr_output_buffer = (value & mask) + (*ptr_output_buffer & ~mask);
      }
      /* input length now in pixels, output is 2 bits per pixel */
      *ptr_output_length = input_length * 2;                              
      
   }                                                                        
   return (status);
}

/***************************************************************************/

