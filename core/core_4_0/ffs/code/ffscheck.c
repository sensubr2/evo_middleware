/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Flash Filing System (FFS)
*  File Name           :  ffscheck.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS checksum calculator.
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
*
*****************************************************************************/

#ifdef FFS_USED

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "apitype.h"
#include "api_ffs.h"

/* Intermodule includes */
#include "ffs.h"

/* Intramodule includes */
#include "ffs_int.h"

#ifdef FFS_CRC_ENABLED
#define FOUR_KB (4 * 1024)
static UBYTE f_buffer_for_crc_calc[FOUR_KB];

/* Name: CalculateCrc                                      */
/* Desc: Calculate CRC from addr to addr+length-1          */
/* Pre:  addr is non-null. Length is non-zero              */
/* Post: Calculated CRC is returned as the crc parameter   */

ULONG ffs_CalcCrc(UBYTE *data, ULONG NumberOfBytes, ULONG CRCRemainder)
{
#define CAL_MCRC(rem, dat) (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat) >> 4)) & 0x0f],\
		           (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat))) & 0x0f]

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
    ULONG length;

    do
    {
        length = (NumberOfBytes / FOUR_KB ) ? FOUR_KB : (NumberOfBytes % FOUR_KB );
        memcpy((void *)f_buffer_for_crc_calc,data,length);
        for(offset = 0; offset < length; offset++)
        {
            CAL_MCRC (CRCRemainder, f_buffer_for_crc_calc[offset]);
        }
        data += length;
    }
    while(NumberOfBytes -= length);

    return CRCRemainder;
}

/* Name: StoreCrc                                          */
/* Desc: Store CRC as 4 bytes beginning at baseaddr+offset */
/* Pre:  baseaddr+offset is non-null                       */
/*       CRC is value to be stored                         */
/* Post: CRC is stored as 4 bytes at baseaddr+offset       */
/*       onwards                                           */

void ffs_StoreCrc(UBYTE *baseaddr, ULONG offset, ULONG crc)
{
  UBYTE bytes;

  for (bytes = 4; bytes != 0; bytes--)
  {
	baseaddr[offset+bytes-1] = (UBYTE)(crc & 0xff);
    crc = crc >> 8;
  }
}

#endif /* FFS_CRC_ENABLED */

/****************************************************************************
 *
 *  Function Name : ffs_CalcChecksum
 *  Description   : Calculates the checksum for the spcified data.
 *                  The data can be provided in up to two parts.  The second
 *                  payload is optional.
 *                  The checksum is calculated modulo 256 and after the
 *                  calculation the MSB is set to 0.  Effectively modulo 128.
 *
 *  Arguments In  : payload1    Pointer to the first payload.
 *                  length1     Byte length of payload 1.
 *                  payload2    Pointer to the second payload.
 *                  length2     Byte length of payload 2.
 *
 *  Modifies      :
 *
 *  Returns       : 8-bit checksum value with MSB set to 0.
 *
 ******************************************************************************/
#ifdef FFS_CRC_ENABLED
ULONG ffs_CalcChecksum(const void *payload1, const ULONG length1,
                       const void *payload2, const ULONG length2)
{
	ULONG CRCRemainder = 0xFFFFFFFF;

	if(payload1)
	{
		CRCRemainder = ffs_CalcCrc( (UBYTE *)payload1, length1, CRCRemainder);
	}

	if(payload2)
	{
		CRCRemainder = ffs_CalcCrc( (UBYTE *)payload2, length2, CRCRemainder);
	}
	return CRCRemainder;
}

#else

UBYTE ffs_CalcChecksum(const void *payload1, const ULONG length1,
                       const void *payload2, const ULONG length2)
{
    UBYTE checksum = 0;
    ULONG i;
    UBYTE *data;

    /* Sum up the payload1 bytes */
    data = (UBYTE*)payload1;
    for (i = 0; i < length1; i++)
    {
        checksum += data[i];
    }

    /* Sum up the payload2 bytes */
    if (payload2 != 0)
    {
        data = (UBYTE*)payload2;
        for (i = 0; i < length2; i++)
        {
            checksum += data[i];
        }
    }

    /* We return the bit-inverse of the checksum value to ensure that a string
     * of 0 values is not checksumed to be 0. */
    checksum = ~checksum;

    /* Set MSB to 0 */
    checksum &= 0x7f;

    return checksum;
}
#endif /* FFS_CRC_ENABLED */

/****************************************************************************
 *
 *  Function Name : ffs_VerifyChecksum
 *  Description   : Verifies the checksum in the specified journal is
 *                  correct.  Not all journals have checksums, so if a journal
 *                  without a checksum is verified by this function it shall
 *                  always return TRUE.
 *
 *  Arguments In  : header      Pointer to the FFS journal
 *
 *  Modifies      :
 *
 *  Returns       : TRUE if the checksum is correct.
 *                  FALSE if the checksum is incorrect.
 *
 ******************************************************************************/
BOOLEAN ffs_VerifyChecksum(FFS_JOURNAL *header)
{
    BOOLEAN ret = FALSE;
    ULONG length;

    switch (header->journal_type)
    {
        case FFS_JTYPE_DELETED_FILE:
        case FFS_JTYPE_FILE:
        {
#ifndef FFS_CRC_ENABLED
            if ((header->file.checksum & 0x80) == 0x80)   /* MSB set? */
            {
                ret = FALSE;
            }
            else
#endif /* !FFS_CRC_ENABLED */
            {
                length = (&header->file.filename[0] - (UBYTE*)&header->file.file_id)
                            + header->file.filename_length;
                            
                if ((header->file.filename_length <= FFS_MAX_FILENAME_LENGTH)
                    && (ffs_CalcChecksum(&header->file.file_id,length,0,0) == header->file.checksum))
                {
                    ret = TRUE;
                }
                else
                {
                    ret = FALSE;
                }
            }
        }
        break;

        case FFS_JTYPE_FILE_DATA:
        {
#ifndef FFS_CRC_ENABLED
            if ((header->file_data.checksum & 0x80) == 0x80)   /* MSB set? */
            {
                ret = FALSE;
            }
            else
#endif /* !FFS_CRC_ENABLED */
            {
                length = (&header->file_data.data[0] - (UBYTE*)&header->file_data.file_id)
                            + header->file_data.data_length;

                if (ffs_CalcChecksum(
                    &header->file_data.file_id,length,0,0) == header->file_data.checksum)
                {
                    ret = TRUE;
                }
                else
                {
                    ret = FALSE;
                }
            }
        }
        break;

        case FFS_JTYPE_COMPACT_FILE_DATA:
        {
#ifndef FFS_CRC_ENABLED
            if ((header->compact_file_data.checksum & 0x80) == 0x80)   /* MSB set? */
            {
                ret = FALSE;
            }
            else
#endif /* !FFS_CRC_ENABLED */
            {
                length = (&header->compact_file_data.data[0] - (UBYTE*)&header->compact_file_data.relative_offset)
                        + header->compact_file_data.data_length;

                if (ffs_CalcChecksum(
                    &header->compact_file_data.relative_offset,
                    length,
                    0,
                    0) == header->compact_file_data.checksum)
                {
                    ret = TRUE;
                }
                else
                {
                    ret = FALSE;
                }
            }
        }
        break;

        default:
        ret = TRUE;
        break;
    }

    return ret;
}

#endif /* FFS_USED */

