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
*  Author              :  ArunPrasadR
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 15 2013 15:41:02  $
*
******************************************************************************/

#ifndef _OFS_SERVER_H_
#define _OFS_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPISystemGetSTBOpertingMode_Stub
 *  Description : Refer ENGAPIOfsObjectOpenSync
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsObjectOpenSync_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetSTBOpertingMode_Stub
 *  Description : Refer ENGAPIOfsObjectOpenSync
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsObjectOpen_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetSTBOpertingMode_Stub
 *  Description : Refer ENGAPIOfsObjectOpenSync
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsObjectReadData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetSTBOpertingMode_Stub
 *  Description : Refer ENGAPIOfsObjectOpenSync
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsObjectWriteData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetSTBOpertingMode_Stub
 *  Description : Refer ENGAPIOfsObjectOpenSync
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsObjectSeek_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPISystemGetSTBOpertingMode_Stub
 *  Description : Refer ENGAPIOfsObjectOpenSync
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsObjectRemove_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIOfsGetObjectAttributes_Stub
 *  Description : Refer ENGAPIOfsGetObjectAttributes
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsGetObjectAttributes_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIOfsObjectClose_Stub
 *  Description : Refer ENGAPIOfsObjectClose
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
 SYSTEM_STATUS ENGAPIOfsObjectClose_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIOfsReadStartUrlTriggerPayload_Stub
 *  Description : Refer ENGAPIOfsReadStartUrlTriggerPayload
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsReadStartUrlTriggerPayload_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIOfsGetCommLinkState_Stub
 *  Description : Refer ENGAPIOfsGetCommLinkState
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsGetCommLinkState_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIOfsRegisterClient_Stub
 *  Description : Register Client for receiving file acquired status
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIOfsRegisterClient_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);

#endif /* _OFSINF_SERVER_H_ */

