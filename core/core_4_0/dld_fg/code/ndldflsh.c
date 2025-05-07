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
*  Project Name     : CORE
*  Task/Module Name : Download
*  File Name        : ndldflsh.c
*  Author           : David Cox
*  Originated       :
*
*  Description      : flash routines
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   prathimak  $$Date:   Jul 31 2007 15:28:48  $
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

#define SKIP_BYTES_SOFTWARE_VERSION_2 (261)

/***************************************************************************
 Function Name  : GetFlashDescp
 Description    : Get pointer to writable flash area
 Pre            : flash descriptor address stored in jump table
 Post           : pointer set to writable flash area
 Parameters:    : flash_addr - pointer to writable flash area (OUT)
 Global Effects : None
 Returns:       : None
 ***************************************************************************/
static void GetFlashDescp(FLASH_DESCP **flash_descp)
{
  LONG addr;

  GetWpFlashDescpAddr(&addr);
  *flash_descp = (FLASH_DESCP *)addr;
}

/***************************************************************************
 Function Name  : GetBL2FlashDescp
 Description    : Get pointer to writable flash area of BL2
 Pre            : flash descriptor address stored in jump table
 Post           : pointer set to writable flash area
 Parameters:    : flash_addr - pointer to writable flash area (OUT)
 Global Effects : None
 Returns:       : None
 ***************************************************************************/
static void GetBL2FlashDescp(FLASH_DESCP **flash_descp)
{
    LONG addr;

    GetWpBL2FlashDescpAddr(&addr);
    *flash_descp = (FLASH_DESCP *)addr;
}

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
  FLASH_DESCP *flash_descp;

  GetFlashDescp(&flash_descp);
  *flash_addr = (UBYTE *)flash_descp->start_write_area;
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
    FLASH_DESCP *flash_descp;
    STATUS status = NOT_OK;

    GetBL2FlashDescp(&flash_descp);
    if(flash_descp != NULL)
    {
        *flash_addr = (UBYTE *)flash_descp->start_write_area;
        status = OK;
    }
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
    USHORT bytes = 0;
    USHORT bytes_used;
    BOOLEAN flash_header_valid = FALSE;
    UBYTE *flash_hdr_addr;

    GetUshortFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1],
                           &flash_hdr->software_version_id);
    bytes += 2;

    flash_hdr->download_version_id = ptr_flash[bytes++];

    bytes++; /* Skip reserved byte */

    BytesToFdca(&ptr_flash[bytes], &flash_hdr->last_dld_fdca, &bytes_used);
    bytes += bytes_used;

    /*If the loader supports dual flash header the BL2 software version
      won't be available in the same flash header. Seperate flash headers
      will be available for MRS and BL2*/
    if(GetBL2FlashAddr(&flash_hdr_addr) != OK)
    {
#ifdef ENHANCED_BOOTLOADER
        /* Read SW version for BL 2 - Reserved incase of NDS FGDL */
        bytes += SKIP_BYTES_SOFTWARE_VERSION_2;

        GetUshortFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1],
                               &flash_hdr->software_version_id_bl2);
#endif /* ENHANCED_BOOTLOADER */
    }

#ifndef IGNORE_FLASH_HDR_CRC_FOR_DLD
    bytes = (USHORT)(FLASH_HEADER_LENGTH - 4); /* position of flash crc */

    GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1],
                         ptr_flash[bytes+2], ptr_flash[bytes+3],
                         &flash_hdr->flash_header_crc);

    flash_header_valid = ValidateCrc(ptr_flash, (uint32_t)(FLASH_HEADER_LENGTH-4),
                                   flash_hdr->flash_header_crc);
#else
    flash_header_valid = TRUE;
#endif

    return (flash_header_valid);
}

