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

#ifndef _ASM_MPL_INDEX_H_
#define _ASM_MPL_INDEX_H_
/**
@mainpage ASM - ASM MPL INDEX ICD Main Page
*/

/** 
* @defgroup ASM_MPL_Session Interface
* @addtogroup ASM_MPL_Rasp
*		  This provides the ASM Middleware Porting Layer Session Interface.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_types.h"
#include "asm_common.h"
#include "asm_event.h"
#include "asmlib_session.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/************************************************************************/
/*							ASM MPL INDEX APIs                        */
/************************************************************************/

/*===========================================================================*/
/**  @brief Inits MSM INDEX module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_Init(const SYSTEMUTIL_CTX_Context hContext,MEMMAN_API_MemoryPoolHandle* phMemoryPool);

/*===========================================================================*/
/**  @brief Terms MSM INDEX module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_Term(void);

/*===========================================================================*/
/**  @brief Registers for INDEX events. Precondition -  MCM_handle is available.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_RegisterForEvents(ASM_COMMON_SESSION_HANDLE hSession,
											  MCM_MEDIACONN_HANDLE MCM_handle,
											  uint32_t m_nVideoPID,
											  ASM_INDEX_EVENT_CALLBACK m_pIndexEventListener);

/*===========================================================================*/
/**  @brief Unregisters for INDEX events. Precondition -  registered.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_Unregister(ASM_COMMON_SESSION_HANDLE hSession);

/*===========================================================================*/
/**  @brief Get the last start position of the recording from MSM index.
*
*  @param[in] MCM_handle media connection handle
*  @param[out] pLastStartPosition position of Vfile start relative to shrec
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available
*  other status value if an error occurred.
*/	
SYSTEM_STATUS ASM_MPL_INDEX_GetLastStartPosition(MCM_MEDIACONN_HANDLE MCM_handle, 
												xint64_t *positionTime, 
												xint64_t *positionPacket);

/*===========================================================================*/
/**  @brief Update last start position of the recording from MSM index.
*
*  @param[in] MCM_handle media connection handle
*  @param[out] pLastStartPosition position of Vfile start relative to shrec
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available
*  other status value if an error occurred.
*/	
SYSTEM_STATUS ASM_MPL_INDEX_UpdateLastStartPosition(MCM_MEDIACONN_HANDLE MCM_handle);


/* @} */

#endif      /* _ASM_MPL_INDEX_H_ */

