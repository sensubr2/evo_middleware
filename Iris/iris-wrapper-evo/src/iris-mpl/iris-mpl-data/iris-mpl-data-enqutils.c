/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    iris-mw
*  Task/Module Name    :    iris-impl
*  File Name           :    iris-mpl-data-enqutils.c
*  Author              :
*  Originated          :
*
*  Description         :    Implementation of nit section parsing
*
*
******************************************************************************/
#include "iris-mpl-data-enqutils.h"

const uint8_t IRIS_BIT_VALUES[] = {128, 64, 32, 16, 8, 4, 2, 1};
const uint8_t IRIS_BIT_MASK[]   = {0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE};

#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_IMPL_logging_id

/*******************************************************************************
 *
 * Function Name : IRIS_IMPL_ENQ_UTILS_RetrieveByteBitsFromSection
 * Description   : Retrieves a part of a byte from an array of bytes
 *
 * Parameters    : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number
 *                  of bits processed from array
 *                  uint8_t  Number of bits to be returned
 *
 * Changes       : uint16_t *bits_processed Pointer to the number of bits
 *                 processed from array
 * Returns       : uint16_t The bits in the byte required
 *
 ******************************************************************************/
uint8_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteBitsFromSection(uint8_t *inbytes,
                                                        uint16_t *bits_processed,
                                                        uint8_t bits_wanted)
{
    uint8_t outval = 0;
    uint16_t bits_used, byte_offset;
    uint16_t tot_bits, bit_shift, bits;
    uint8_t mask1= 0 ,mask2 = 0;
    uint16_t toutval = 0;

    byte_offset = (uint16_t)(bits_processed[0] >> BITS_TO_BYTES);
    bits_used =  (uint16_t)(bits_processed[0] & BITBYTE_MASK);
    if ((bits_wanted == BITS_IN_BYTE) && (bits_used == 0))
    {
        outval = inbytes[byte_offset];
    }
    else
    {
        tot_bits = (uint16_t)(bits_used + bits_wanted);
        if (tot_bits > BITS_IN_BYTE)
        {
            bit_shift = (uint16_t)(BITS_IN_SHORT - tot_bits);
            for (bits = bits_used; bits < BITS_IN_BYTE; bits++)
            {
                mask1 |= IRIS_BIT_VALUES[bits];
            }
            for (bits = BITS_IN_BYTE; bits < tot_bits; bits++)
            {
                mask2 |= IRIS_BIT_VALUES[bits - BITS_IN_BYTE];
            }
            toutval = (uint16_t)((inbytes[byte_offset] & mask1) * BYTE_OFFSET)
                                          + (inbytes[byte_offset + 1] & mask2);
            outval = (uint8_t)(( toutval >> bit_shift) & BYTE_MASK);
        }
        else
        {
            bit_shift = (uint16_t)(BITS_IN_BYTE - tot_bits);
            for (bits = bits_used; bits < tot_bits;  bits++)
            {
                mask1 |= IRIS_BIT_VALUES[bits];
            }
            outval = (uint8_t)(inbytes[byte_offset] & mask1);
            outval = (uint8_t)(outval >> bit_shift);
        }
    }
    bits_processed[0] += bits_wanted;

    return (outval);
}

/*******************************************************************************
*
* Function Name : IRIS_IMPL_ENQ_UTILS_RetrieveByteFromSection
* Description   : Retrieves a Byte from an array of bytes
*
* Parameters    : IN uint8_t *inbytes Pointer to the start of the array of bytes
*                 OUT uint16_t *bits_processed Pointer to the number
*                 of bits processed from array
*
* Changes       : uint16_t *bits_processed Pointer to the number of
*                 bits processed from array
* Returns       : uint8_t The uint8_t required
*
******************************************************************************/
uint8_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteFromSection(uint8_t *inbytes,
                                                    uint16_t *bits_processed)
{
    uint8_t outval;

    outval = inbytes[(bits_processed[0] >> BITS_TO_BYTES)];
    bits_processed[0] += BITS_IN_BYTE;

    return (outval);
}

/*******************************************************************************
 *
 *  Function Name : IRIS_IMPL_ENQ_UTILS_RetrieveThreeNibblesFromSection
 *  Description   : Retrieves Three Nibbles from an array of bytes
 *
 *  Parameters    : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of bits
 *                  processed from array
 *  Returns       : uint16_t The three nibbles required
 *
 ******************************************************************************/
uint16_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection(uint8_t *inbytes,
                                                             uint16_t *bits_processed)
{
    int16_t outval;
    uint16_t bits_used, byte_offset;
    uint16_t tot_bits, bit_shift, bits;
    uint8_t mask1= 0 ,mask2 = 0;

    byte_offset = (uint16_t)(bits_processed[0] >> BITS_TO_BYTES);
    bits_used = (uint16_t)(bits_processed[0] & BITBYTE_MASK);
    tot_bits = (uint16_t)(bits_used + BITS_IN_THREE_NIBBLES);
    bit_shift = (uint16_t)(BITS_IN_SHORT - tot_bits);

    for (bits = bits_used; bits < BITS_IN_BYTE;  bits++)
    {
        mask1 |= IRIS_BIT_VALUES[bits];
    }

    for (bits = BITS_IN_BYTE; bits < tot_bits; bits++)
    {
        mask2 |= IRIS_BIT_VALUES[bits - BITS_IN_BYTE];
    }
    outval = (uint16_t)((((inbytes[byte_offset] & mask1 ) * BYTE_OFFSET)
                        + (inbytes[byte_offset + 1] & mask2)) >> bit_shift);
    bits_processed[0] += BITS_IN_THREE_NIBBLES;

    return (outval);
}

/*******************************************************************************
 *
 *  Function Name : IRIS_IMPL_ENQ_UTILS_RetrieveShortFromSection
 *  Description   : Retrieves Short from an array of bytes
 *
 *  Parameters	  : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number
 *                  of bits processed from array
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of bits
 *                  processed from array
 *  Returns       : uint16_t The Short required
 *
 ******************************************************************************/
uint16_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection(uint8_t *inbytes, uint16_t *bits_processed)
{
    uint16_t outval;

    outval = (uint16_t)((inbytes[(bits_processed[0] >> BITS_TO_BYTES)] * BYTE_OFFSET)
            + inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1]);
    bits_processed[0] += BITS_IN_SHORT;

    return (outval);
}

/*******************************************************************************
 *
 *  Function Name : IRIS_IMPL_ENQ_UTILS_RetrieveShortBitsFromSection
 *  Description   : Retrieves Short from an array of bytes
 *
 *  Parameters	  : IN uint8_t *inbytes Pointer to the start of the array of bytes
 *                  OUT uint16_t *bits_processed Pointer to the number
 *                  of bits processed from array
 *                  uint8_t bits_wanted
 *
 *  Returns       : uint16_t The Short required
 *
 ******************************************************************************/
uint16_t IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortBitsFromSection(uint8_t *inbytes,
                                                          uint16_t *bits_processed,
                                                          uint8_t bits_wanted)
{
     uint16_t bit_shift = 0, bits = 0;
     uint16_t bits_used = 0 ;
     uint16_t outval = 0;
     uint16_t byte_offset=0;
     uint8_t mask1= 0 ,mask2 = 0;
     uint16_t tot_bits;



     byte_offset = ( bits_processed[0] >> 3 );
     bits_used =  ( bits_processed[0] & 7 );

     if ((bits_wanted == 16) && (bits_used == 0))
     {
          outval = (inbytes[byte_offset] * 256 )+ inbytes[byte_offset + 1 ];

     }
     else
     {
         if ((bits_used + bits_wanted) > 16)
         {
             outval = 0;
         }
         else
         {
             tot_bits = bits_used + bits_wanted;
             bit_shift = 16 - tot_bits;
             /* set up upper byte mask          */
             for (bits = bits_used; bits < 8;  bits++)
             {
                 mask1 |= IRIS_BIT_VALUES[bits];
             }
             /* set up lower byte mask               */
             for (bits = 8; bits < tot_bits;  bits++)
             {
                 mask2 |= IRIS_BIT_VALUES[bits - 8];
             }
             outval = ((inbytes[byte_offset] & mask1 ) * 256) + (inbytes[byte_offset + 1] & mask2);
             outval = (outval >> bit_shift);
         }
     }

    bits_processed[0] += bits_wanted ;

  return outval;

}
