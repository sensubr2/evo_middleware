/*****************************************************************************
*  Copyright (c) 2017  : Cisco Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : Download
*  File Name        : ndldvi.c
*  Author           : Sunil Sasanapuri
*  Originated       :
*
*  Description      : flash routines
*
******************************************************************************/

/* General includes */
#include "type.h"

/* HDI includes */
#include "hdiboot.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "corejump.h"

/* Intramodule includes */
#include "ndldend.h"
#include "ndldcrc.h"
#include "ndldfdca.h"
#include "ndldflsh.h"


/***************************************************************************
 Function Name	: GetSoftwareFlashAddr
 Description    : Get pointer to writable flash area
 Pre            : flash descriptor address stored in jump table
 Post           : pointer set to writable flash area
 Parameters:    : flash_addr - pointer to writable flash area (OUT)
 Global Effects : None
 Returns:       : None
 ***************************************************************************/
void GetSoftwareFlashAddr(UBYTE **flash_addr)
{
    LONG addr = 0;
    GetWpVersionInfoFlashHeader(&addr);
    *flash_addr = (UBYTE *)addr;
}

/***************************************************************************
 Function Name	: GetBL2FlashAddr
 Description    : Get pointer to writable flash area for BL2
 Pre            : flash descriptor address stored in jump table
 Post           : pointer set to writable flash area
 Parameters:    : flash_addr - pointer to writable flash area (OUT)
 Global Effects : None
 Returns:       : None
 ***************************************************************************/
STATUS GetBL2FlashAddr(UBYTE **flash_addr)
{
    STATUS status = NOT_OK;
    /* Incase of VI, we always treat as single Flash Header simulation.
       So returning NOT_OK */
    return status;
}

/***************************************************************************
 Function Name	: ValidFlashHeader
 Description    : Validate flash header
 Pre            : None
 Post           : Flash header validated
 Parameters     : ptr_flash - address of the flash header (IN)
                  flash_hdr is the flash header read (OUT)
 Global Effects : None
 Returns:       : TRUE if flash header is valid
                  FALSE otherwise
 ***************************************************************************/
BOOLEAN ValidFlashHeader(UBYTE *ptr_flash, FLASH_HDR *flash_hdr)
{
    USHORT  bytes = 0;
    BOOLEAN flash_header_valid = FALSE;

    GetUshortFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1],
                           &flash_hdr->software_version_id);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1],
                       &flash_hdr->software_version_id_bl2);

#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1],
                       &flash_hdr->software_version_id_bl2cfg);

    bytes += 2;

    GetUshortFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1],
                       &flash_hdr->software_version_id_bl3);
#endif



    flash_header_valid = TRUE;

    return (flash_header_valid);
}

