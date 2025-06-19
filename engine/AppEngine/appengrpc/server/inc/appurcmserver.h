/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  Appurcm Server
*  File Name           :
*  Author              :  Ashwin N
*  Originated          :
*
*  Description         :  Interface between the Client(EPG/ITV/BROWSER/NF)
*                         and Server for URCM conflict support.
*
******************************************************************************/

#ifndef _APP_URCM_SERVER_H_
#define _APP_URCM_SERVER_H_

/******************************************************************************
Function    :  ENGAPIURCMRegisterLiveTunerConflictHandler_Stub

Description :  Get URCM conflict events

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if any sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIURCMRegisterLiveTunerConflictHandler_Stub(BOOLEAN reg,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIURCMGetConflictItems_Stub

Description :  Get URCM conflict events

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if any sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIURCMGetConflictItems_Stub(uint32_t msg_id,
                                              uint8_t *pl,
                                              uint32_t pl_sz,
                                              IPCUtil_Message *msg);
#endif /* _APP_URCM_SERVER_H_ */

