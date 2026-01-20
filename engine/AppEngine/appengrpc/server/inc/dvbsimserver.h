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
*  Task/Module Name    :  dvbsim Stub
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _DVBSIM_SERVER_H_
#define _DVBSIM_SERVER_H_

/******************************************************************************
Function    :  ENGAPIDvbSimGetDefaultSiLanguagePref_Stub

Description :  Get Langauge preference

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimGetDefaultSiLanguagePref_Stub(uint32_t msg_id,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIDvbSimSetSiLanguagePref_Stub

Description :  Set SI language

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimSetSiLanguagePref_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIDvbSimRegisterTOTUpdateHandler_Stub

Description :  Register TOT

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimRegisterTOTUpdateHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);



/******************************************************************************
Function    :  ENGAPIDvbSimGetTimeOffset_Stub

Description :  Get Time Offset

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimGetTimeOffset_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIDvbSimRegisterSIChangeHandler_Stub
 *  Description : To register callback
 *
 *  Parameters  : _in_ register/deregister, callback
 *  Returns     : SYSTEM_STATUS_OK success else failure
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimRegisterSIChangeHandler_Stub(BOOLEAN reg,
                                                       uint8_t *pl,
                                                       uint32_t pl_sz,
                                                       IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIDvbsimRegisterPATNotifyCallback_Stub

Description :  Register PAT

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimRegisterPATNotifyCallback_Stub(BOOLEAN reg,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIDvbSimGetServiceName_Stub

Description :  Get Service Name

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimGetServiceName_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIDvbSimGetServiceInfo_Stub

Description :  Get Service Info

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimGetServiceInfo_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIDvbSimRegisterServiceListUpdateHandler_Stub

Description :  Refer ENGAPIDvbSimRegisterServiceListUpdateHandler

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimRegisterServiceListUpdateHandler_Stub(BOOLEAN reg,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub

Description :  Get Service Group ID

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(
                                             uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub

Description :  Clears the timer for broadcaster network tune

Parameters  :  _in_ uint32_t msg_id - Message ID
               _in_ uint8_t *pl - payload
               _in_ uint32_t pl_sz - payload size
               _in_ IPCUtil_Message *msg
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub(
    uint32_t msg_id,
    uint8_t *pl,
    uint32_t pl_sz,
    IPCUtil_Message *msg);

#endif /*_DVBSIM_SERVER_H_*/

