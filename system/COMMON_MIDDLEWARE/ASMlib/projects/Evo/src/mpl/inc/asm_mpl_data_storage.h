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

#ifndef _ASM_MPL_DATA_STORAGE_H_
#define _ASM_MPL_DATA_STORAGE_H_
/**
@mainpage ASM - ASM MPL DATA STORAGE ICD Main Page
*/

/** 
* @defgroup ASM_MPL_Session Interface
* @addtogroup ASM_MPL_DataStorage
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
/*							ASM MPL DATA STORAGE APIs                        */
/************************************************************************/

/*===========================================================================*/
/*===========================================================================*/
/**  @brief Inits MSM DATA_STORAGE module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Init(SYSTEMUTIL_CTX_Context hContext,MEMMAN_API_MemoryPoolHandle* phMemoryPool);

/*===========================================================================*/
/**  @brief Terms MSM DATA_STORAGE module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_Term(void);

/**  @brief Creates new index to MSM to save recorded signal data. 
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_CreateIndex(ASM_COMMON_SESSION_HANDLE hSession,MCM_MEDIACONN_HANDLE MCM_handle);

/**  @brief Open MSM index for reading recorded data and calls MSM_INDEXER_BUF_RegisterAssignmentAndValueListener
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_OpenIndex(ASM_COMMON_SESSION_HANDLE hSession,MCM_MEDIACONN_HANDLE MCM_handle);

/**  @brief Closes MSM index and calls and calls MSM_INDEXER_BUF_UnRegisterAssignmentAndValueListener.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_CloseIndex(ASM_COMMON_SESSION_HANDLE hSession);

/**  @brief Retreives asm data storage index name handle.
*
*  @param[out] asm_index_name_handle asm data storage index name handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_DATA_STORAGE_RetrieveIndexNameHandle(SYSTEMSTRING_Handle *asm_index_name_handle);


/* @} */

#endif      /* _ASM_MPL_DATA_STORAGE_H_ */

