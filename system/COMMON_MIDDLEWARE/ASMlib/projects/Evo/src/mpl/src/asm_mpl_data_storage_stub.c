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
#include "asm_mpl_data_storage.h"
#include "asmlib_mpl_api.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_fsm.h"
#include "asmlib_common.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_record_info.h"
#include "asm_mpl_data_storage.h"


ASM_DEFINE_LOGGING_ID
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
/**  @brief Inits MSM DATA_STORAGE module.
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Init(SYSTEMUTIL_CTX_Context hContext,MEMMAN_API_MemoryPoolHandle* phMemoryPool)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_DATA_STORAGE_Init)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Terms MSM DATA_STORAGE module.
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Term()
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_DATA_STORAGE_Term)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/**  @brief Creates new index to MSM to save recorded signal data.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_CreateIndex(ASM_COMMON_SESSION_HANDLE hSession,MCM_MEDIACONN_HANDLE MCM_handle)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_DATA_STORAGE_CreateIndex)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/**  @brief Open MSM index for reading recorded data.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_OpenIndex(ASM_COMMON_SESSION_HANDLE hSession,MCM_MEDIACONN_HANDLE MCM_handle)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_DATA_STORAGE_OpenIndex)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/**  @brief Closes MSM index.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_CloseIndex(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_DATA_STORAGE_CloseIndex)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

SYSTEM_STATUS ASMLIB_MPL_API_RegisterIndexMonitorCallback(ASM_COMMON_SESSION_HANDLE hSession,
                                                          ASMLIB_MPL_API_BufferUpdatedNfy clbk_func,
                                                          void *cookie)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_RegisterIndexMonitorCallback)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

SYSTEM_STATUS ASMLIB_MPL_API_UnRegisterIndexMonitorCallback(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_UnRegisterIndexMonitorCallback)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/**  @brief Saves data to MSM index to specified packet position.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_SaveData(ASM_COMMON_SESSION_HANDLE hSession,
                                      const uint32_t            data_length,
                                      const uint8_t             *pData,
                                      const xint64_t            position_by_packet)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_SaveData)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}



/**  @brief Read data from MSM index by specified time position.
*
*  @param[in] hSession Session handle
*  @param[in] requested_position_by_milli_sec position to read data from
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, 
*  #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available at this position,
*  other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_FetchDataAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
                                                 const xint64_t            requested_position_by_milli_sec,
                                                 bool isReadFromDisk,
                                                 ASMLIB_MPL_API_READ_STATUS *nReadStatus,
                                                 ASMLIB_METADATA_INDEX *hNewMetadataIndex,
                                                 uint8_t *pSectionData,
                                                 uint32_t *nSectionLength,
                                                 xint64_t *nBoundaryPacketNumber,
                                                 xint64_t *nBoundaryTimeOffset,
                                                 uint32_t *nGapMatchId,
                                                 bool isDynamicSubscriptionEnabled)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_FetchDataAtPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}


/**  @brief Read next (relatively to current position) data from MSM index.
*
*  @param[in] hSession Session handle
*  @param[in] direction direction for headway
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available
*  other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_FetchDataByHandle(ASM_COMMON_SESSION_HANDLE hSession,
                                               ASMLIB_METADATA_INDEX hMetadataIndex,
                                               ASMLIB_FETCH_DIRECTION direction,
                                               bool isReadFromDisk,
                                               ASMLIB_MPL_API_READ_STATUS *nReadStatus,
                                               ASMLIB_METADATA_INDEX *hNewMetadataIndex,
                                               uint8_t *pSectionData,
                                               uint32_t *nSectionLength,
                                               xint64_t *nBoundaryPacketNumber,
                                               xint64_t *nBoundaryTimeOffset,
                                               uint32_t *nGapMatchId,
                                               bool isDynamicSubscriptionEnabled)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_FetchDataByHandle)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/**  @brief Replace given entry with BOF.
*
*  @param[in] hSession Session handle
*  @param[in] hMetadataIndex index of the entry
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_ERROR otherwise
*/	
SYSTEM_STATUS ASMLIB_MPL_API_ReplaceEntryWithBOF(ASM_COMMON_SESSION_HANDLE hSession,
                                                 ASMLIB_METADATA_INDEX hMetadataIndex)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_ReplaceEntryWithBOF)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_RetrieveIndexNameHandle(SYSTEMSTRING_Handle *asm_index_name_handle)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_DATA_STORAGE_RetrieveIndexNameHandle)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

