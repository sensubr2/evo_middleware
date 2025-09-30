/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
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
*  File Name           : hdiboot.h
*  Author              : 
*  Originated          :
*
*  Description         : HDI interface between CORE and WP drivers
*                      : NOTE:  This file must not change
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   BERRYW  $$Date:   Apr 30 2001 10:57:38  $
*
******************************************************************************/

#ifndef _HDIBOOT_H
#define _HDIBOOT_H

/* 
   return codes from wp functions:

   HDIWPGetFlashAuthorisation, 
   HDIWPEraseSector, HDIWPEraseInactiveFlash, 
   HDIWPProgramFlash
*/

#define AUTHORISATION_ERROR     (16)
#define WRITE_PROTECTED_SECTOR  (17)


/* flash sector description */
typedef struct sector_descp
{
  void  *start_sector;
  ULONG size_sector;
} SECTOR_DESCP;


/* flash description */
typedef struct flash_descp
{
  void         *start_main_code;
  void         *start_write_area;
  ULONG        size_write_area;
  USHORT       sectors;
  SECTOR_DESCP *sector_table_p;
} FLASH_DESCP;

#endif /* #ifndef _HDIBOOT_H */

