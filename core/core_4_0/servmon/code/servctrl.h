/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  servctrl.h
*  Author              :  John Wood
*  Originated          :  30/01/96 20:28:16
*
*  Description         : Header file for Service Id control module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.19  $$Author:   BLANDS  $$Date:   Mar 30 2004 09:44:06  $
*
******************************************************************************/

#ifndef SERVCTRL_HEADER
#define SERVCTRL_HEADER



#define INVALID_SERVICE     0

/* Function Prototypes */
void InitialiseServiceControl(CORE_CONNECTION *pcc);
void DisableService(CORE_CONNECTION *pcc);
void EnableService(CORE_CONNECTION *pcc);
void NewServiceId(CORE_CONNECTION *pcc, USHORT service_id);
BOOLEAN GetCurrentServiceId(CORE_CONNECTION *pcc, USHORT *service_id);
STATUS ActionServicePmtStatus(void *payload);
STATUS ActionEnablePmtService(void *payload);
STATUS ActionDisablePmtService(void *payload);
STATUS ActionEnableDldService(void *payload);
STATUS ActionDisableDldService(void *payload);
STATUS ActionEnableCaService(void *payload);
STATUS ActionDisableCaService(void *payload);
void GetCurrentServiceStatus(CORE_CONNECTION *pcc, SERVICE_STATUS *current_service_status);
STATUS XCGetCurrentServiceStatus(XCONNECTION xconnection, SERVICE_STATUS *current_service_status);
void GetCurrentServiceRef(CORE_CONNECTION *pcc, SERVICE_REF *present_service);
SERVICE_CONTROL_STATUS ServiceControlState(CORE_CONNECTION *pcc);
void UpdateServiceControlState(CORE_CONNECTION *pcc, SERVICE_CONTROL_STATUS new_state);
STATUS ActionAC3PreferenceChange(void *payload);

STATUS ActionNewConfigDocAcq(void *payload);
void XCInitializeIPClassMethods(PRODUCER_CLASS * prod_class);
void XCIpFrontendInitConstruct(XC_IPFE_PRODUCER *pfp, DEVICE_NO indx);
STATUS XCIpFrontendTuneNewStream(XC_PRODUCER *pprod, UBYTE xconn_index);
BOOLEAN IsModuleEnabled(MODULE *module, CONTEXT *context);
void ResetAllComponents(CORE_CONNECTION *pcc);
#ifdef ENABLE_SARFT_SUPPORT
STATUS ActionAITStartApplnDownload(void *payload);
#endif /* ENABLE_SARFT_SUPPORT */

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
void ProcessServiceAudioAuxData(HANDLE service_adt_handle);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

#endif

