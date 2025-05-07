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
*  File Name           : dldflash.h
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
*  $Revision:   1.3  $$Author:   COXD  $$Date:   May 29 1997 14:19:48  $
*
******************************************************************************/

#ifndef _DLDFLASH_H
#define _DLDFLASH_H

#undef STANDARD_RX

typedef struct
{
        USHORT  software_version_id;
        UBYTE   download_version_id;
        LONG    init_addr;
        ULONG   software_crc;
        ULONG   software_length;
        UBYTE   driver_version;
        ULONG   software_checksum;
        ULONG   flash_header_crc;
} FLASH_HDR;

#ifdef  DLD_MTH
#define FLASH_HEADER_LENGTH     (sizeof(FLASH_HDR))
#else
#define FLASH_HEADER_LENGTH     (0x20)
#endif /* ifdef DLD_MTH */

extern void GetFlashMainCodeAddr(UBYTE **main_code_addr);
extern void GetFlashWriteAreaAddr(UBYTE **write_area_addr);
extern void GetFlashWriteAreaSize(ULONG *write_area_size);
extern HDI_STATUS R_EraseSector(UBYTE *addr, ULONG authorisation);
extern HDI_STATUS R_ProgramFlash(UBYTE *flash_addr, UBYTE *addr, ULONG length, ULONG authorisation);
extern HDI_STATUS R_EraseInactiveFlash(ULONG authorisation);
extern HDI_STATUS R_FlashAuthorise(ULONG *authorisation);
extern STATUS ReadFlashHeader(UBYTE *ptr_flash, FLASH_HDR *flash_hdr);
extern STATUS ValidateFlash(UBYTE *ptr_flash);
extern HDI_STATUS WriteFlashHeader(FLASH_HDR *flash_hdr, ULONG authorisation);

#endif /* ifndef _DLDFLASH_H */
