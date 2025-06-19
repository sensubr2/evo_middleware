/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  AppEngine RPC Server
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _SYSTEM_SERVER_H_
#define _SYSTEM_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPISystemGetSTBOpertingMode_Stub
 *  Description : Refer ENGAPISystemGetSTBOpertingMode
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetSTBOpertingMode_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemSetSTBOperatingMode_Stub
 *  Description : Refer ENGAPISystemSetSTBOperatingMode
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetSTBOperatingMode_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemSetWaitingRoomIsDisplayedToUser_Stub
 *  Description : Refer ENGAPISystemSetWaitingRoomIsDisplayedToUser
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetWaitingRoomIsDisplayedToUser_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemResetSTB_Stub
 *  Description : Refer ENGAPISystemResetSTB
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemResetSTB_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemExitItvApp_Stub
 *  Description : Refer ENGAPISystemExitItvApp
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemExitItvApp_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemSetMuteState_Stub
 *  Description : Stub
 *
 *  Parameters  : Register, Callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetMuteState_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemCheckPassThroughAudioOnHDMI_Stub
 *  Description : Stub
 *
 *  Parameters  : Register, Callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemCheckPassThroughAudioOnHDMI_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetMuteState_Stub
 *  Description : Stub
 *
 *  Parameters  : Register, Callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetMuteState_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemSetInputVideoWindow_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetInputVideoWindow_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemSetOutputVideoWindow_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetOutputVideoWindow_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPISystemEnableIOVideoWindows_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemEnableIOVideoWindows_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPISystemGetVideoWindowEnableStatus_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetVideoWindowEnableStatus_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPISystemEnableVideoPlane_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemEnableVideoPlane_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetVideoPlaneEnableStatus_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetVideoPlaneEnableStatus_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISYSTEMSetTransientDisplayFormat_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISYSTEMSetTransientDisplayFormat_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISYSTEMGetTransientDisplayFormat_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISYSTEMGetTransientDisplayFormat_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemGetProxyServerSetting_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetProxyServerSetting_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemAPIGetVideoOutputGroups_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemAPIGetVideoOutputGroups_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetCurrentAspectRatioDisplayFormat_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetCurrentAspectRatioDisplayFormat_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemSetAspectRatioDisplayFormat_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetAspectRatioDisplayFormat_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIClientGetDefaultTuningDataListSize_Stub
 *  Description : Stub
 *
 *  Parameters  : Register, Callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIClientGetDefaultTuningDataListSize_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIClientGetDefaultTuningData_Stub
 *  Description : Stub
 *
 *  Parameters  : Register, Callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIClientGetDefaultTuningData_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetSubtitleDisplayState_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetSubtitleDisplayState_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemSetCoreConfigParam_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetCoreConfigParam_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemRegisterStandbyHandler_Stub
 *  Description : Stub
 *
 *  Parameters  : Register, Callback
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemRegisterStandbyHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetVideoDecoderConfig_Stub
 *  Description : Stub
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetVideoDecoderConfig_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemGetConnectivityState_Stub
 *  Description : Stub
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : Gives connectivity state from NWM.
 ******************************************************************************/
STATUS ENGAPISystemGetConnectivityState_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetMgwClientState_Stub
 *  Description : Stub, provides MGW Client state
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetMgwClientState_Stub( uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemCloseAllMediaDevice_Stub
 *  Description : Stub, Closes all media devices
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemCloseAllMediaDevice_Stub( uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemOpenAllMediaDevice_Stub
 *  Description : Stub, Opens all media devices
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemOpenAllMediaDevice_Stub( uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemSwitchXSystemModeExternal_Stub
 *  Description : Stub, switch to xSystemMode External
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSwitchXSystemModeExternal_Stub(uint32_t msg_id,
                                                       uint8_t *pl,
                                                       uint32_t pl_sz,
                                                       IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemSwitchXSystemModeApp_Stub
 *  Description : Stub, switch to xSystemMode  App Mode
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/

SYSTEM_STATUS ENGAPISystemSwitchXSystemModeApp_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPISystemBleep_Stub
 *  Description : Stub, Bleeps for given ticks
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/

SYSTEM_STATUS ENGAPISystemBleep_Stub(uint32_t msg_id,
                               uint8_t *pl,
                               uint32_t pl_sz,
                               IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemStartMonitoringSE_Stub
 *  Description : Stub, Register SE event to MW
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS is error
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemStartMonitoringSE_Stub( uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemSecureNvramClear_Stub
 *  Description : Refer ENGAPISystemSecureNvramClear
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSecureNvramClear_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemRegisterApplicationActiveStatus_Stub
 *  Description : Refer ENGAPISystemRegisterApplicationActiveStatus
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemRegisterApplicationActiveStatus_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemEnableGFXClients_Stub
 *  Description : Refer ENGAPISystemEnableGFXClients
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemEnableGFXClients_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemUIStart_Stub
 *  Description : Refer ENGAPISystemUIStart
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemUIStart_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemUIStop_Stub
 *  Description : Refer ENGAPISystemUIStop
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemUIStop_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemUISetVisible_Stub
 *  Description : Refer ENGAPISystemUISetVisible
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemUISetVisible_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemIsTimeValid_Stub
 *  Description : Refer ENGAPISystemIsTimeValid
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemIsTimeValid_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemSetAppExclusiveArea_Stub
 *  Description : Refer ENGAPISystemSetAppExclusiveArea
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetAppExclusiveArea_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);

/*******************************************************************************
 *  Function    : ENGAPISystemRegisterBatteryStatus_Stub
 *  Description : Refer ENGAPISystemRegisterBatteryStatus
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemRegisterBatteryStatus_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPISystemRegisterVwsEventStatus_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemSetSTBHouseholdId_Stub
 *  Description : Refer ENGAPISystemSetSTBHouseholdId
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemSetSTBHouseholdId_Stub(uint32_t msg_id,
             uint8_t            *pl,
             uint32_t           pl_sz,
             IPCUtil_Message    *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemUIAnimCreate_Stub
 *  Description : Refer ENGAPISystemUIAnimCreate
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemUIAnimCreate_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemUIAnimDestroy_Stub
 *  Description : Refer ENGAPISystemUIAnimDestroy
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemUIAnimDestroy_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemUIAnimSetVisible_Stub
 *  Description : Refer ENGAPISystemUIAnimSetVisible
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemUIAnimSetVisible_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetCommercialIconInfo_Stub
 *  Description : Refer ENGAPISystemGetCommercialIconInfo
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPISystemGetCommercialIconInfo_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

#endif /* _SYSTEM_SERVER_H_ */
