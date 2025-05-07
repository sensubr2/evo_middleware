/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldendn.c
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   GALLIENP  $$Date:   28 Oct 1997 17:19:54  $
*
******************************************************************************/
#include <stdint.h>

#include "type.h"

#include "ndldend.h"

/***************************************************************************
 Function Name	: GetValFromByteBits
 Description	: Process a byte to extract a bit field from it
 Pre            : bits_processed >= 0 && bits_processed <= 7
                  bits_wanted >= 0 && bits_wanted <= 7
          	  bits_processed + bits_wanted <= 8
 Post           : byte value returned which is the value the bit field would
                  have been had it been a single byte
                  e.g 101xxxxx returns 00000101
 Parameters:    : inbyte is the byte we want to extract bits from
                  bits_processed is the number of bits already processed which 
                  gives an offset to the next range of bits to process
                  bits_wanted is the number of bits to be extracted
 Global Effects : None
 Returns:       : byte representing bit field had it been a single byte
 ***************************************************************************/

UBYTE GetValFromByteBits(UBYTE inbyte,
                         UBYTE *bits_processed,
                         UBYTE bits_wanted)
{
  UBYTE BIT_VALUE[8] = {1, 2, 4, 8, 16, 32, 64, 128};
  UBYTE shift = 0, mask = 0, outval = 0, bits = 0;

  shift = (UBYTE)(8 - (*bits_processed+bits_wanted));    /* get shift factor */

  *bits_processed = (UBYTE)(*bits_processed + bits_wanted); /* inc bits procd */
  if (*bits_processed == 8)
  {
    *bits_processed = 0;                        /* reset bits processed */
  }

  for (bits = 0; bits < bits_wanted;  bits++)   /* set up bits wanted mask */
  {
    mask |= BIT_VALUE[bits];
  }

  outval = (UBYTE)((inbyte >> shift) & mask);   /* get bits wanted from byte */

  return (outval);                              /* return result */
}

/***************************************************************************
 Function Name	: GetUshortFromTwoUbytes (endian independent)
 Description	: Combine two bytes MSB and LSB to form a short
 Pre         	: in_byte1 is the MSB, in_byte2 is the LSB
 Post           : short returned which is the result of the bytes combination 
 Parameters:    : in_byte1, in_byte2 are MSB, LSB of the new short respectively
 Global Effects : None
 Returns:       : A short which is the result of combining the two bytes
 ***************************************************************************/

void GetUshortFromTwoUbytes(UBYTE in_byte1, UBYTE in_byte2, USHORT *out_short)
{
  *out_short = (USHORT)(((USHORT)in_byte1 << 8) | (USHORT)in_byte2);
}

/***************************************************************************
 Function Name	: GetUlongFromFourUbytes (endian independent)
 Description	: Combine four bytes MSB to LSB to form a long
 Pre         	: byte1 is the MSB through to byte4 which is the LSB
 Post           : long returned which is the result of the bytes combination 
 Parameters:    : in_byte1 to in_byte4 are the MSB to the LSB of the new long
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

void GetUlongFromFourUbytes(UBYTE in_byte1, UBYTE in_byte2, UBYTE in_byte3, UBYTE in_byte4, uint32_t *out_long)
{
  *out_long = ((uint32_t)in_byte1 << 24) | ((uint32_t)in_byte2 << 16) | ((uint32_t)in_byte3 << 8) | (uint32_t)in_byte4;
}

/***************************************************************************
 Function Name	: PutUshortIntoTwoUbytes (endian independent)
 Description	: Extract two bytes MSB and LSB from a short
 Pre         	: short to extract bytes from
 Post           : out_byte1 is the MSB, out_byte2 is the LSB
 Parameters:    : out_byte1, out_byte2 are MSB, LSB of the in_short 
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

void PutUshortIntoTwoUbytes(USHORT in_short, UBYTE *out_byte1, UBYTE *out_byte2)
{
  *out_byte1 = (UBYTE)(in_short >> 8);
  *out_byte2 = (UBYTE)(in_short & 0xff);
}

/***************************************************************************
 Function Name	: PutUlongIntoFourUbytes (endian independent)
 Description	: Extract four bytes MSB to LSB from a long
 Pre         	: long to extract the four bytes from 
 Post           : out_byte1 is the MSB through to out_byte4 which is the LSB
 Parameters:    : out_byte1 to out_byte4 are the MSB to the LSB of the in_long
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

void PutUlongIntoFourUbytes(uint32_t in_long, UBYTE *out_byte1, UBYTE *out_byte2, UBYTE *out_byte3, UBYTE *out_byte4)
{
  *out_byte1 = (UBYTE)(in_long >> 24);         
  *out_byte2 = (UBYTE)((in_long >> 16) & 0xff);
  *out_byte3 = (UBYTE)((in_long >> 8) & 0xff); 
  *out_byte4 = (UBYTE)(in_long & 0xff);        
}
