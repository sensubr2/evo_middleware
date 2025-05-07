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
*  File Name           : dldflash.c
*  Author              : David Cox
*  Originated          :
*
*  Description         : flash routines
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   PARSONSI  $$Date:   28 Jul 2000 10:09:48  $
*
******************************************************************************/

#include "type.h"

#include "hditype.h"
#include "hdiboot.h"

#include "apitype.h"

#include "corejump.h"

#include "dldtype.h"
#include "dldendn.h"
#include "dldcrc.h"

#include "dldflash.h"

/* EXT function call (*(return type (*)(args prototypes))address) (args) */
#define EXT_FUNCTION(func_name, func_args, func_addr) \
                        func_name func_addr) func_args

/* (*(return type (*)(args prototypes)) for remote functions */
#define ERASE_SECTOR (*(HDI_STATUS (*)(UBYTE *, ULONG))
#define PROGRAM_FLASH (*(HDI_STATUS (*)(UBYTE *, UBYTE *, ULONG, ULONG))
#define ERASE_INACTIVE (*(HDI_STATUS (*)(ULONG))
#define FLASH_AUTHORISE (*(HDI_STATUS (*)(ULONG *))


static void GetFlashDescp(FLASH_DESCP **flash_descp);

static void GetFlashDescp(FLASH_DESCP **flash_descp)
{
  LONG addr;

  GetWpFlashDescpAddr(&addr);
  *flash_descp = (FLASH_DESCP *)addr;
}

void GetFlashMainCodeAddr(UBYTE **main_code_addr)
{
  FLASH_DESCP *flash_descp;

  GetFlashDescp(&flash_descp);
  *main_code_addr = (UBYTE *)flash_descp->start_main_code;
}

void GetFlashWriteAreaAddr(UBYTE **write_area_addr)
{
  FLASH_DESCP *flash_descp;

  GetFlashDescp(&flash_descp);
  *write_area_addr = (UBYTE *)flash_descp->start_write_area;
}

void GetFlashWriteAreaSize(ULONG *write_area_size)
{
  FLASH_DESCP *flash_descp;

  GetFlashDescp(&flash_descp);
  *write_area_size = flash_descp->size_write_area;
}

/***************************************************************************
 Function Name	: R_EraseSector
 Description	: Erase a sector by calling an external function
 Pre         	: External function to erase sector is available
                  address is non-null and is in the inactive flash chip
 Post           : Sector containing address is erased
 Parameters:    : addr is an address in the sector of the inactive flash to
                  be erased
 Global Effects : Sector in inactive flash chip is erased
 Returns:       : OK if the sector was erased
                  NOT_OK otherwise
 ***************************************************************************/

HDI_STATUS R_EraseSector(UBYTE *addr, ULONG authorisation)
{
  HDI_STATUS status = NOT_OK;
#ifndef STANDARD_RX
  LONG ext_fn_addr;
#endif /* #ifndef STANDARD_RX */

#ifndef STANDARD_RX
  GetWpEraseSector(&ext_fn_addr);
                                    /* call ext function to erase sector */
  status = EXT_FUNCTION(ERASE_SECTOR, 
                        (addr, authorisation), 
                        ext_fn_addr);
#else
  status = OK;         /* for testing of execution */
#endif /* #ifndef STANDARD_RX */

  return (status);
}

/***************************************************************************
 Function Name	: R_ProgramFlash
 Description	: Program flash chip at address given with a block of data
                  by calling an external function
 Pre         	: External function to program flash is available
                  address, flash address are non-null, length is non-zero
                  flash address is in the inactive flash chip
 Post           : block of data programmed into flash
 Parameters:    : flash_addr is the address in the inactive flash chip to
                  start programming from
                  addr is the address of the first byte in the block of data
                  length is the number of bytes to be programmed
 Global Effects : block of data programmed into flash
 Returns:       : OK if programming was successful,
                  NOT_OK otherwise
 ***************************************************************************/

STATUS R_ProgramFlash(UBYTE *flash_addr, 
                      UBYTE *addr, 
                      ULONG length, 
                      ULONG authorisation)
{
  HDI_STATUS status = NOT_OK;

#ifndef STANDARD_RX
  LONG ext_fn_addr;
#endif /* #ifndef STANDARD_RX */

#ifndef STANDARD_RX
  GetWpProgramFlash(&ext_fn_addr);
                                    /* call ext function to program flash */
  status = EXT_FUNCTION(PROGRAM_FLASH, 
                        (flash_addr, addr, length, authorisation), 
                        ext_fn_addr); 
#else
  status = OK;       /* for testing of execution */
#endif /* #ifndef STANDARD_RX */

  return (status);
}

/***************************************************************************
 Function Name	: R_EraseInactiveFlash
 Description	: Erase all the unprotected sectors in the inactive flash chip
                  by calling an external function
 Pre         	: Authorisation must be valid
                  External function is available
 Post           : All unprotected sectors in inactive flash chip erased
 Parameters:    : Authorisation
 Global Effects : All unprotected sectors in inactive flash chip erased
 Returns:       : OK if sectors have been erased,
                  NOT_OK otherwise                  
 ***************************************************************************/

HDI_STATUS R_EraseInactiveFlash(ULONG authorisation)
{
  HDI_STATUS status = NOT_OK;
#ifndef STANDARD_RX
  LONG ext_fn_addr;
#endif /* #ifndef STANDARD_RX */

#ifndef STANDARD_RX
  GetWpEraseInactive(&ext_fn_addr);
                                    /* call ext fn to erase inactive flash */
  status = EXT_FUNCTION(ERASE_INACTIVE, 
                        (authorisation), 
                        ext_fn_addr); 
#else
  status = OK;       /* for testing of execution */
#endif /* #ifndef STANDARD_RX */

  return (status);
}

/***************************************************************************
 Function Name	: R_FlashAuthorise
 Description	: Get flash programming/erasing key from external function
 Pre         	: External function is available
 Post           : Authorisation key acquired
 Parameters:    : Authorisation
 Global Effects : None
 Returns:       : OK
 ***************************************************************************/

HDI_STATUS R_FlashAuthorise(ULONG *authorisation)
{
  HDI_STATUS status;
#ifndef STANDARD_RX
  LONG ext_fn_addr;
#endif /* #ifndef STANDARD_RX */

#ifndef STANDARD_RX
  GetWpFlashAuthorise(&ext_fn_addr); /* call ext fn for flash authorisation */

  status = EXT_FUNCTION(FLASH_AUTHORISE, 
                        (authorisation), 
                        ext_fn_addr);
#else
  *authorisation = 0xaaaaaaaaL; /* for testing of execution */
  status = OK;
#endif /* #ifndef STANDARD_RX */

  return (status);
}

/***************************************************************************
 Function Name	: ReadFlashHeader
 Description	: Read header from flash chip
 Pre         	: None
 Post           : Flash header read from flash chip
 Parameters:    : ptr_flash is the address of the flash header to be read
                  flash_hdr is the flash header read
 Global Effects : None
 Returns:       : FLASH_HEADER_VALID if flash header is valid
                  FLASH_HEADER_INVALID otherwise
 ***************************************************************************/

STATUS ReadFlashHeader(UBYTE *ptr_flash, FLASH_HDR *flash_hdr)
{
  UBYTE bytes = 0;
  STATUS status;

  GetUshortFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                         &flash_hdr->software_version_id);
  bytes += 2;

  flash_hdr->download_version_id = ptr_flash[bytes++];

  GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                         ptr_flash[bytes+2], ptr_flash[bytes+3], 
                         (ULONG *)&flash_hdr->init_addr);
  bytes += 4;

  GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                         ptr_flash[bytes+2], ptr_flash[bytes+3], 
                         &flash_hdr->software_crc);
  bytes += 4;

  GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                         ptr_flash[bytes+2], ptr_flash[bytes+3], 
                         &flash_hdr->software_length);
  bytes += 4;

  flash_hdr->driver_version = ptr_flash[bytes++];

  GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                         ptr_flash[bytes+2], ptr_flash[bytes+3], 
                         &flash_hdr->software_checksum);
  bytes += 4;

  bytes = (UBYTE)(FLASH_HEADER_LENGTH-4); /* position of flash crc */

  GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                         ptr_flash[bytes+2], ptr_flash[bytes+3], 
                         &flash_hdr->flash_header_crc);
  bytes += 4;

  if (ValidateCrc(ptr_flash, 
                  (ULONG)(FLASH_HEADER_LENGTH-4),
                  flash_hdr->flash_header_crc) == TRUE)
  {
    status = FLASH_HEADER_VALID;
  }
  else
  {
    status = FLASH_HEADER_INVALID;
  }

  return (status);
}

/***************************************************************************
 Function Name	: WriteFlashHeader
 Description	: Write flash header to inactive flash chip
 Pre         	: Flash must have been previously erased
                  Authorisation is valid
 Post           : Flash header written to inactive flash chip
 Parameters:    : flash_hdr is the flash header to be written
 Global Effects : Flash header written to inactive flash chip
 Returns:       : OK if write was sucessful
                  NOT_OK if write was unsuccessful
 ***************************************************************************/

HDI_STATUS WriteFlashHeader(FLASH_HDR *flash_hdr, ULONG authorisation)
{
  UBYTE flash_hdr_buffer[FLASH_HEADER_LENGTH];

  UBYTE bytes;
  ULONG crc;
  HDI_STATUS status = NOT_OK;
  FLASH_DESCP *flash_descp;

  for (bytes = 0; bytes < FLASH_HEADER_LENGTH; bytes++) /* initialise buffer */
  {
    flash_hdr_buffer[bytes] = 0xff;
  }

  bytes = 0;

  PutUshortIntoTwoUbytes(flash_hdr->software_version_id, 
                         &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1]);
  bytes += 2;

  flash_hdr_buffer[bytes++] = flash_hdr->download_version_id;

  PutUlongIntoFourUbytes((ULONG)flash_hdr->init_addr, 
                         &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1], 
                         &flash_hdr_buffer[bytes+2], &flash_hdr_buffer[bytes+3]);
  bytes += 4;

  PutUlongIntoFourUbytes(flash_hdr->software_crc, 
                         &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1], 
                         &flash_hdr_buffer[bytes+2], &flash_hdr_buffer[bytes+3]);
  bytes += 4;

  PutUlongIntoFourUbytes(flash_hdr->software_length, 
                         &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1], 
                         &flash_hdr_buffer[bytes+2], &flash_hdr_buffer[bytes+3]);
  bytes += 4;

  flash_hdr_buffer[bytes++] = flash_hdr->driver_version;

  PutUlongIntoFourUbytes(flash_hdr->software_checksum, 
                         &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1], 
                         &flash_hdr_buffer[bytes+2], &flash_hdr_buffer[bytes+3]);
  bytes += 4;

  CalculateCrc(flash_hdr_buffer, (ULONG)FLASH_HEADER_LENGTH-4, &crc);
  StoreCrc(flash_hdr_buffer, (ULONG)FLASH_HEADER_LENGTH-4, crc); /* new crc */

  GetFlashDescp(&flash_descp);
  status = R_ProgramFlash((UBYTE *)flash_descp->start_write_area, 
                           flash_hdr_buffer, 
                           FLASH_HEADER_LENGTH, 
                           authorisation);
 
  return (status);
}

/***************************************************************************
 Function Name	: ValidateFlash
 Description	: Validate flash
 Pre         	: None
 Post           : Flash is validated
 Parameters:    : ptr_flash is the address of the flash header to be validated
 Global Effects : None
 Returns:       : FLASH_VALID if the flash is valid
                  FLASH_INVALID if the flash is invalid
                  FLASH_HEADER_VALID if the flash header is valid
                  FLASH_HEADER_INVALID if the flash header is invalid
 ***************************************************************************/

STATUS ValidateFlash(UBYTE *ptr_flash)
{
  FLASH_HDR flash_hdr;
  STATUS status;

  status = ReadFlashHeader(ptr_flash, &flash_hdr);

  if (status == FLASH_HEADER_VALID)
  {
    if (ValidateCrc(ptr_flash+FLASH_HEADER_LENGTH, 
                    flash_hdr.software_length, 
                    flash_hdr.software_crc) == TRUE)
    {
      status = FLASH_VALID;
    }
    else
    {
      status = FLASH_INVALID;
    }
  }

  return (status);
}
