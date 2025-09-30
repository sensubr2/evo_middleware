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
#include "msm_mfs.h"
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
  \Variables
\*****************************************************************************/

static bool isMplMfsInitialized=false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/**  @brief Inits MPL_MFS module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_Init()
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_MFS_Init");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(isMplMfsInitialized==false, status, ASM_COMMON_STATUS_FAILURE);
	
	status=MSM_MFS_Init();
	ASM_ERR_OK_GO(status);

	isMplMfsInitialized=true;

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	
	return status;
}

/*===========================================================================*/
/**  @brief Terms MPL_MFS module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_Term()
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_MFS_Term");
	ASM_LOG_FN_ENTRY();
	
	ASM_ERR_CHECK_RAISE(isMplMfsInitialized==true, status, ASM_COMMON_STATUS_FAILURE);

	status=MSM_MFS_Term();
	ASM_ERR_OK_GO(status);

	isMplMfsInitialized=false;

	ASM_EXIT_POINT
		
	ASM_LOG_FN_EXIT(status);
	
	return status;
}

/*===========================================================================*/
/**  @brief Terms MPL_MFS module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_GetFileBoundariesData(ASM_COMMON_SESSION_HANDLE hSession,
												xint64_t *bof_time_offset,
												xint64_t *eof_time_offset)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	SYSTEMLOCATOR_Handle* pSourceLocator=NULL;
	MSM_MFS_VFILE_HANDLE vfile_handle=MSM_MFS_VFILE_HANDLE_ILLEGAL;
	MSM_VFILE_POSITION   pVfile_start;
	MSM_VFILE_POSITION   pVfile_end;

	DIAG_DECLARE_FUNCTION("ASM_MPL_MFS_GetFileBoundariesData");
	ASM_LOG_FN_ENTRY();
	
	ASM_ERR_CHECK_RAISE((hSession!=ASM_COMMON_SESSION_HANDLE_INVALID),status,ASM_COMMON_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(((bof_time_offset!=NULL) && (eof_time_offset!=NULL)), status, ASM_COMMON_STATUS_INVALID_PARAMS);
	*bof_time_offset=i64zero;
	*eof_time_offset=i64zero;
	ASM_ERR_CHECK_RAISE(isMplMfsInitialized==true, status, ASM_COMMON_STATUS_FAILURE);

	status=ASM_MPL_Session_GetSourceLocator(hSession,&pSourceLocator);
	ASM_ERR_OK_GO(status);

	status=MSM_MFS_Vfile_Open(*pSourceLocator,
		E_MSM_MFS_FILE_PERMISSION_READ,
		&vfile_handle);
	ASM_LOG_LOW_REPORT_1("status = 0x%x", status);

        if(status == MSM_MFS_STATUS_OK)
        {
        	status=MSM_MFS_Vfile_GetStart(vfile_handle, 
        		MSM_REF_POINT_POSITION,
        		&pVfile_start);
        	ASM_ERR_OK_GO(status);

        	*bof_time_offset=pVfile_start.offset;

        	status=MSM_MFS_Vfile_GetEnd(vfile_handle, 
        		MSM_REF_POINT_POSITION,
        		&pVfile_end);
        	ASM_ERR_OK_GO(status);

        	*eof_time_offset=pVfile_end.offset;
        }
	ASM_EXIT_POINT

	if (vfile_handle!=MSM_MFS_VFILE_HANDLE_ILLEGAL) 
	{
		(void)MSM_MFS_Vfile_Close(vfile_handle);
	}
		
	ASM_LOG_FN_EXIT(status);
	
	return status;
}






