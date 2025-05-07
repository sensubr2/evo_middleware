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
*  Task/Module Name    : 
*  File Name           : corejump.h
*  Author              : David Cox
*  Originated          :
*
*  Description         : Provides jump table address access routines
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   COXD  $$Date:   May 23 1997 18:27:56  $
*
******************************************************************************/

#ifndef _COREJUMP_H
#define _COREJUMP_H

extern void GetWpActiveFlash(LONG *addr);
extern void GetWpInactiveFlash(LONG *addr);
extern void GetWpEraseSector(LONG *addr);
extern void GetWpProgramFlash(LONG *addr);
extern void GetWpEraseInactive(LONG *addr);
extern void GetWpFlashAuthorise(LONG *addr);
extern void GetWpIrdType(ULONG *addr);
extern void GetWpIrdCaNumber(ULONG *addr);
extern void GetWpSecureAddr(LONG *addr);
extern void GetWpStbBcaAddr(LONG *addr);
extern void GetWpFlashDescpAddr(LONG *addr);
extern void GetWpBL2FlashDescpAddr(LONG *addr);
extern void SetCoreJumpTableAddr(LONG jump_table_addr);

#ifdef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
extern void GetWpVersionInfoFlashHeader(LONG *addr);
#endif /* ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED */

#endif /* ifndef _COREJUMP_H */
