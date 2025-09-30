/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASMLIB_FETCH_H_
#define _ASMLIB_FETCH_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_common.h"
#include "asmlib_common.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/************************************************************************/
/*							Asmlib fetch APIs                           */
/************************************************************************/

SYSTEM_STATUS ASMLIB_FETCH_Init(MEMMAN_API_MemoryPoolHandle* phMemoryPool,
								SYSTEMCONFIG_HANDLE hConfigFile);

SYSTEM_STATUS ASMLIB_FETCH_Term(void);

SYSTEM_STATUS ASMLIB_FETCH_IsExists(ASM_COMMON_SESSION_HANDLE hSession,
									bool* pbExists);

SYSTEM_STATUS ASMLIB_FETCH_StartingEntryIDAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
													 xint64_t nPositionOffset,
													 ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
													 ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
													 ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID,
													 const void* pUserData);

SYSTEM_STATUS ASMLIB_FETCH_NextTransition(ASM_COMMON_SESSION_HANDLE hSession,
										  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
										  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
										  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
										  const void* pUserData);

SYSTEM_STATUS ASMLIB_FETCH_PrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
										  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
										  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
										  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
										  const void* pUserData);

SYSTEM_STATUS ASMLIB_FETCH_Cancel(ASM_COMMON_SESSION_HANDLE hSession,
								  ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnFetchCancelled,
								  const void* pUserData);

SYSTEM_STATUS ASMLIB_FETCH_LOOK_AHEAD_Set(ASM_COMMON_SESSION_HANDLE hSession,
										  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
										  ASM_COMMON_PLAYLIST_FETCH_DIRECTION eDirection);

SYSTEM_STATUS ASMLIB_FETCH_LOOK_AHEAD_Stop(ASM_COMMON_SESSION_HANDLE hSession,
										   ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnLookAheadCancelled,
										   const void* pUserData);

SYSTEM_STATUS ASMLIB_FETCH_ReceiveMessage(ASMLIB_MSG_TYPE_PLAYLIST eEvent, 
										  const void *pPayload, 
										  uint32_t nPayloadSize);


#endif /* _ASMLIB_FETCH_H_ */

