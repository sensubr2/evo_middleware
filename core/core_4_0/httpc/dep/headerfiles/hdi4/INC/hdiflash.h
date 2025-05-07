/*****************************************************************************
*  Copyright (c) 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdiflash.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sundlee  $$Date:   Jan 30 2007 15:41:14  $
*
******************************************************************************/

#ifndef _HDIFLASH_H
#define _HDIFLASH_H

typedef struct flash_file_descp
{
  void         *reserved;
  void         *start_flash_file_area;
  ULONG        size_flash_file_area;
  USHORT       sectors;
  SECTOR_DESCP *sector_table_p;
} FLASH_FILE_DESCP;

extern HDI_STATUS HDIEraseSector(UBYTE *flash_data_p, ULONG authorisation);

extern HDI_STATUS HDIProgramFlash(UBYTE *flash_data_p, UBYTE *source_data_p, 
                                    ULONG length, ULONG authorisation);

extern HDI_STATUS HDIGetFlashAuthorisation(ULONG *authorisation_p);

extern HDI_STATUS HDIGetFlashFilingDescp( void **flash_descp_p);


#endif
