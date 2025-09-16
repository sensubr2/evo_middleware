#ifndef __URCM_XTV_WRAP_H__
#define __URCM_XTV_WRAP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "xtvtypes.h"
#include "x37_rcm.h"
#include "x37_psched.h"
#include "x37_pvr.h"
#include "x37_client.h"
#include "x37_setup.h"
#include "x37_client.h"
#include "xt_t048.h"
#include "urcm_common.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
URCM_STATUS URCM_XWrap_Init (void);
/*!<
  \Description: Initializes URCM xtv wrapper  module.
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_XWrap_Term (void);
/*!<
  \Description: Terminates URCM xtv wrapper module.
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
void URCM_XWrap_HandleMsg (URCM_MSG* msg);
/*!<
  \Description: Handles URCM xtv wrapper  specific messages.
  \Parameters: 
	  \- msg : message to handle
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_XWrap_ValidateRequest (URCM_REQUEST_TYPE request_type);
/*!<
  \Description: Validates the request against system mode.
  	\- request_type - Type of the request
  \Returns: URCM_STATUS_OK or URCM_STATUS_INVALID_PARAMETER
\*===========================================================================*/

#if ((defined FEATURE_XTV_TWO_STEP_INIT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
	
XSTATUS URCM_XWrap_CreateConflictParams(XRCM_CONFLICT_PARAMS_HANDLE	 *p_param_bag);

XSTATUS URCM_XWrap_GetConflictType(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_CONFLICT_TYPE *p_conflict_type);

XSTATUS URCM_XWrap_IsResolved(	XRCM_CONFLICT_HANDLE conflict_handle,XBOOL *p_is_resolved);

XSTATUS URCM_XWrap_SetConflictType(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XRCM_CONFLICT_TYPE conflict_type);

XSTATUS URCM_XWrap_SetConflictStrategy(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XRCM_STRATEGY_VAL strategy);

XSTATUS URCM_XWrap_GetConflictHandle(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XCLIENT_ID client,XRCM_CONFLICT_HANDLE *p_conflict_handle,XBOOL *p_exists);

XSTATUS URCM_XWrap_ReleaseConflictParams(XRCM_CONFLICT_PARAMS_HANDLE param_bag);

XSTATUS URCM_XWrap_SetTargetQuota(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XQUOTA_ID quota_id);

XSTATUS URCM_XWrap_SetLiveStrategy(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XULONG strategy);

XSTATUS URCM_XWrap_SetLivePriority(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XULONG priority);

XSTATUS URCM_XWrap_SetLiveSource(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XLOCATOR *p_source);

XSTATUS URCM_XWrap_SetLiveDestination(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XLOCATOR *p_dest);

XSTATUS URCM_XWrap_SetProgramId(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XPROGRAM_ID program_id);

XSTATUS URCM_XWrap_BeginConflictSession(XRCM_CONFLICT_HANDLE conflict_handle,XCLIENT_ID client,XRCM_SESSION_HANDLE *p_session);

XSTATUS URCM_XWrap_AddJobToResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_JOB_HANDLE job,XRCM_CANCEL_PARAMS_HANDLE cancel_params);

XSTATUS URCM_XWrap_TestResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XBOOL *is_resolved);

XSTATUS URCM_XWrap_CommitResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XBOOL only_if_resolved,XBOOL *is_resolved);

XSTATUS URCM_XWrap_EndConflictSession(XRCM_CONFLICT_HANDLE conflict_handle,XCLIENT_ID client,XRCM_SESSION_HANDLE session);

XSTATUS URCM_XWrap_GetRecordJobByProgId(XPROGRAM_ID prog_id,XRCM_JOB_HANDLE	*p_job_handle);

XSTATUS URCM_XWrap_OpenQueryWithParams(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_TYPE query_type,XBOOL consider_resolution,XRCM_QUERY_PARAMETERS* query_parameters,XRCM_QUERY_HANDLE *p_query_handle);

XSTATUS URCM_XWrap_QueryGetNextSets(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET *p_jobs,int *p_num_sets);

XSTATUS URCM_XWrap_QueryGetNextJobs(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,XRCM_JOB_SET *p_jobs);

XSTATUS URCM_XWrap_CloseQuery(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle);

XSTATUS URCM_XWrap_ReleaseConflictHandle(XRCM_CONFLICT_HANDLE conflict_handle,XCLIENT_ID client);

XSTATUS URCM_XWrap_GetJobByLocator(XLOCATOR* locator,RCM_JOB_TYPE job_type,XRCM_JOB_HANDLE *p_job_handle);

XSTATUS URCM_XWrap_SetConflictInfo(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XRCM_CONFLICT_INFO_TYPE conflict_info_type,XDATA *conflict_data);

XSTATUS URCM_XWrap_GetJobSpecificInfo(XRCM_JOB_HANDLE job_handle,XRCM_JOB_SPECIFIC_INFO *p_info);

#else

#define  URCM_XWrap_CreateConflictParams XRCM_CreateConflictParams

#define  URCM_XWrap_GetConflictType XRCM_GetConflictType

#define  URCM_XWrap_IsResolved XRCM_IsResolved

#define  URCM_XWrap_SetConflictType XRCM_SetConflictType

#define  URCM_XWrap_SetConflictStrategy XRCM_SetConflictStrategy

#define  URCM_XWrap_GetConflictHandle XRCM_GetConflictHandle

#define  URCM_XWrap_ReleaseConflictParams XRCM_ReleaseConflictParams

#define  URCM_XWrap_SetTargetQuota XRCM_SetTargetQuota

#define  URCM_XWrap_SetLiveStrategy XRCM_SetLiveStrategy

#define  URCM_XWrap_SetLivePriority XRCM_SetLivePriority

#define  URCM_XWrap_SetLiveSource XRCM_SetLiveSource

#define  URCM_XWrap_SetLiveDestination XRCM_SetLiveDestination

#define  URCM_XWrap_SetProgramId XRCM_SetProgramId

#define  URCM_XWrap_BeginConflictSession XRCM_BeginConflictSession

#define  URCM_XWrap_AddJobToResolution XRCM_AddJobToResolution

#define  URCM_XWrap_TestResolution XRCM_TestResolution

#define  URCM_XWrap_CommitResolution XRCM_CommitResolution

#define  URCM_XWrap_EndConflictSession XRCM_EndConflictSession

#define  URCM_XWrap_GetRecordJobByProgId XRCM_GetRecordJobByProgId

#define  URCM_XWrap_OpenQueryWithParams XRCM_OpenQueryWithParams

#define  URCM_XWrap_QueryGetNextSets XRCM_QueryGetNextSets

#define  URCM_XWrap_QueryGetNextJobs XRCM_QueryGetNextJobs

#define  URCM_XWrap_CloseQuery XRCM_CloseQuery

#define  URCM_XWrap_ReleaseConflictHandle XRCM_ReleaseConflictHandle

#define  URCM_XWrap_GetJobByLocator XRCM_GetJobByLocator 

#define  URCM_XWrap_SetConflictInfo XRCM_SetConflictInfo

#define  URCM_XWrap_GetJobSpecificInfo XRCM_GetJobSpecificInfo
#endif

#ifdef __cplusplus
}
#endif

#endif /* !__URCM_XTV_WRAP_H__ */



