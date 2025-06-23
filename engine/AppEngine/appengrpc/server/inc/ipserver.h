/*****************************************************************************
*  Copyright (c) 2013  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  IP Stub
*  File Name           :
*  Author              :  Daniel Qin
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server for ip.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date: 2013-6-1 18:28:16 $
*
******************************************************************************/

#ifdef FEATURE_IP_SUPPORT
#ifndef _IP_SERVER_H_
#define _IP_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIIPGetServerInfoList_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Server Info List
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIIPGetServerInfoList_Stub(uint32_t msg_id, 
                                               uint8_t *pl, 
                                               uint32_t pl_sz, 
                                               IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIIPDestoryServerInfoList_Stub
 *  Description : Stub
 *
 *  Parameters  : Get Volume
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIIPDestoryServerInfoList_Stub(uint32_t msg_id, 
                                               uint8_t *pl, 
                                               uint32_t pl_sz, 
                                               IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIGetIPConnectionStatus_stub
*  Description : Refer ENGAPIGetIPConnectionStatus
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIGetIPConnectionStatus_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIIPPingRemoteHost_Stub
*  Description : Refer ENGAPIIPPingRemoteHost
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIIPPingRemoteHost_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIIPGetIPDiagnostics_Stub
*  Description : Refer ENGAPIIPGetIPDiagnostics
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIIPGetIPDiagnostics_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIIPPingRemoteHost_Stub
*  Description : Refer ENGAPIIPPingRemoteHost
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIIPPingRemoteHost_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
*  Function    : ENGAPIIPGetPingStatus_Dummy
*  Description : Dummy function
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/

SYSTEM_STATUS ENGAPIIPGetPingStatus_Dummy(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
*  Function    : ENGAPIIPSetIPProvisionInfo_Stub
*  Description : Refer ENGAPIIPSetIPProvisionInfo
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIIPSetIPProvisionInfo_Stub(uint32_t msg_id,
                                              uint8_t *pl,
                                              uint32_t pl_sz,
                                              IPCUtil_Message *msg);

/*******************************************************************************
*  Function    : ENGAPIIPGetDiagErrorInfoList_Stub
*  Description : Refer ENGAPIIPGetDiagErrorInfoList
*
*  Parameters  : Handler arguments
*  Returns     : SYSTEM_STATUS_OK for success else failure
******************************************************************************/
SYSTEM_STATUS ENGAPIIPGetDiagErrorInfoList_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIIPDestoryDiagErrorInfoList_Stub
*  Description : Refer ENGAPIIPDestoryDiagErrorInfoList
*
*  Parameters  : Handler arguments
*  Returns     : SYSTEM_STATUS_OK for success else failure
******************************************************************************/
SYSTEM_STATUS ENGAPIIPDestoryDiagErrorInfoList_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg);

#endif /* _IP_SERVER_H_ */
#endif /* FEATURE_IP_SUPPORT */

