/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "x37_rcm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef __cplusplus
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_RegisterResolver(
					XCLIENT_ID					client,
					XRCM_RESOLVER_PARAMS_HANDLE	params)
{
	XDEBUG_DEFINE_FUNC(XRCM_RegisterResolver)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetTuneOptions(
					XLOCATOR 				*p_dest                         ,
                    XRCM_TUNE_OPTIONS		*p_tune_options                  )
{
	XDEBUG_DEFINE_FUNC(XRCM_GetTuneOptions)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetCatalogItemProgId(
					XRCM_JOB_HANDLE			job_handle,
					XPROGRAM_ID				*p_prog_id                      )
{
	XDEBUG_DEFINE_FUNC(XRCM_GetCatalogItemProgId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetRecordJobByProgId(
					XPROGRAM_ID				prog_id,
					XRCM_JOB_HANDLE			*p_job_handle	 )
{
	XDEBUG_DEFINE_FUNC(XRCM_GetRecordJobByProgId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_CreateConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE		*p_param_bag	 )
{
	XDEBUG_DEFINE_FUNC(XRCM_CreateConflictParams)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ReleaseConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE			param_bag)
{
	XDEBUG_DEFINE_FUNC(XRCM_ReleaseConflictParams)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetConflictType(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XRCM_CONFLICT_TYPE			conflict_type)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetConflictType)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetConflictStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
                    XRCM_STRATEGY_VAL			strategy)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetConflictStrategy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetProgramId(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XPROGRAM_ID					program_id)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetProgramId)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLiveSource(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_source		)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetLiveSource)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLiveDestination(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_dest		)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetLiveDestination)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLiveStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XULONG          			strategy)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetLiveStrategy)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetLivePriority(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
	 XULONG 		priority)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetLivePriority)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetSpecificTuner(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						int       					specific_physical_tuner)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetSpecificTuner)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_SetTargetQuota(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XQUOTA_ID					quota_id)
{
	XDEBUG_DEFINE_FUNC(XRCM_SetTargetQuota)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetConflictHandle(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XCLIENT_ID					client,
					XRCM_CONFLICT_HANDLE		*p_conflict_handle   ,
					XBOOL						*p_exists			 )
{
	XDEBUG_DEFINE_FUNC(XRCM_GetConflictHandle)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetConflictType(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_CONFLICT_TYPE		*p_conflict_type		)
{
	XDEBUG_DEFINE_FUNC(XRCM_GetConflictType)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_GetDiskConflictMode(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XCLIENT_ID				client,
					E_XRCM_DISK_CONF_MODE	*p_disk_conf_mode		)
{
	XDEBUG_DEFINE_FUNC(XRCM_GetDiskConflictMode)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ReleaseConflictHandle(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client)
{
	XDEBUG_DEFINE_FUNC(XRCM_ReleaseConflictHandle)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_IsResolved(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XBOOL						*p_is_resolved                                 )
{
	XDEBUG_DEFINE_FUNC(XRCM_IsResolved)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_BeginConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			*p_session                                )
{
	XDEBUG_DEFINE_FUNC(XRCM_BeginConflictSession)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_EndConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			session)
{
	XDEBUG_DEFINE_FUNC(XRCM_EndConflictSession)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_OpenQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_TYPE				query_type,
					XBOOL						consider_resolution,
					XRCM_QUERY_HANDLE			*p_query_handle                                 )
{
	XDEBUG_DEFINE_FUNC(XRCM_OpenQuery)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_CloseQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle)
{
	XDEBUG_DEFINE_FUNC(XRCM_CloseQuery)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetNextJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs                                )
{
	XDEBUG_DEFINE_FUNC(XRCM_QueryGetNextJobs)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetNextSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs                            ,
					int							*p_num_sets                        )
{
	XDEBUG_DEFINE_FUNC(XRCM_QueryGetNextSets)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetPrevJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs                                  )
{
	XDEBUG_DEFINE_FUNC(XRCM_QueryGetPrevJobs)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_QueryGetPrevSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs                                      ,
					int							*p_num_sets                                  )
{
	XDEBUG_DEFINE_FUNC(XRCM_QueryGetPrevSets)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS	XRCM_QueryGetNumSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							*p_num_sets                                 )
{
	XDEBUG_DEFINE_FUNC(XRCM_QueryGetNumSets)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS	XRCM_QueryGetNumJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							set_index,
					int							*p_num_jobs                                   )
{
	XDEBUG_DEFINE_FUNC(XRCM_QueryGetNumJobs)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_AddJobToResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XRCM_CANCEL_PARAMS_HANDLE	cancel_params)
{
	XDEBUG_DEFINE_FUNC(XRCM_AddJobToResolution)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_RemoveJobFromResolution(
					XRCM_CONFLICT_HANDLE conflict_handle,
					XRCM_SESSION_HANDLE session_handle,
					XRCM_JOB_HANDLE job)
{
	XDEBUG_DEFINE_FUNC(XRCM_RemoveJobFromResolution)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ResetResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle)
{
	XDEBUG_DEFINE_FUNC(XRCM_ResetResolution)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_CommitResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XBOOL					only_if_resolved,
					XBOOL					*is_resolved                                 )
{
	XDEBUG_DEFINE_FUNC(XRCM_CommitResolution)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_TestResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XBOOL						*is_resolved                                  )
{
	XDEBUG_DEFINE_FUNC(XRCM_TestResolution)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XRCM_ResolutionIsJobCancelled(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XBOOL						*p_is_cancelled                                 )
{
	XDEBUG_DEFINE_FUNC(XRCM_ResolutionIsJobCancelled)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
#ifdef __cplusplus
#endif

                                                                
