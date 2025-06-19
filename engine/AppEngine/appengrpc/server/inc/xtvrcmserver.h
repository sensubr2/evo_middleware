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
*  Task/Module Name    :  xtveim Stub
*  File Name           :
*  Author              :  Leon Mu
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

#ifndef _XTVRCM_SERVER_H_
#define _XTVRCM_SERVER_H_

/******************************************************************************
Function    :  ENGAPIXtvRcmGetConflictHandle_Stub

Description :  Get conflict handle and conflict status

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvRcmGetConflictHandle_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXtvRcmCheckConflict_Stub

Description :  Check conflict for booked event

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvRcmCheckConflict_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXtvRcmGetConflictXtvEventListEx_Stub

Description :  Get conflict event list

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvRcmGetConflictXtvEventListEx_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

#endif /*_XTVRCM_SERVER_H_*/

