/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Treck tfBcopy, tfBzero library functions
 *
 * Filename: trcmplib.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#ifdef TM_TMS320_C3_C5
#include "trproto.h"
#endif /* TM_TMS320_C3_C5 */

#ifdef TM_TMS320_C3_C5
#include <string.h>
#endif /* TM_TMS320_C3_C5 */

/* To Copy Data */
void tfBcopy ( const void   TM_FAR * sourcePtr,
               void         TM_FAR * destinationPtr,
               unsigned int length )
{

#if ( defined(TM_TMS320_C3) )
    tt32BitPtr              destLongPtr;
    tt32BitPtr              srcLongPtr;
    unsigned int            index;
#elif ( defined(TM_TMS320_C5) )
    tt16BitPtr              destShortPtr;
    tt16BitPtr              srcShortPtr;    
    unsigned int            index;
#else /* !TM_TMS320_C3_C5 */
    char           TM_FAR * destCharPtr;
    char           TM_FAR * srcCharPtr;
    tt16BitPtr              destShortPtr;
    tt16BitPtr              srcShortPtr;    
    tt32BitPtr              destLongPtr;
    tt32BitPtr              srcLongPtr;
#endif /* TM_TMS320_C3_C5 */

    
#if ( defined(TM_TMS320_C3) ) 
/* No byte or 16 bit word access. Everything is a 32 bit word */
    destLongPtr = (tt32BitPtr) destinationPtr;
    srcLongPtr  = (tt32BitPtr) sourcePtr;
/* 
 * This loop construct will generate more efficient code for the TI compiler 
 * With the proper opimization level selected, one assembly instruction is 
 * generated 
 */
    for (index = 0; index < length; index++ )
    {
        destLongPtr[index] = srcLongPtr[index];
    }
#elif ( defined(TM_TMS320_C5) )

    destShortPtr = (tt16BitPtr) destinationPtr;
    srcShortPtr  = (tt16BitPtr) sourcePtr;

/* 
 * This loop construct will generate more efficient code for the TI compiler 
 * With the proper opimization level selected, one assembly instruction is 
 * generated 
 */
    for (index = 0; index < length; index++ )
    {
        destShortPtr[index] = srcShortPtr[index];
    }
#else /* !TM_TMS320_C3_C5 */
    if (    ( (tt32Bit) sourcePtr & TM_ROUND_PTR )
         || ( (tt32Bit) destinationPtr & TM_ROUND_PTR ) )
    {
/* Byte Aligned */ 
        if (    ( (tt32Bit) sourcePtr & TM_UL(1) )
             || ( (tt32Bit) destinationPtr & TM_UL(1) ) )
        {
/* No choice but to copy one byte at a time */
            destCharPtr = (char TM_FAR *)destinationPtr;
            srcCharPtr = (char TM_FAR *)sourcePtr;
            while ( length > 0 )
            {
                *destCharPtr++ = *srcCharPtr++;
                length--;
            }
        }
/* Short Word Aligned */
        else
        {
/* Copy as much as we can short word aligned */
            destShortPtr = (unsigned short TM_FAR *)destinationPtr;
            srcShortPtr = (unsigned short TM_FAR *)sourcePtr;
            while ( length >= 32 * sizeof(unsigned short) )
            {
                destShortPtr[0] = srcShortPtr[0];
                destShortPtr[1] = srcShortPtr[1];
                destShortPtr[2] = srcShortPtr[2];
                destShortPtr[3] = srcShortPtr[3];
                destShortPtr[4] = srcShortPtr[4];
                destShortPtr[5] = srcShortPtr[5];
                destShortPtr[6] = srcShortPtr[6];
                destShortPtr[7] = srcShortPtr[7];
                destShortPtr[8] = srcShortPtr[8];
                destShortPtr[9] = srcShortPtr[9];
                destShortPtr[10] = srcShortPtr[10];
                destShortPtr[11] = srcShortPtr[11];
                destShortPtr[12] = srcShortPtr[12];
                destShortPtr[13] = srcShortPtr[13];
                destShortPtr[14] = srcShortPtr[14];
                destShortPtr[15] = srcShortPtr[15];
                destShortPtr[16] = srcShortPtr[16];
                destShortPtr[17] = srcShortPtr[17];
                destShortPtr[18] = srcShortPtr[18];
                destShortPtr[19] = srcShortPtr[19];
                destShortPtr[20] = srcShortPtr[20];
                destShortPtr[21] = srcShortPtr[21];
                destShortPtr[22] = srcShortPtr[22];
                destShortPtr[23] = srcShortPtr[23];
                destShortPtr[24] = srcShortPtr[24];
                destShortPtr[25] = srcShortPtr[25];
                destShortPtr[26] = srcShortPtr[26];
                destShortPtr[27] = srcShortPtr[27];
                destShortPtr[28] = srcShortPtr[28];
                destShortPtr[29] = srcShortPtr[29];
                destShortPtr[30] = srcShortPtr[30];
                destShortPtr[31] = srcShortPtr[31];
                destShortPtr += 32;
                srcShortPtr += 32;
                length -= 32 * sizeof(unsigned short);
            }
            while ( length >= 8 * sizeof(unsigned short) )
            {
                destShortPtr[0] = srcShortPtr[0];
                destShortPtr[1] = srcShortPtr[1];
                destShortPtr[2] = srcShortPtr[2];
                destShortPtr[3] = srcShortPtr[3];
                destShortPtr[4] = srcShortPtr[4];
                destShortPtr[5] = srcShortPtr[5];
                destShortPtr[6] = srcShortPtr[6];
                destShortPtr[7] = srcShortPtr[7];
                destShortPtr += 8;
                srcShortPtr += 8;
                length -= 8 * sizeof(unsigned short);
            }
            while ( length >= sizeof(unsigned short) )
            {
                *destShortPtr++ = *srcShortPtr++;
                length -= sizeof(unsigned short);
            }        
            destCharPtr = (char TM_FAR *)destShortPtr;
            srcCharPtr = (char TM_FAR *)srcShortPtr;
            while ( length > 0 )
            {
                *destCharPtr++ = *srcCharPtr++;
                length--;
            }
        }
    }
    else
    {
/* Long Word Aligned */
        destLongPtr = (tt32BitPtr) destinationPtr;
        srcLongPtr  = (tt32BitPtr) sourcePtr;
/* Copy as much as we can long word aligned */
        while ( length >= 32 * sizeof(tt32Bit) )
        {
            destLongPtr[0] = srcLongPtr[0];
            destLongPtr[1] = srcLongPtr[1];
            destLongPtr[2] = srcLongPtr[2];
            destLongPtr[3] = srcLongPtr[3];
            destLongPtr[4] = srcLongPtr[4];
            destLongPtr[5] = srcLongPtr[5];
            destLongPtr[6] = srcLongPtr[6];
            destLongPtr[7] = srcLongPtr[7];
            destLongPtr[8] = srcLongPtr[8];
            destLongPtr[9] = srcLongPtr[9];
            destLongPtr[10] = srcLongPtr[10];
            destLongPtr[11] = srcLongPtr[11];
            destLongPtr[12] = srcLongPtr[12];
            destLongPtr[13] = srcLongPtr[13];
            destLongPtr[14] = srcLongPtr[14];
            destLongPtr[15] = srcLongPtr[15];
            destLongPtr[16] = srcLongPtr[16];
            destLongPtr[17] = srcLongPtr[17];
            destLongPtr[18] = srcLongPtr[18];
            destLongPtr[19] = srcLongPtr[19];
            destLongPtr[20] = srcLongPtr[20];
            destLongPtr[21] = srcLongPtr[21];
            destLongPtr[22] = srcLongPtr[22];
            destLongPtr[23] = srcLongPtr[23];
            destLongPtr[24] = srcLongPtr[24];
            destLongPtr[25] = srcLongPtr[25];
            destLongPtr[26] = srcLongPtr[26];
            destLongPtr[27] = srcLongPtr[27];
            destLongPtr[28] = srcLongPtr[28];
            destLongPtr[29] = srcLongPtr[29];
            destLongPtr[30] = srcLongPtr[30];
            destLongPtr[31] = srcLongPtr[31];
            destLongPtr += 32;
            srcLongPtr += 32;
            length -= 32 * sizeof(tt32Bit);
        }
        while ( length >= 8 * sizeof(tt32Bit) )
        {
            destLongPtr[0] = srcLongPtr[0];
            destLongPtr[1] = srcLongPtr[1];
            destLongPtr[2] = srcLongPtr[2];
            destLongPtr[3] = srcLongPtr[3];
            destLongPtr[4] = srcLongPtr[4];
            destLongPtr[5] = srcLongPtr[5];
            destLongPtr[6] = srcLongPtr[6];
            destLongPtr[7] = srcLongPtr[7];
            destLongPtr += 8;
            srcLongPtr += 8;
            length -= 8 * sizeof(tt32Bit);
        }
        while ( length >= 4 * sizeof(tt32Bit) )
        {
            destLongPtr[0] = srcLongPtr[0];
            destLongPtr[1] = srcLongPtr[1];
            destLongPtr[2] = srcLongPtr[2];
            destLongPtr[3] = srcLongPtr[3];
            destLongPtr += 4;
            srcLongPtr += 4;
            length -= 4 * sizeof(tt32Bit);
        }
        while ( length >= sizeof(tt32Bit) )
        {
            *destLongPtr++ = *srcLongPtr++;
            length -= sizeof(tt32Bit);
        }        
        destCharPtr = (char TM_FAR *)destLongPtr;
        srcCharPtr = (char TM_FAR *)srcLongPtr;
        while ( length > 0 )
        {
            *destCharPtr++ = *srcCharPtr++;
            length--;
        }
    }
#endif /* TM_TMS320_C3_C5 */
}

/* To Zero a Data Area */
void tfBzero(void TM_FAR * bufferPtr, unsigned int length)
{

#if ( defined(TM_TMS320_C3) )
    tt32BitPtr            bufULongPtr;
    unsigned int          index;
#elif ( defined(TM_TMS320_C5) )
    tt16BitPtr            bufUShortPtr;
    unsigned int          index;
#else /* !TM_TMS320_C3_C5 */
    tt32BitPtr            bufULongPtr;
    char          TM_FAR *bufCharPtr;
#endif /* TM_TMS320_C3_C5 */


#if ( defined(TM_TMS320_C3) )
    bufULongPtr = (tt32BitPtr) bufferPtr; 
/* 
 * This loop construct will generate more efficient code for the TI compiler 
 * With the proper opimization level selected, one assembly instruction is 
 * generated 
 */
    for (index = 0; index < length; index++ )
        bufULongPtr[index] = TM_UL(0);

#elif ( defined(TM_TMS320_C5) )

    bufUShortPtr = (tt16BitPtr) bufferPtr;
    
    for (index = 0; index < length; index++ )
        bufUShortPtr[index] = 0;    

#else /* !TM_TMS320_C3_C5 */
    bufCharPtr = (char TM_FAR *)bufferPtr;
    
    while (    ( (tt32Bit)bufCharPtr & TM_ROUND_PTR )
            && ( length != 0 ) )
    {
        *bufCharPtr++ = (char)0;
        length--;
    }
    bufULongPtr = (tt32BitPtr)bufCharPtr;
    while ( length >= 32 * sizeof(tt32Bit) )
    {
        bufULongPtr[0] = TM_UL(0);
        bufULongPtr[1] = TM_UL(0);
        bufULongPtr[2] = TM_UL(0);
        bufULongPtr[3] = TM_UL(0);
        bufULongPtr[4] = TM_UL(0);
        bufULongPtr[5] = TM_UL(0);
        bufULongPtr[6] = TM_UL(0);
        bufULongPtr[7] = TM_UL(0);
        bufULongPtr[8] = TM_UL(0);
        bufULongPtr[9] = TM_UL(0);
        bufULongPtr[10] = TM_UL(0);
        bufULongPtr[11] = TM_UL(0);
        bufULongPtr[12] = TM_UL(0);
        bufULongPtr[13] = TM_UL(0);
        bufULongPtr[14] = TM_UL(0);
        bufULongPtr[15] = TM_UL(0);
        bufULongPtr[16] = TM_UL(0);
        bufULongPtr[17] = TM_UL(0);
        bufULongPtr[18] = TM_UL(0);
        bufULongPtr[19] = TM_UL(0);
        bufULongPtr[20] = TM_UL(0);
        bufULongPtr[21] = TM_UL(0);
        bufULongPtr[22] = TM_UL(0);
        bufULongPtr[23] = TM_UL(0);
        bufULongPtr[24] = TM_UL(0);
        bufULongPtr[25] = TM_UL(0);
        bufULongPtr[26] = TM_UL(0);
        bufULongPtr[27] = TM_UL(0);
        bufULongPtr[28] = TM_UL(0);
        bufULongPtr[29] = TM_UL(0);
        bufULongPtr[30] = TM_UL(0);
        bufULongPtr[31] = TM_UL(0);
        bufULongPtr += 32;
        length -= 32 * sizeof(tt32Bit);
    }
    while ( length >= 16 * sizeof(tt32Bit) )
    {
        bufULongPtr[0] = TM_UL(0);
        bufULongPtr[1] = TM_UL(0);
        bufULongPtr[2] = TM_UL(0);
        bufULongPtr[3] = TM_UL(0);
        bufULongPtr[4] = TM_UL(0);
        bufULongPtr[5] = TM_UL(0);
        bufULongPtr[6] = TM_UL(0);
        bufULongPtr[7] = TM_UL(0);
        bufULongPtr[8] = TM_UL(0);
        bufULongPtr[9] = TM_UL(0);
        bufULongPtr[10] = TM_UL(0);
        bufULongPtr[11] = TM_UL(0);
        bufULongPtr[12] = TM_UL(0);
        bufULongPtr[13] = TM_UL(0);
        bufULongPtr[14] = TM_UL(0);
        bufULongPtr[15] = TM_UL(0);
        bufULongPtr += 16;
        length -= 16 * sizeof(tt32Bit);
    }
    while ( length >= 8 * sizeof(tt32Bit) )
    {
        bufULongPtr[0] = TM_UL(0);
        bufULongPtr[1] = TM_UL(0);
        bufULongPtr[2] = TM_UL(0);
        bufULongPtr[3] = TM_UL(0);
        bufULongPtr[4] = TM_UL(0);
        bufULongPtr[5] = TM_UL(0);
        bufULongPtr[6] = TM_UL(0);
        bufULongPtr[7] = TM_UL(0);
        bufULongPtr += 8;
        length -= 8 * sizeof(tt32Bit);
    }
    while ( length >= 4 * sizeof(tt32Bit) )
    {
        bufULongPtr[0] = TM_UL(0);
        bufULongPtr[1] = TM_UL(0);
        bufULongPtr[2] = TM_UL(0);
        bufULongPtr[3] = TM_UL(0);
        bufULongPtr += 4;
        length -= 4 * sizeof(tt32Bit);
    }
    while ( length >= sizeof(tt32Bit) )
    {
        *bufULongPtr++ = TM_UL(0);
        length -= sizeof(tt32Bit);
    }        
    bufCharPtr = (char TM_FAR *)bufULongPtr;
    while ( length != 0 )
    {
        *bufCharPtr++ = (char)0;
        length--;
    }
#endif /* TM_TMS320_C3_C5 */    

}

#ifdef TM_TMS320_C3_C5

void tfByteByByteCopy(int* srcAddr, int srcOffset, int* destAddr,
                      int destOffset, int length) 
{
    unsigned int srcByte;
    int          index;

    for (index = 0; index < length; index++)
    {
/* manipulate src and dest words to implement the copy*/

/* 1.) Retrieve the srcByte: shift contents of the srcAddr (word) to the right
 *   by (3-n)*8 (bits), where n is the srcOffset.  We implement the *8 using
 *   << 3. This makes the target byte the lsbyte.  Finally, mask off the
 *   leftmost 3 bytes. We end up with 0x000000XX, where XX is the target byte
 */
        srcByte = 
            ((*srcAddr) >> ((TM_DSP_ROUND_PTR - srcOffset) << 3)) & 0xff;

/* 2.) Zero out the destByte within the destAddr: take 0xff and left shift it by
 *   (3-n)*8 (bits), where n is the destOffset.  Then take the complement of
 *   this number.  Finally, AND it with the contents of the destAddr. This
 *   zeros out our destByte: 0xXX00XXXX (with 1 as our offset from the left)
 */
        (*destAddr) &= ~(0xff << ((TM_DSP_ROUND_PTR - destOffset) << 3));

/* 3.) Shift srcByte to same offset as the destByte: left shift srcByte by
 *   (3-n)*8 (bits), where n is the destOffset.  Then OR this result with the
 *   contents of the destAddr, which gives us a new word in destAddr with only
 *   the correct byte changed.  0x00XX0000 | 0x12005678 = 0x12XX5678
 */
        (*destAddr) |= srcByte << ((TM_DSP_ROUND_PTR - destOffset) << 3);

/* increment the src and dest offsets. If they exceed 3, 
 * reset offsets to 0 and increment the addresses
 */
        srcOffset++;
        if ( srcOffset > (TM_DSP_BYTES_PER_WORD - 1) )
        {
            srcOffset = 0;
            srcAddr++;
        }

        destOffset++;
        if ( destOffset > (TM_DSP_BYTES_PER_WORD - 1) )
        {
            destOffset = 0;
            destAddr++;
        }
    }
}

/* srcAddr and destAddr are memory addresses
 * srcOffset and destOffset are byte offsets (0-3)
 * length is number of bytes to be copied
 */
int tfMemCopyOffset(
    int * srcAddr, int srcOffset, int * destAddr, int destOffset, int length)
{
/* Number of full words to be copied*/
    int numWords;

/* make sure offsets are in range 0-3*/
    if (srcOffset<0 || srcOffset>3 || destOffset<0 || destOffset>3)
        return -1;

    numWords = length >> 2;

    if(srcOffset == destOffset)
    {
/* see if end of block is right aligned*/
        if(!((length + srcOffset) & 3))
        {
/* only full words to be copied*/
            if(srcOffset == 0)
            {
                tfBcopy(srcAddr, destAddr, numWords);
                return 0;
            }

/* first word is incomplete, but rest are full*/
/* use byte-by-byte copy for the first partial word*/
            tfByteByByteCopy(srcAddr, srcOffset, destAddr, destOffset,
                             4 - srcOffset);

/* use tfBcopy to move the remaining full words*/
            tfBcopy(++srcAddr, ++destAddr, numWords);
            return 0;
        }

/* see if beginning of block is word aligned*/
        if(srcOffset == 0)
        {
/* use tfBcopy to move the first full words*/
            tfBcopy(srcAddr, destAddr, numWords);

/* use byte-by-byte copy for the last partial word
 *   length to be copied = total num of bytes - (num full words * 4)
 */
            tfByteByByteCopy(srcAddr+numWords, 0, destAddr+numWords, 0,
                             length - (numWords<<2));
        }
        else
        {
/* use byte-by-byte copy for first partial word*/
            tfByteByByteCopy(srcAddr, srcOffset, destAddr, destOffset,
                             4-srcOffset);

/* redefine numWords:
 *   first take off the first partial word
 *      :srcOffset - 4  clears the first word
 *      add this to total num of bytes to get bytes in rest of block
 *      then divide by 4 (to get whole 32bit words)
 */
            numWords = (length + srcOffset - 4) >> 2;

/* use tfBcopy for middle block*/
            tfBcopy(++srcAddr, ++destAddr, numWords);

/* use byte-by-byte copy for last partial word*/
            tfByteByByteCopy(srcAddr+numWords, srcOffset, destAddr+numWords,
                        destOffset, length + srcOffset - 4 - (numWords<<2));
        }
    }
    else
    {
        tfByteByByteCopy(srcAddr, srcOffset, destAddr, destOffset, length);
            return 0;
    }

    return 0;
}

void tfBcopyToPacked(const void * sourcePtr,
                     void *       destPtr,
                     unsigned int length,
                     unsigned int dstOffset)
{
    unsigned int   srcIndex;
    unsigned int   inWord;
    unsigned int   outWord;
    unsigned int * sourceWordPtr;
    unsigned int * destWordPtr;

    sourceWordPtr = (unsigned int *) sourcePtr;
    destWordPtr   = (unsigned int *) destPtr;

    for (srcIndex=0;srcIndex < length; srcIndex++)
    {

/* Read current source and destination words */
        inWord   = sourceWordPtr[srcIndex];
        outWord  = *destWordPtr;

/* Clear and set current byte in destination word */
        outWord &= ~(0xff << ((TM_DSP_ROUND_PTR - dstOffset) << 3));
        outWord |= (inWord << ((TM_DSP_ROUND_PTR - dstOffset) << 3));
        *destWordPtr = outWord;

/* 
 * Move to next destination byte.  If we've reached the end of a word, move
 * on to the next one and reset our offset count.
 */
        dstOffset++;
        if (dstOffset >= TM_DSP_BYTES_PER_WORD)
        {
            dstOffset = 0;
            destWordPtr++;
        }

    }

}

void tfBcopyToUnpacked(const void * sourcePtr,
                       void *       destPtr,
                       unsigned int length)
{
    unsigned int   dstIndex;
    int            srcOffset;
    unsigned int   inWord;
    unsigned int   outWord;
    unsigned int * sourceWordPtr;
    unsigned int * destWordPtr;

    sourceWordPtr = (unsigned int *) sourcePtr;
    destWordPtr   = (unsigned int *) destPtr;
    srcOffset     = 0;

    for (dstIndex=0; dstIndex < length; dstIndex++)
    {

/* Get current byte from the current source word, and set the dest word */
        inWord  = *sourceWordPtr;
        outWord = (inWord >> ((TM_DSP_ROUND_PTR - srcOffset) << 3)) & 0xff;
        destWordPtr[dstIndex] = outWord;

/* 
 * Move to next source byte.  If we've reached the end of the word, move to next
 * one and reset offset count.
 */
        srcOffset++;
        if (srcOffset >= TM_DSP_BYTES_PER_WORD)
        {
            srcOffset = 0;
            sourceWordPtr++;
        }
    }


}
#endif  
/* TM_TMS320_C3_C5 */

