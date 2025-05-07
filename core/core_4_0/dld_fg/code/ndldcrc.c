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
*  File Name           : dldcrc.c
*  Author              : David Cox
*  Originated          : crc.c
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   GALLIENP  $$Date:   28 Oct 1997 17:19:48  $
*
******************************************************************************/
#include <stdint.h>
#include "type.h"
#include "ndldcrc.h"


/* Name: ValidateCrc                                       */
/* Desc: Check that the CRC supplied matches the calculated*/
/*       CRC                                               */
/* Pre:  addr is non-null. Length is non-zero              */
/* Post: Returns TRUE if crc matches calculated CRC        */
/*               FALSE otherwise                           */

BOOLEAN ValidateCrc(UBYTE *addr, uint32_t length, uint32_t crc) 
{
    uint32_t actual_crc = 0;
    BOOLEAN crc_valid = FALSE;

    CalculateCrc(addr, length, &actual_crc);
    if (actual_crc == crc)
    {
        crc_valid = TRUE;
    }

    return (crc_valid);
}

/* Name: CalculateCrc                                      */
/* Desc: Calculate CRC from addr to addr+length-1          */
/* Pre:  addr is non-null. Length is non-zero              */
/* Post: Calculated CRC is returned as the crc parameter   */

void CalculateCrc(UBYTE *addr, uint32_t length, uint32_t *crc) 
{
#define CAL_MCRC(rem, dat) (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat) >> 4)) & 0x0f],\
                           (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat))) & 0x0f]
    static const uint32_t mmask_CRC[] =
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

    uint32_t offset = 0;

    *crc = 0xffffffffUL;
    for (offset = 0; offset < length; offset++)
    {
        CAL_MCRC (*crc, addr[offset]);
    }
}

/* Name: StoreCrc                                          */
/* Desc: Store CRC as 4 bytes beginning at baseaddr+offset */
/* Pre:  baseaddr+offset is non-null                       */
/*       CRC is value to be stored                         */
/* Post: CRC is stored as 4 bytes at baseaddr+offset       */
/*       onwards                                           */

void StoreCrc(UBYTE *baseaddr, uint32_t offset, uint32_t crc)
{
    UBYTE bytes= 0;

    for (bytes = 4; bytes != 0; bytes--)
    {
        baseaddr[offset+bytes-1] = (UBYTE)(crc & 0xff);
        crc = crc >> 8;
    }
}
