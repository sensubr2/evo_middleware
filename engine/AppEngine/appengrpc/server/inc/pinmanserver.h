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
*  Task/Module Name    :  pinman Stub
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

#ifndef _PINMAN_SERVER_H_
#define _PINMAN_SERVER_H_

SYSTEM_STATUS ENGAPIPinManIsLocked_Stub(uint32_t msg_id,
											uint8_t *pl,
											uint32_t pl_sz,
											IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIPinManChangePin_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIPinManVerify_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);          
#endif
