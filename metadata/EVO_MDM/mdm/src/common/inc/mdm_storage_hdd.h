/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name             : MDM
*  Task/Module Name         : MDM Image Manager Interface Defines
*  File Name                  : mdm_storage.h
*  Author                      : Shruthi G M
*  Originated                 : 15/03/2013
*  Description               : MDM Image Manager Interface Defines
*
*******************************************************************************/
#ifndef __INC_MDM_STORAGE_HDD__
#define __INC_MDM_STORAGE_HDD__



MDM_INT_STATUS MDM_HDD_InternalClientRegister(MDM_STORAGE_CLBK storage_clblk);

MDM_INT_STATUS MDM_HDD_InternalClientDeRegister(MDM_STORAGE_CLBK storage_clblk);

MDM_INT_STATUS MDM_HDD_ComponentRegister(void);

MDM_INT_STATUS MDM_HDD_GetStorageState(void);

MDM_INT_STATUS MDM_HDD_AcknowledgeDiskSuspend(void);

MDM_INT_STATUS MDM_HDD_AcknowledgeDiskStop(void);

MDM_INT_STATUS MDM_HDD_CreateDirectory(uint8_t*  directory_path);

MDM_INT_STATUS MDM_HDD_DeleteDirectory(
                                        uint8_t *directory_path,
                                        MDM_STORAGE_CLBK storage_clblk);

MDM_INT_STATUS MDM_HDD_DirActionClbk(SAM_STATUS status, SAMRmDirPL* payload);

MDM_INT_STATUS MDM_HDD_ResumeDelDir(void);

MDM_INT_STATUS  MDM_HDD_GetStorageStatus(MDM_STORAGE_STATE *storage_state);

MDM_INT_STATUS MDM_HDD_RequestForSpinUpDown(bool to_be_spinned_down);


#endif /* __INC_MDM_STORAGE_HDD__ */
