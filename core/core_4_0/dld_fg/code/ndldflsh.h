/*****************************************************************************
*  Copyright (c) 1996-99  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : New Download
*  File Name           : ndldflsh.h
*  Author              : David Cox
*  Originated          : dldflash.h
*
*  Description         : Flash Header definition
*                      : CORE 4 ONLY - we don't have to worry about the previous version of this structure
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   prathimak  $$Date:   Jul 25 2007 10:43:02  $
*
******************************************************************************/

#ifndef NDLDFLSH_INCLUDED
#define NDLDFLSH_INCLUDED

#ifdef ENHANCED_BOOTLOADER
#define FLASH_HEADER_LENGTH             (0x300)
#else /* ! ENHANCED_BOOTLOADER */
#define FLASH_HEADER_LENGTH             (0x180)
#endif /* ENHANCED_BOOTLOADER */

typedef struct
{
    USHORT software_version_id;
    UBYTE download_version_id;
    /* In case of dual flash header, seperate flash headers are allocated for MRS and BL2 and
       their respective version id is denoted by 'software_version_id'.
       Thus the below field will not be considered in case we are using dual flash header loader
    */
    USHORT software_version_id_bl2; /* Reserved in case of NDS BL */
    USHORT software_version_id_bl2cfg;
    USHORT software_version_id_bl3;
    DLD_FDCA last_dld_fdca;
    ULONG   flash_header_crc;
} FLASH_HDR;

extern void GetSoftwareFlashAddr(UBYTE **flash_addr);
extern STATUS GetBL2FlashAddr(UBYTE **flash_addr);
extern BOOLEAN ValidFlashHeader(UBYTE *ptr_flash, FLASH_HDR *flash_hdr);

#endif /* ! NDLDFLSH_INCLUDED */

