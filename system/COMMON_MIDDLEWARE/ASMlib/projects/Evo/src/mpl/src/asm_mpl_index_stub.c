/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "asm_debug.h"
#include "asm_event.h"
#include "asm_mpl_session.h"
#include "asm_mpl_index.h"
#include "asmlib_mpl_api.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_fsm.h"


ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
/**  @brief Inits MSM INDEX module.
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
/*lint -e818 SYSTEMUTIL_CTX_Context is a typedef defined in other component and cannot be changed here */
SYSTEM_STATUS ASM_MPL_INDEX_Init(const SYSTEMUTIL_CTX_Context hContext,MEMMAN_API_MemoryPoolHandle* phMemoryPool)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_INDEX_Init)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}
/*lint +e818 SYSTEMUTIL_CTX_Context is a typedef defined in other component and cannot be changed here */


/*===========================================================================*/
/**  @brief Terms MSM INDEX module.
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_Term(void)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_INDEX_Term)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Registers for INDEX events. Precondition -  MCM_handle and video pid are available.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_RegisterForEvents(ASM_COMMON_SESSION_HANDLE hSession,
                                              MCM_MEDIACONN_HANDLE MCM_handle,
                                              uint32_t m_nVideoPID,
                                              ASM_INDEX_EVENT_CALLBACK m_pIndexEventListener)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_INDEX_RegisterForEvents)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Unregisters for INDEX events. Precondition -  registered.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_Unregister(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_INDEX_Unregister)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Get the last start position of the recording from MSM index.
*
*  @param[in] MCM_handle media connection handle
*  @param[out] pLastStartPosition position of Vfile start relative to shrec
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available
*  other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_GetLastStartPosition(MCM_MEDIACONN_HANDLE MCM_handle, xint64_t *positionTime, xint64_t *positionPacket)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_INDEX_GetLastStartPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_INDEX_UpdateLastStartPosition(MCM_MEDIACONN_HANDLE MCM_handle)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_INDEX_UpdateLastStartPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_INDEX_GetCurrentRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
                                                        xint64_t *offset)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_INDEX_GetCurrentRecordingPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}



