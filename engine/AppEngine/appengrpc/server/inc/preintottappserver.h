/************************ *****************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : Pre-integrated OTT Application
 *  File Name             : preintottappserver.h
 *  Author                : kandasamy muthusamy
 *  Originated            :
 *
 *  Description           : App Engine interface header file for
 *                          Pre-Integrated OTT App
 *
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  kandasamy muthusamy  $Date: 26-May-2020 $
 *
 *****************************************************************************/


#ifndef _PREINTOTTAPPSERVER_H_
#define _PREINTOTTAPPSERVER_H_

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPRegisterResetHandler_Stub
 *
 *  Description : Register Pre OTT Apps Reset Callback
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPRegisterResetHandler_Stub( BOOLEAN reg,
                                                                        uint8_t *pl,
                                                                        uint32_t pl_sz,
                                                                        IPCUtil_Message *msg);

/******************************************************************************
 *  Function    : PREINTOTTAPPNotifyResetEvent
 *
 *  Description : Register Pre OTT Apps Reset Callback
 *
 *  Parameters  : none
 *
 *  Returns     : none
 *****************************************************************************/
void PREINTOTTAPPNotifyResetEvent(void);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub
 *
 *  Description : Acknowledge OTTApps Reset Status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPAcknowledgeResetStatus_Stub(uint32_t msg_id,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub
 *
 *  Description : Inform middleware to inititate settings notfication
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPEnableSettingsNotification_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);


/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPApplySettings_Stub
 *
 *  Description : Caches the setting update value from the OTT application.
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPApplySettings_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub
 *
 *  Description : Check the App allowed status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPIsLaunchAllowed_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSendApplaunchFailureEvent_Stub
 *
 *  Description : Send App launch failure event details.
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPSendApplaunchFailureEvent_Stub(uint32_t msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub
 *
 *  Description : Check the boot on suspend allowed status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub
 *
 *  Description : Invoke the Middleware API to set the OTT App active status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPSetOTTAppActiveStatus_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppState_Stub
 *
 *  Description : Invoke the Middleware API to set the OTT App active status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIPREINTOTTAPPSetOTTAppState_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg);

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPGetProvStatus
 *
 *  Description : Invoke the Middleware API to get provision status
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                prov_err_code -Provision code e.g. PP:0 for success
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPGetProvStatus_Stub(uint32_t           msg_id,
                                                     uint8_t            *pl,
                                                     uint32_t           pl_sz,
                                                     IPCUtil_Message    *msg);


#endif /* _PREINTOTTAPPSERVER_H_ */

