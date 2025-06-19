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
*  Task/Module Name    :  bmail Stub
*  File Name           :
*  Author              :  Stephen  Dan
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/

#ifdef FEATURE_BMAIL
#ifndef _BMAIL_SERVER_H_
#define _BMAIL_SERVER_H_

SYSTEM_STATUS ENGAPIBmailGetCurrentBmailStatus_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIBmailGetMsg_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIBmailDeleteBmail_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIBmailCreateBmailList_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIBmailGetBmailIdList_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIBmailMarkBmailAsRead_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIBmailGetBmail_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIBmailRegisterBmailStatusHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

#endif /* _BMAIL_SERVER_H_ */
#endif /* FEATURE_BMAIL */

