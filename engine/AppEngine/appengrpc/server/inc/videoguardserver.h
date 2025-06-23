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
*  Task/Module Name    :  VideoGuard Stub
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

#ifndef _VIDEOGUARD_SERVER_H_
#define _VIDEOGUARD_SERVER_H_

#include "ipcutil_msg.h"

/*******************************************************************************
 *  Function    : ENGAPIVideoguardGetCardStatus_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIVideoguardGetCardStatus_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIVideoguardGetCARegionBlockProperty_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIVideoguardGetCARegionBlockProperty_Stub(uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);
/*******************************************************************************
 *  Function    : ENGAPIVideoguardReadCARegionBlockEx_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/

SYSTEM_STATUS ENGAPIVideoguardReadCARegionBlockEx_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIVideoguardGetCAStatus_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/

SYSTEM_STATUS ENGAPIVideoguardGetCAStatus_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIVideoguardGetCASystemId_Stub

Description :  Refer ENGAPIVideoguardGetCASystemId

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIVideoguardGetCASystemId_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);
/******************************************************************************
Function    :  ENGAPIVideoguardGetSubscriberId_stub

Description :  Refer ENGAPIVideoguardGetSubscriberId

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIVideoguardGetSubscriberId_stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);
SYSTEM_STATUS ENGAPIVideoguardGetCountryAndRegion_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIVideoguardGetBouquetID_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIVideoguardRegisterCAStatusHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIVideoguardRegisterCASystemHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIVideoguardRegisterProximityEnforcementHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg);

SYSTEM_STATUS ENGAPIVideoguardOverrideParentalRating_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);
#endif /* _STORAGE_SERVER_H_ */

