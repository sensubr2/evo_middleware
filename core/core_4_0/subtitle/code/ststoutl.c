/* File: ststoutl.c - st sto utl - subtitles store utilities */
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
*  Description         :  stoututl.c - These routines work on a global buffer
*                         which contains an 
*                         array of UBYTEs (8 bits), using stream_ptr,
*                         stream_bit, and stream_processed_length.
*                      :
*
*
*Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |15/03/96|K Weatherhead SSL|OBS7518 correct StreamAlign code, also
* |        |                 | removed HDIGetSegmentDataPointers().
* |16/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |18/03/96|A McDowell    SSL|OBS7529 stream_ variables become global.
* |02/04/96|K Weatherhead SSL|OBS7548 remove segment storage buffer usage.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   ROSSB  $$Date:   Mar 24 1997 18:54:26  $
*
****************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h" 
#include "sttype.h"
#include "ststoutl.h"

ULONG stream_ptr;        /* offset into stream_buffer */
ULONG stream_limit;      /* offset into stream_buffer when it becomes time
                           * to reset the stream_ptr value */
ULONG stream_bit;        /* bit offset in stream_buffer */
ULONG  stream_processed_length; 
              /* record how many bits have been extracted */
ULONG  stream_length;           
              /* record how many bits can be extracted */
                                    
UBYTE *storage_buffer;
                                  
/****************************************************************************
 *
 * Function Name: StreamExtract08
 *
 * Description: extracts between one and eight bits from the buffer - allows
 *              for wrap around at the end of the bytes.
 *              an assumption is made that the bits_req value will NOT be 
 *              bigger than.
 *
 * Parameters: bits_req (1-8)
 *             *data - the return bits at the bottom end of a byte.
 *
 * Changes: local stream_*** variables.
 *
 * Returns: no status.
 *
 ***************************************************************************/
                                  
void StreamExtract08(UBYTE  bits_req,
                     UBYTE  *data)
{  
   ULONG bits_got;
   UBYTE  extrabits;
   ULONG stream_ptrP1;  /* one more than stream_ptr - allowing for wrap */
   
   stream_processed_length += bits_req; /* record how many bits have
                                         * been extracted */
   if ( (stream_bit + bits_req) > 8 )
   {
      /* not enough bits in this byte */
      *data = ( storage_buffer[stream_ptr]<<(stream_bit+bits_req-8) )
               & ( ~( -1 << (bits_req))); 
      bits_got = 8-stream_bit;    

      stream_ptrP1 = stream_ptr + 1;
      if (stream_ptrP1 >= stream_limit)
         stream_ptrP1 = 0;                       
         
      /* the above will only get a limited number of bits :- */
      /* extra bits (enough of them) are at the top of the next byte */
      extrabits =   ( storage_buffer[stream_ptrP1]>>(8-bits_req+bits_got) )
                     & ( ~( -1 << (bits_req - bits_got)));
      *data += extrabits;
   }
   else if ( (stream_bit + bits_req) == 8 )
   {
      /* just enough bits in this byte - no shifting required */
      *data = (UBYTE)(storage_buffer[stream_ptr]) ;
   }
   else
   {
      /* shift the bits required to the bottom of the byte */
      *data = (UBYTE)(storage_buffer[stream_ptr] >> (8-stream_bit-bits_req));
   }
   /* now mask of any bits NOT required at the top of the byte */
   *data &= ~( -1 << bits_req);
                        
   stream_bit += bits_req;    /* update the bit pointer */

   while ( stream_bit >= 8 )  /* if gone over a byte boundary */
   {                  
      stream_bit -= 8;
      stream_ptr += 1;
      if (stream_ptr >= stream_limit)
         stream_ptr = 0;
   }
}    

/****************************************************************************
 *
 * Function Name: StreamExtract16
 *
 * Description:
 *
 * Parameters: bits_req - must be from 9 to sixteen inclusive.
 *             *data - the returned value is at the bottom end of 16bits.
 *             an assumption is made that the bits_req value WILL be
 *             bigger than 8.
 *
 * Changes: none
 *
 * Returns: no status
 *
 ***************************************************************************/

void StreamExtract16(UBYTE  bits_req,
                     USHORT *data)
{                    
   UBYTE first;
   UBYTE second;
                       
   StreamExtract08( 8,                   &first  );
   StreamExtract08( (UBYTE)(bits_req-8), &second );

   *data = (USHORT)(first << (bits_req - 8)) + (USHORT)second;
}    

/****************************************************************************
 *
 * Function Name: StreamNotExhausted
 *
 * Description: tests the local variables of this file to see if there are
 *              any more bits to be decoded.
 *
 * Parameters: none
 *
 * Changes: none
 *
 * Returns: TRUE if not all bits have been processed from the bit-stream.
 *
 ***************************************************************************/

BOOLEAN StreamNotExhausted(void)
{
   return ( stream_processed_length < stream_length );
}


/****************************************************************************
 *
 * Function Name: StreamOverrun
 *
 * Description: tests the local variables of this file to see if there the
 *              data stream has overrun the end of the valid data
 *
 * Parameters: none
 *
 * Changes: none
 *
 * Returns: TRUE if more data has been processed than was available
 *
 ***************************************************************************/

BOOLEAN StreamOverrun(void)
{
   return ( stream_processed_length > stream_length );
}


/****************************************************************************
 *
 * Function Name: StreamRemainingData
 *
 * Description: returns a count for bit stream data which has not
 *              yet been extracted.
 *
 * Parameters:  ob_data_length - length of data block in BITS
 *
 * Changes: none
 *
 * Returns: SUCCESS
 *
 ***************************************************************************/
STATUS StreamRemainingData(ULONG *ob_data_length)
{
   *ob_data_length = stream_length - stream_processed_length;
                          
   return OK;
}


/****************************************************************************
 *
 * Function Name: 
 *
 * Description: returns a count of the number of bytes extracted so far.
 *
 * Parameters: none,
 *
 * Changes: none
 *
 * Returns: a copy of the value of stream_processed_length
 *
 ***************************************************************************/
 
ULONG StreamProcessedSoFar(void)
{
   return stream_processed_length;
}


/****************************************************************************
 *
 * Function Name: StreamAlign
 *
 * Description: Moves along the stream-extract variables to the next byte.
 *
 * Parameters: None.
 *
 * Changes: local static stream_XXXX values.
 *
 * Returns: no status
 *
 ***************************************************************************/

void StreamAlign(void)
{                    
   if (stream_bit > 0) /* if part way through a byte */
   {
      /* record how many bits have processed */
      stream_processed_length += (8 - stream_bit);

      stream_ptr += 1; /* move on to the next byte */
      stream_bit  = 0; /* start at the first bit again */
   }
}    

/****************************************************************************
 *
 * Function Name: StreamInitialise
 *
 * Description: Initialises the local variables of stream extraction - this
 *              is not done in CopySegmentToBuffer so that the extract 
 *              routines can work on any memory.
 *
 * Parameters: *ptr_storage_buffer - address of buffer to be decoded,
 *             segment_length      - length (in bytes) of buffer.
 *
 * Changes: local stream_*** variables only.
 *
 * Returns: none.
 *
 ***************************************************************************/

void StreamInitialise(UBYTE          *first_segment_address,
                      SEGMENT_LENGTH first_segment_length,
                      UBYTE          *second_segment_address,
                      SEGMENT_LENGTH total_segment_length)
{      
   /* is the storage buffer split in two ? */
   if (total_segment_length == first_segment_length)
   {
      /* NO its not so set up a simple buffer - this is the version of
       * the buffer used for bitmap drawing
       */
      storage_buffer  = first_segment_address;
      stream_limit    = total_segment_length;
      stream_ptr      = 0;                          
   }
   else
   {                    
      /* data is supplied in two chunks - an assumption is made that the
       * second chunk is lower in memory than the first (although this
       * code could be easily changed (here only) to cover the other case.
       */
      storage_buffer  = second_segment_address;
      stream_ptr      = (ULONG)(first_segment_address - second_segment_address);
      stream_limit    = stream_ptr + first_segment_length;
   }
   /* bit offset into the first byte to decode */
   stream_bit = 0;
   
   /* count of bytes extracted so far */
   stream_processed_length = 0;
   
   /* number of bit in the whole message*/
   stream_length =  (LONG)total_segment_length; /* length in bytes */
   stream_length *= 8;                          /* length in bits  */
}

/****************************************************************************
 *
 * Function Name: StreamCopyData
 *
 * Description: Copies the last part of a stream of data from the SDF buffer
 *              to the object data storage area.
 *
 * Parameters: *target - the address in the object data area.       
 *             block_size - the size of the data area to be moved
 *
 * Changes: object storage area.              
 *
 * Returns: none.
 *
 ***************************************************************************/

void StreamCopyData(UBYTE  *target,
                    ULONG block_size)
{
   ULONG first_part;
   /* copy the top part of the data first */
   
   first_part = stream_limit - stream_ptr;

   if(first_part > block_size)
   {
      first_part = block_size;
   }

   if (first_part > 0)
      memcpy(target,
             &storage_buffer[stream_ptr],
             first_part);
   
   
   /* if there is a second part of data, copy that now */
                  
   if (block_size > first_part)
   {
      memcpy((target + first_part),
             &storage_buffer[0],
             (block_size-first_part) );
      
   }
}   
/* *********************************************************************** */










 
