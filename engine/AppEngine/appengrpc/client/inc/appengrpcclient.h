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
*  Task/Module Name    :  AppEngine RPC Client
*  File Name           :  appengrpcclient.h
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the Client(EPG/ITV/BROWSER/NF)
*                         and server.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _APPENGRPCCLIENT_H_
#define _APPENGRPCCLIENT_H_

/******************************************************************************
Function    :  APPENGRPCCLIENT_Init

Description :  Initialization

Parameters  :
Returns     :  STATUS_OK on success, Other STATUS value if an error occurred
*******************************************************************************/
STATUS APPENGRPCCLIENT_Init(UBYTE *proc_name);


/******************************************************************************
Function    :  APPENGRPCCLIENT_SendSyncMsg

Description :  Send Message to Server Handler

Parameters  :  IPC Message and Type
Returns     :  STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
STATUS APPENGRPCCLIENT_SendMsgToServer(_in_ IPC_MSG_TYPE msg_type, _in_ IPCUtil_Message *msg);


/******************************************************************************
Function    :  APPENGRPCCLIENT_Exit

Description :  Terminate Client

Parameters  :  void
Returns     :  STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
STATUS APPENGRPCCLIENT_Exit(void);

#ifdef ENABLE_LP64_SUPPORT
void VIDEOGUARDCLIENT_CAStatusHandlerStub(void *payload, void *clbk_fp);
void VIDEOGUARDCLIENT_CASystemHandlerStub(void *payload, void *clbk_fp);
void VIDEOGUARDCLIENT_ProximityEnforcementHandlerStub(void *payload, void *clbk_fp);

void OFSCLIENT_RegisterClientHandlerStub(_in_ void *payload, _in_ void *clbk_fp);

#endif /* ENABLE_LP64_SUPPORT */


#endif /*_APPENGRPCCLIENT_H_*/

