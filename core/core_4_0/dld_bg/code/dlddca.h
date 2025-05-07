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
*  File Name           : dlddca.h
*  Author              : David Cox
*  Originated          : dca.h
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   COXD  $$Date:   Oct 07 1996 10:25:28  $
*
******************************************************************************/

#ifndef _DLDDCA_H
#define _DLDDCA_H

extern void SetDcaValidInactiveFlash(BOOLEAN inactive_flash_sw_valid);
extern void SwitchDcaActiveFlash(void);
extern void SetDcaUserPermissionGranted(BOOLEAN permission_granted);
extern void GetDcaUserPermissionGranted(BOOLEAN *permission_granted);
extern void GetDcaActiveFlashChip(UBYTE *active_flash);
extern STATUS NVM_ReadDataFromCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);
extern STATUS NVM_WriteDataToCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);

#endif /* ifndef _DLDDCA_H */
