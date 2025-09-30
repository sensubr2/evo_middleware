/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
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
*  File Name           : crc_util.c
*  Author              : Chris Power
*  Originated          : 5/10/01
*
*  Description         : This file contains general CRC manipulation functions
*                      : for use by the CA wrapper.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   POWERC  $$Date:   20 Dec 2001 12:08:14  $
*
******************************************************************************/
#include "type.h"
#include "ucos.h"
#include "gca_int.h"

#define CAL_MCRC(rem, dat) (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat) >> 4)) & 0x0f],\
                                    (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat))) & 0x0f]

#define CA_BYTE_OFFSET                     (256)
#define CA_SHORT_OFFSET                    (65536)
#define CA_LONG_OFFSET                     (16777216)

#define CA_BITBYTE_MASK                    (7)
#define CA_BYTE_MASK                       (0xff)

const UBYTE CA_BIT_VALUES[] = {128, 64, 32, 16, 8, 4, 2, 1};

/****************************************************************************
 *
 *  Function Name : Util_ValidateCrc
 *  Description   : This function is used to validate the crc of a stream
 *                : of data, it returns TRUE if the CRC passed is correct or
 *                : FALSE if the CRC is not correct.
 *
 *  Parameters    : UBYTE *addr     IN address of stream to check
 *                : ULONG length    IN length of data to check
 *                : ULONG crc       IN the CRC the caller believes is correct
 *  Pre           : addr is non-null. Length is non-zero
 *  Post          : Returns TRUE if crc matches calculated CRC  FALSE otherwise
 *
 *  Changes       : 
 *  Returns       : BOOLEAN
 *    
 ******************************************************************************/
BOOLEAN Util_ValidateCrc(UBYTE *addr, ULONG length, ULONG crc) 
{
  ULONG actual_crc;
  BOOLEAN crc_valid = FALSE;

  Util_CalculateCrc(addr, length, &actual_crc);
  
  if(actual_crc == crc)
  {
    crc_valid = TRUE;
  }

  return(crc_valid);
}

/****************************************************************************
 *
 *  Function Name : Util_CalculateCrc
 *  Description   : This function is used to calculate the crc of a stream
 *                : of data. Calculate CRC from addr to addr+length-1
 *
 *  Parameters    : UBYTE *addr
 *                : ULONG length
 *                : ULONG *crc
 *  Pre           : addr is non-null. Length is non-zero
 *  Post          : Calculated CRC is returned as the crc parameter
 *
 *  Changes       : 
 *  Returns       : BOOLEAN
 *    
 ******************************************************************************/
void Util_CalculateCrc(UBYTE *addr, ULONG length, ULONG *crc) 
{
  static const ULONG mmask_CRC[] =
  {
    0x00000000UL,
    0x04c11db7UL,
    0x09823b6eUL,
    0x0d4326d9UL,
    0x130476dcUL,
    0x17c56b6bUL,
    0x1a864db2UL,
    0x1e475005UL,
    0x2608edb8UL,
    0x22c9f00fUL,
    0x2f8ad6d6UL,
    0x2b4bcb61UL,
    0x350c9b64UL,
    0x31cd86d3UL,
    0x3c8ea00aUL,
    0x384fbdbdUL,
  };

  ULONG offset;

  *crc = 0xffffffffUL;
  for(offset = 0; offset < length; offset++)                 
  {
    CAL_MCRC (*crc, addr[offset]);
  }
}

/****************************************************************************
 *
 *  Function Name : Util_StoreCrc
 *  Description   : This function is used to store a crc to a stream, Store
 *                : CRC as 4 bytes beginning at baseaddr+offset
 *
 *  Parameters    : UBYTE *baseaddr
 *                : ULONG offset
 *                : ULONG crc
 *  Pre           : baseaddr+offset is non-null
 *                : CRC is value to be stored
 *  Post          : CRC is stored as 4 bytes at baseaddr+offset onwards
 *
 *  Changes       : baseaddr
 *  Returns       : BOOLEAN
 *    
 ******************************************************************************/
void Util_StoreCrc(UBYTE *baseaddr, ULONG offset, ULONG crc)
{
  UBYTE bytes;

  for (bytes = 4; bytes != 0; bytes--)
  {
    baseaddr[offset+bytes-1] = (UBYTE)(crc & 0xff);
    crc = crc >> 8;
  }
}

/****************************************************************************
 *
 *  Function Name : ReadUlong
 *  Description   : This function is used to generate a ULONG from the
 *                : inbytes big-endian stream, this is processor indipendant,
 *                : however does assume a big-endian data stream.
 *
 *  Parameters    : UBYTE *inbytes
 *                : USHORT *bytes_processed
 *  Pre           : inbytes is non-null
 *  Post          : returns a ULONG generated from 4 bytes of inbyte stream
 *                : and increments bytes_processed
 *
 *  Changes       : 
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG ReadUlong(UBYTE *inbytes, USHORT *bits_processed)
{
    ULONG outval;

    outval = (ULONG)((inbytes[bits_processed[0] >> CA_BITS_TO_BYTES    ] * CA_LONG_OFFSET) +
                     (inbytes[(bits_processed[0] >> CA_BITS_TO_BYTES) + 1] * CA_SHORT_OFFSET) +
                     (inbytes[(bits_processed[0] >> CA_BITS_TO_BYTES )+ 2] * CA_BYTE_OFFSET) +
                     (inbytes[(bits_processed[0] >> CA_BITS_TO_BYTES) + 3]));

    bits_processed[0] += CA_BITS_IN_LONG;
    
    return(outval);
}

#define LONG_MSB0(val)    ((UBYTE)((val & 0xFF000000) >> (3 * CA_BITS_IN_BYTE)))
#define LONG_MSB1(val)    ((UBYTE)((val & 0x00FF0000) >> (2 * CA_BITS_IN_BYTE)))
#define LONG_LSB1(val)    ((UBYTE) (val & 0x0000FF00) >> CA_BITS_IN_BYTE)
#define LONG_LSB0(val)    ((UBYTE) (val & 0x000000FF))

void WriteUlong(UBYTE *outbytes, USHORT *bits_processed, ULONG data)
{

    outbytes[ bits_processed[0] >> CA_BITS_TO_BYTES     ] = LONG_MSB0(data);
    outbytes[(bits_processed[0] >> CA_BITS_TO_BYTES) + 1] = LONG_MSB1(data);
    outbytes[(bits_processed[0] >> CA_BITS_TO_BYTES) + 2] = LONG_LSB1(data);
    outbytes[(bits_processed[0] >> CA_BITS_TO_BYTES) + 3] = LONG_LSB0(data);

    bits_processed[0] += CA_BITS_IN_LONG;
}

/****************************************************************************
 *
 *  Function Name : ReadUshort
 *  Description   : This function is used to generate a USHORT from the
 *                : inbytes big-endian stream, this is processor indipendant,
 *                : however does assume a big-endian data stream.
 *
 *  Parameters    : UBYTE *inbytes
 *                : USHORT *bytes_processed
 *  Pre           : inbytes is non-null
 *  Post          : returns a USHORT generated from 4 bytes of inbyte stream
 *                : and increments bytes_processed
 *
 *  Changes       : 
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT ReadUshort(UBYTE *inbytes, USHORT *bits_processed)
{
    USHORT outval;

    outval = (USHORT)((inbytes[bits_processed[0] >> CA_BITS_TO_BYTES] * CA_BYTE_OFFSET) +
                      (inbytes[bits_processed[0] >> CA_BITS_TO_BYTES]));

    bits_processed[0] += CA_BITS_IN_SHORT;
    
    return(outval);
}

#define SHORT_MSB(val)    ((UBYTE)((val & 0xFF00) >> CA_BITS_IN_BYTE))
#define SHORT_LSB(val)    ((UBYTE)(val  & 0x00FF))

void WriteUshort(UBYTE *outbytes, USHORT *bits_processed, USHORT data)
{

    outbytes[bits_processed[0] >> CA_BITS_TO_BYTES]       = SHORT_MSB(data);
    outbytes[(bits_processed[0] >> CA_BITS_TO_BYTES) + 1] = SHORT_LSB(data);

    bits_processed[0] += CA_BITS_IN_SHORT;
}

/****************************************************************************
 *
 *  Function Name : ReadUbyte
 *  Description   : This function is used to generate a UBYTE from the
 *                : inbytes big-endian stream, this is processor indipendant,
 *                : however does assume a big-endian data stream.
 *
 *  Parameters    : UBYTE *inbytes
 *                : USHORT *bytes_processed
 *  Pre           : inbytes is non-null
 *  Post          : returns a UBYTE generated from 4 bytes of inbyte stream
 *                : and increments bytes_processed
 *
 *  Changes       : 
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE ReadUbyte(UBYTE *inbytes, USHORT *bits_processed)
{
    UBYTE outval;

    outval = (UBYTE)(inbytes[bits_processed[0] >> CA_BITS_TO_BYTES]);

    bits_processed[0] += CA_BITS_IN_BYTE;
    
    return(outval);
}

void WriteUbyte(UBYTE *outbytes, USHORT *bits_processed, UBYTE data)
{
    outbytes[bits_processed[0] >> CA_BITS_TO_BYTES] = data;

    bits_processed[0] += CA_BITS_IN_BYTE;
}

/*******************************************************************************
 *
 *  Function Name : ReadNextXBits
 *  Description   : Retrieves a part of a long from an array of bytes, the
 *                : result should be cast by the caller to retrieve the
 *                : required data type, i.e. UBYTE, USHORT, ULONG.
 *
 *  Parameters    : UBYTE *inbytes          IN      stream of bytes
 *                : USHORT *bits_processed  IN/OUT  Position in stream
 *                : UBYTE bits_wanted       OUT     Number of bits wanted
 *
 *  Changes       : USHORT *bits_processed
 *  Returns       : ULONG
 *    
 ******************************************************************************/
ULONG ReadNextXBits(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted)
{
    ULONG outval = 0;
    ULONG temp_outval;
    USHORT bits_used;
    USHORT byte_offset;
    USHORT tot_bits;
    USHORT bit_shift;
    USHORT bits;
    UBYTE mask1 = 0;
    UBYTE mask2 = 0;
    UBYTE mask3 = 0;
    UBYTE mask4 = 0;

    byte_offset = (USHORT)(bits_processed[0] >> CA_BITS_TO_BYTES);
    bits_used = (USHORT)(bits_processed[0] & CA_BITBYTE_MASK);

    if((bits_wanted == CA_BITS_IN_LONG) && (bits_used == 0))
    {
        outval = (ULONG)((inbytes[byte_offset    ] * CA_LONG_OFFSET) +
                         (inbytes[byte_offset + 1] * CA_SHORT_OFFSET) +
                         (inbytes[byte_offset + 2] * CA_BYTE_OFFSET) +
                         (inbytes[byte_offset + 3]));
    }
    else
    {                                         
        tot_bits = (USHORT)(bits_used + bits_wanted);

        if(tot_bits <= CA_BITS_IN_LONG)
        {
            bit_shift = (USHORT)(CA_BITS_IN_LONG - tot_bits);

            for(bits = bits_used; bits < CA_BITS_IN_BYTE;  bits++)
            {
                mask1 |= CA_BIT_VALUES[bits];
            }

            if(tot_bits > CA_BITS_IN_SHORT)
            {
                mask2 = CA_BYTE_MASK;
            }
            else
            {
                for(bits = CA_BITS_IN_BYTE; bits < tot_bits;  bits++)
                {
                    mask2 |= CA_BIT_VALUES[bits - CA_BITS_IN_BYTE];
                }        
            }

            if(tot_bits > CA_BITS_IN_THREE_BYTES)
            {
                mask3 = CA_BYTE_MASK;
            }
            else
            {
                for(bits = CA_BITS_IN_SHORT; bits < tot_bits;  bits++)
                {
                    mask3 |= CA_BIT_VALUES[bits - CA_BITS_IN_SHORT];
                }        
            }

            for(bits = CA_BITS_IN_THREE_BYTES; bits < tot_bits;  bits++)
            {
                mask4 |= CA_BIT_VALUES[bits - CA_BITS_IN_THREE_BYTES];
            }        

            temp_outval = (((inbytes[byte_offset    ] & mask1) * CA_LONG_OFFSET) +
                           ((inbytes[byte_offset + 1] & mask2) * CA_SHORT_OFFSET) +
                           ((inbytes[byte_offset + 2] & mask3) * CA_BYTE_OFFSET) +
                            (inbytes[byte_offset + 3] & mask4));

            outval = temp_outval >> bit_shift;
        }
    }

    bits_processed[0] += bits_wanted;

    return(outval);
}

