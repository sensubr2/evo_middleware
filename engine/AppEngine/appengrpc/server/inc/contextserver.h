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
*  Task/Module Name    :  Context Stub
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server for storage.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _CONTEXT_SERVER_H_
#define _CONTEXT_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIContextGetPrimaryContextID_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/

SYSTEM_STATUS ENGAPIContextGetPrimaryContextID_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIContextEnableVideoPlane_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIContextSetVideoOutputWindow_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIContextSwapContextEx_Stub(uint32_t msg_id,
                                                       uint8_t *pl,
                                                       uint32_t pl_sz,
                                                       IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIContextRegisterClient_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIContextOverrideViewingRestrictions_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg);
#endif /* _CONTEXT_SERVER_H_ */

