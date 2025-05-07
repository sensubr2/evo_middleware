/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : 
*  Task/Module Name    : Circular Buffer Handling
*  File Name           : circbuff.h
*  Author              : Will Fookes
*  Originated          : 03 Nov 2000
*
*  Description         : Generic Circular Buffer Handling Macros
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.8  $$Author:   FOOKESW  $$Date:   Nov 14 2000 16:54:52  $
*
******************************************************************************/

#ifndef _CIRCBUFF_H
#define _CIRCBUFF_H

/******************************************************************************
   This Circular Buffer Macro package is designed to allow a user-supplied 
   buffer to be initialised and used as a circular buffer.

   An initialised buffer has a header area that contains pointers etc. which is
   followed by the ring buffer itself.  The user has only a pointer to the 
   start of the header, but it is intended that all accesses to the structure 
   are made using the macros provided here.

   In typical usage, data is written to the buffer in one (task/interrupt) 
   context and read from it in a different context.  This means that 
   modification of the header fields may be critical.  In practice, the only 
   operation that requires protection is the comparison of the in/out pointers
   when evaluating the amount of data or free space in the buffer - hence the 
   inline function cq_count() includes OS_ENTER/EXIT_CRITICAL() to ensure 
   indivisibility of critical operations.

   Examples
   ========

   (These examples assume that individual block read/write operations do not
   exceed the total buffer capacity).
   
1. Initialisation
   --------------
   UBYTE MyBuff[BUFF_SIZE + CB_OVERHEAD];    ** allow extra space for header **
   void *MyCB; 
   
   MyCB = MyBuff;        ** MyCB can now be used interchangeably with MyBuff **
   CB_INIT(MyCB, sizeof(MyBuff));                ** max size is 64K (USHORT) **

2. Finding count of bytes or space in buffer
   -----------------------------------------
   USHORT count, space;

   count = CB_COUNT(MyCB);          ** number of bytes available for reading **
   space = CB_ROOM(MyCB);         ** max number of bytes that may be written **
   
3. Getting buffer space for writing to as one or two contiguous blocks
   -------------------------------------------------------------------
   input:  USHORT required_length;               ** amount of space required **
   output: UBYTE *p_start, *p_continue;
           USHORT length_1, length_2;
           
   USHORT part_length;

   if (required_length > CB_ROOM(MyCB))
   {
     return NO_SPACE;                           ** or appropriate error code **
   }

   part_length = CB_INBUFFTOEND(MyCB);
   
   if (part_length > required_length)
   {
     part_length = required_length;
   }

   p_start = CB_INPOINTER(MyCB);
   length_1 = part_length;
   p_continue = CB_STARTPOINTER(MyCB);
   length_2 = required_length - part_length;      ** 0 if length_1 is enough **

4. Retrieving data for reading as contiguous blocks
   ------------------------------------------------
   This may be done in the same way as space is obtained (see (3) above) but
   using CB_COUNT(MyCB), CB_OUTBUFFTOEND(MyCB), CB_OUTPOINTER(MyCB) in place of
   the first 3 macro calls, respectively.

5. Updating write/read pointers
   ----------------------------
   After filling the buffers obtained in (3) above:

   CB_MOVEINPOINTER(MyCB, length_1 + length_2);

   Note that if the buffers have not been completely filled, the write pointer 
   should be adjusted only by the number of bytes actually written:
   
   CB_MOVEINPOINTER(MyCB, num_bytes_written);

   The read pointer is adjusted using

   CB_MOVEOUTPOINTER(MyCB, num_bytes_read);

6. Alternative methods
   -------------------
   Data may be written/read more conventionally one byte at a time using

   CB_ENQUEUE(MyCB, data_byte);

   and

   data_byte = CB_DEQUEUE(MyCB);

7. Using the Free Threshold
   ------------------------
   The free threshold may be used to assist flow control.  If more data is
   ready to be written than the buffer will hold, the user can write as much as
   will fit (filling the buffer), and set the Free Threshold to indicate the
   amount of space that he still needs to complete the transfer:

   CB_SETFREETHRESHOLD(MyCB, remainder_length);

   The user (or a co-operating process) may now poll the buffer to determine
   when there is sufficient space to resume the write:

   if (CB_CHECKFREETHRESHOLD(MyCB))
   {
     CB_CLEARFREETHRESHOLD(MyCB);
     ResumeWriteOperation();          ** or Post an Event or Semaphore, etc. **
   }

   Typically this polling will be performed after each read from the buffer.
   
******************************************************************************/



/* Circular buffer header
   ======================

   Followed by 'size' bytes of data space.
   
   If the 'in' and 'out' pointers are equal, the buffer is empty (one byte
   remains unused when the buffer is full - the macros take care of this, and
   it is included in CB_OVERHEAD).

   Users retain a void* pointer which is the address of the buffer which
   contains this header at the top.

   Users must allow for an additional CB_OVERHEAD bytes when allocating a 
   circular buffer.
*/
typedef struct cb_hdr
{
  UBYTE   *in;        /* input pointer where next byte is saved */
  UBYTE   *out;       /* output pointer whence next byte is read */
  UBYTE   *end;       /* points one byte BEYOND the buffer */
  USHORT  size;       /* capacity is ONE LESS than this (in == out if EMPTY) */
  USHORT  threshold;  /* free threshold for checking against */
} CB_HDR;

#define CB_OVERHEAD    (sizeof(CB_HDR) + 1) /* +1 'cos in == out means EMPTY */


/* Access macros for the header fields */
#define CB_OUTPOINTER(pb)       (((CB_HDR *)(pb))->out)
#define CB_INPOINTER(pb)        (((CB_HDR *)(pb))->in)
#define CB_ENDPOINTER(pb)       (((CB_HDR *)(pb))->end)
#define CB_SIZE(pb)             (((CB_HDR *)(pb))->size)
#define CB_THRESHOLD(pb)        (((CB_HDR *)(pb))->threshold)


/* Useful computations */
#define CB_CAPACITY(pb)         (USHORT)(CB_SIZE(pb) - 1)
#define CB_STARTPOINTER(pb)     ((UBYTE *)pb + sizeof(CB_HDR))

#define CB_COUNT(pb)            cb_count((void *)(pb))      /*inline fn below*/

#define CB_ROOM(pb)             (USHORT)(CB_CAPACITY(pb) - CB_COUNT(pb))


/* Tests */
#define CB_EMPTY(pb)            (CB_OUTPOINTER(pb) == CB_INPOINTER(pb))
#define CB_FULL(pb)             (CB_ROOM(pb) == 0)


/* Pointer update with wrapping (NB. may interact with cb_count(), so pointers
   are updated 'atomically' and never contain out-of-range values */
#define CB_ADD_POINTER(pb,X,n)  if (((CB_HDR *)(pb))->X + (n) >= CB_ENDPOINTER(pb))             \
                                  ((CB_HDR *)(pb))->X = ((CB_HDR *)(pb))->X + (n) - CB_SIZE(pb);\
                                else                                                            \
                                  ((CB_HDR *)(pb))->X += (n)


/* Single-byte insertion/removal */
#define CB_ENQUEUE(pb,c)        *(((CB_HDR *)(pb))->in) = c; \
                                CB_ADD_POINTER(pb,in,1)
                                    
#define CB_DEQUEUE(pb)          *(((CB_HDR *)(pb))->out++);    \
                                CB_ADD_POINTER(pb,out,1)


/* Pointer manipulation for block insertion/removal */
#define CB_MOVEINPOINTER(pb,n)  CB_ADD_POINTER(pb,in,n)

#define CB_MOVEOUTPOINTER(pb,n) CB_ADD_POINTER(pb,out,n)


#define CB_INBUFFTOEND(pb)    ((USHORT)(CB_ENDPOINTER(pb) - CB_INPOINTER(pb)))
                                    
#define CB_OUTBUFFTOEND(pb)   ((USHORT)(CB_ENDPOINTER(pb) - CB_OUTPOINTER(pb)))


/* Setting, clearing & checking the free-space threshold */
#define CB_SETFREETHRESHOLD(pb,n) (CB_THRESHOLD(pb) = (USHORT)(n))

#define CB_CLEARFREETHRESHOLD(pb) CB_SETFREETHRESHOLD(pb,0)

#define CB_CHECKFREETHRESHOLD(pb) (CB_THRESHOLD(pb) &&              \
                                   CB_ROOM(pb) >= CB_THRESHOLD(pb))


/* Initialisation */
#define CB_INIT(pb,total_size)  CB_INPOINTER(pb) = CB_STARTPOINTER(pb);       \
                                CB_OUTPOINTER(pb) = CB_INPOINTER(pb);         \
                                CB_ENDPOINTER(pb) = (UBYTE *)pb + total_size; \
                                CB_SIZE(pb) = total_size - sizeof(CB_HDR);    \
                                CB_CLEARFREETHRESHOLD(pb);


/******************************************************************************
 * cb_count
 *
 * Calculating the number of bytes present requires temporary copies of the
 * read/write pointers, so we are forced to use a function to do this.
 *
 * For compilers that support inline functions, this is declared as an inline,
 * for others, it will be a static function.  This is not likely to be too
 * wasteful, as most modules that need this header to access a circular buffer
 * are likely to require the function anyway.
 *
 * Inputs:        pb       anonymous pointer to circular buffer header
 * Returns:       count    number of bytes available for reading from the
 *                         circular buffer
 * Side effects:  briefly masks interrupts to avoid interference with process
 *                writing to this circular buffer
 *****************************************************************************/

#ifndef INLINE    /* This should be defined in cpu/compiler-dependent header */
  #define INLINE __inline
#endif

static INLINE USHORT cb_count(void *pb)
{
  USHORT count;
  UBYTE *p_in;
  UBYTE *p_out;

  /* Work with snapshots of the pointers to avoid interference from updates
     while we are using them */
  p_in = CB_INPOINTER(pb);
  p_out = CB_OUTPOINTER(pb);
  count = (USHORT)((p_in >= p_out) ? (p_in - p_out)
                                   : (CB_SIZE(pb) - (p_out - p_in)));
  return count;
}

#endif /* _CIRCBUFF_H */

