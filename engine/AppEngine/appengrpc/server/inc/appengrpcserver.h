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
*  File Name           :  appengrpcserver.h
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

#ifndef _APPENGRPC_SERVER_H_
#define _APPENGRPC_SERVER_H_

/******************************************************************************
Function    :  APPENGRPCSERVER_Init

Description :  Initialization

Parameters  :
Returns     :  STATUS_OK on success, Other STATUS value if an error occurred
*******************************************************************************/
STATUS APPENGRPCSERVER_Init(void);


/******************************************************************************
Function    :  APPENGRPCSERVER_SendMsgToClient

Description :  Notify message to registered clients

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE msg_type, IPCUtil_Message *msg);

/******************************************************************************
Function    :  APPENGRPCSERVER_SelfDestroyClient

Description :  Application gets into InActive state this API destroy the client information

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an error occurred
*******************************************************************************/
void APPENGRPCSERVER_SelfDestroyClient(void);

SYSTEM_STATUS APPENGRPCSERVER_SendMsgToClientEx(IPC_MSG_TYPE msg_type,
                                              IPCUtil_Message *msg,
                                             IPC_Client_Version client_version);

SYSTEM_STATUS APPENGRPCSERVER_SendMsgToAllClients ( IPC_MSG_TYPE msg_type,
                                                IPCUtil_Message *msg);


#endif /*_APPENGRPC_SERVER_H_*/

