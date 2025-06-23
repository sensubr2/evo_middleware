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

#ifndef _NETFLIX_VGCDRMSERVER_H_
#define _NETFLIX_VGCDRMSERVER_H_

#include "ipcutil_msg.h"

/*******************************************************************************
 *  Function    : ENGAPINFXUTIL_NetflixGetESN_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetESNLength_Stub ( uint32_t msg_id, uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetESN_Stub ( uint32_t msg_id,
                           uint8_t *pl,
                           uint32_t pl_sz,
                           IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetKPWLength_Stub ( uint32_t msg_id, uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetKPW_Stub ( uint32_t msg_id,
                           uint8_t *pl,
                           uint32_t pl_sz,
                           IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_PREnableSecureStop_Stub ( uint32_t msg_id,
                                uint8_t *pl,
                                uint32_t pl_sz,
                                IPCUtil_Message *msg );
SYSTEM_STATUS
ENGAPINFXUTIL_PRGetSecureStop_Stub ( uint32_t msg_id,
                             uint8_t *pl,
                             uint32_t pl_sz,
                             IPCUtil_Message *msg );
SYSTEM_STATUS
ENGAPINFXUTIL_PRGetSecureStopIDs_Stub ( uint32_t msg_id,
                                uint8_t *pl,
                                uint32_t pl_sz,
                                IPCUtil_Message *msg );
SYSTEM_STATUS
ENGAPINFXUTIL_PRSupportSecureStop_Stub ( uint32_t msg_id,
                                 uint8_t *pl,
                                 uint32_t pl_sz,
                                 IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_PRCommitSecureStop_Stub ( uint32_t msg_id,
                                uint8_t *pl,
                                uint32_t pl_sz,
                                IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_PRResetSecureStop_Stub ( uint32_t msg_id,
                               uint8_t *pl,
                               uint32_t pl_sz,
                               IPCUtil_Message *msg );
STATUS
ENGAPINFXUTIL_WebCrypto_Init_Stub ( uint32_t msg_id,
                            uint8_t *pl,
                            uint32_t pl_sz,
                            IPCUtil_Message *msg );
STATUS
ENGAPINFXUTIL_WebCrypto_AesCbc_Stub ( uint32_t msg_id,
                              uint8_t *pl,
                              uint32_t pl_sz,
                              IPCUtil_Message *msg );
STATUS
ENGAPINFXUTIL_WebCrypto_Hmac_Stub ( uint32_t msg_id,
                            uint8_t *pl,
                            uint32_t pl_sz,
                            IPCUtil_Message *msg );
STATUS
ENGAPINFXUTIL_WebCrypto_HmacVerify_Stub ( uint32_t msg_id,
                                  uint8_t *pl,
                                  uint32_t pl_sz,
                                  IPCUtil_Message *msg );

STATUS
ENGAPINFXUTIL_WebCrypto_GetNamedKey_Stub ( uint32_t msg_id,
                                   uint8_t *pl,
                                   uint32_t pl_sz,
                                   IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_DRMClock_GetSystemTime_Stub ( uint32_t msg_id,
                                    uint8_t *pl,
                                    uint32_t pl_sz,
                                    IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_DRMGetLdlSessionsLimit_Stub ( uint32_t msg_id,
                                    uint8_t *pl,
                                    uint32_t pl_sz,
                                    IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_WebCrypto_loadDecryptedData_Stub ( uint32_t msg_id,
                                    uint8_t *pl,
                                    uint32_t pl_sz,
                                    IPCUtil_Message *msg );

SYSTEM_STATUS
ENGAPINFXUTIL_WebCrypto_storeEncryptedData_Stub ( uint32_t msg_id,
                                    uint8_t *pl,
                                    uint32_t pl_sz,
                                    IPCUtil_Message *msg );

#endif /* _NETFLIX_VGCDRMSERVER_H_ */

