/******************************************************************************
*           Copyright (c) 2006       : CISCO
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PVR Wrap Catalog
*  Task/Module Name    :  Utility Module to divert Zapper/PVRLite/PVR
*  File Name           :  pvrwrap_ctlg.h
*  Author              :
*  Originated          :
*
*  Description         :  Interfaces to route zapper/pvrlite/pvr APIs
*******************************************************************************/

#ifndef _PVRWRAP_CTLG_H_
#define _PVRWRAP_CTLG_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#if ((!(defined FEATURE_USB_XTVLITE)) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
/*Zapper*/
#define PVR_WRAP_CTLG_Init                      PVRNVCTLG_Init
#define PVR_WRAP_CTLG_Synchronize               PVRNVCTLG_SyncPlannerDBWithNVRAM
#define PVR_WRAP_CTLG_AddEvent                  PVRNVCTLG_AddEventToCatalog
#define PVR_WRAP_CTLG_AddRBEvent                PVRNVCTLG_AddRBEventToCatalog
#define PVR_WRAP_CTLG_DeleteEvent               PVRNVCTLG_DeleteEventFromCatalog
#define PVR_WRAP_CTLG_DeleteItem                PVRNVCTLG_DeleteItemFromCatalog
#define PVR_WRAP_CTLG_UpdateContent             PVRNVCTLG_HandlePropertyUpdate
#define PVR_WRAP_CTLG_GetContent                PVRNVCTLG_GetContent
#define PVR_WRAP_CTLG_GetContentByProp          PVRNVCTLG_GetContentByProp
#define PVR_WRAP_CTLG_AddIpProgramItem          PVRNVCTLG_AddIPEventToCatalog
#define PVR_WRAP_CTLG_AddTranscodeItem          PVRNVCTLG_AddTranscodeToCatalog
#define PVR_WRAP_CTLG_StartProcess              PVRNVCTLG_StartChangeProcess
#define PVR_WRAP_CTLG_FinishProcess             PVRNVCTLG_FinishChangeProcess
#define PVR_WRAP_CTLG_GetContentResult          PVRNVCTLG_GetContentResult
#define PVR_WRAP_CTLG_Lock                      PVRNVCTLG_Lock
#define PVR_WRAP_CTLG_Unlock                    PVRNVCTLG_Unlock
#define PVR_WRAP_CTLG_IsEventAvailable          PVRNVCTLG_IsEventAvailable
#elif ((defined FEATURE_USB_XTVLITE) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
/*USBLite*/
#define PVR_WRAP_CTLG_Init                      DVRLite_Init
#define PVR_WRAP_CTLG_Synchronize               DVRLite_SyncPlannerDBWithNVRAM
#define PVR_WRAP_CTLG_AddEvent                  DVRLite_AddEventToCatalog
#define PVR_WRAP_CTLG_AddRBEvent                DVRLite_AddRBEventToCatalog
#define PVR_WRAP_CTLG_DeleteEvent               DVRLite_DeleteEventFromCatalog
#define PVR_WRAP_CTLG_DeleteItem                DVRLite_DeleteItemFromCatalog
#define PVR_WRAP_CTLG_UpdateContent             DVRLite_HandlePropertyUpdate
#define PVR_WRAP_CTLG_GetContent                DVRLite_GetContent
#define PVR_WRAP_CTLG_GetContentByProp          DVRLite_GetContentByProp
#define PVR_WRAP_CTLG_AddIpProgramItem          DVRLite_AddIPEventToCatalog
#define PVR_WRAP_CTLG_AddTranscodeItem          DVRLite_AddTranscodeToCatalog
#define PVR_WRAP_CTLG_StartProcess              DVRLite_StartChangeProcess
#define PVR_WRAP_CTLG_FinishProcess             DVRLite_FinishChangeProcess
#define PVR_WRAP_CTLG_GetContentResult          DVRLite_GetContentResult
#define PVR_WRAP_CTLG_Lock                      DVRLite_Lock
#define PVR_WRAP_CTLG_Unlock                    DVRLite_Unlock
#define PVR_WRAP_CTLG_IsEventAvailable          DVRLite_IsEventAvailable
#else
/*XTV*/
#define PVR_WRAP_CTLG_Init                      PVRXCTLG_Init
#define PVR_WRAP_CTLG_Synchronize               PVRXCTLG_Synchronize
#define PVR_WRAP_CTLG_AddEvent                  PVRXCTLG_AddEventToCatalog
#define PVR_WRAP_CTLG_AddRBEvent                PVRXCTLG_AddRBEventToCatalog
#define PVR_WRAP_CTLG_DeleteEvent               PVRXCTLG_DeleteEventFromCatalog
#define PVR_WRAP_CTLG_DeleteItem                PVRXCTLG_DeleteItemFromCatalog
#define PVR_WRAP_CTLG_UpdateContent             PVRXCTLG_HandleXTVPropertyUpdate
#define PVR_WRAP_CTLG_GetTransContentByProp     PVRXCTLG_GetContentProperty//added mock now
#define PVR_WRAP_CTLG_GetContent                PVRXCTLG_GetXTVProperty
#define PVR_WRAP_CTLG_GetContentByProp          PVRXCTLG_GetContentProperty
#define PVR_WRAP_CTLG_AddIpProgramItem          PVRXCTLG_AddIPEventToCatalog
#define PVR_WRAP_CTLG_AddTranscodeItem          PVRXCTLG_AddTranscodeToCatalog
#define PVR_WRAP_CTLG_StartProcess              PVRXCTLG_StartChangeProcess
#define PVR_WRAP_CTLG_FinishProcess             PVRXCTLG_FinishChangeProcess
#define PVR_WRAP_CTLG_GetContentResult          PVRXCTLG_GetContentResult
#define PVR_WRAP_CTLG_Lock                      PVRXCTLG_Lock
#define PVR_WRAP_CTLG_Unlock                    PVRXCTLG_Unlock
#define PVR_WRAP_CTLG_IsEventAvailable          PVRXCTLG_IsEventAvailable
#endif

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */



#endif /* _PVRWRAP_CTLG_H_ */

