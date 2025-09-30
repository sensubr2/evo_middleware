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
#include "asm_mpl_session.h"
#include "asmlib_mpl_api.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_mfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/**  @brief Inits MPL_MFS module.
*
*  @retval #ASM_COMMON_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_Init()
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_MFS_Init)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Terms MPL_MFS module.
*
*  @retval #ASM_COMMON_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_Term()
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_MFS_Term)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Terms MPL_MFS module. 
*
*  @retval #ASM_COMMON_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_GetFileBoundariesData(ASM_COMMON_SESSION_HANDLE hSession,
                                                xint64_t *bof_time_offset,
                                                xint64_t *eof_time_offset)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_MFS_GetFileBoundariesData)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_STATUS_OK;
}
