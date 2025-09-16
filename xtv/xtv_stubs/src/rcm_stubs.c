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
#include "rcm.h"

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

#ifdef RCM_INTERNAL 
#endif 

/*===========================================================================*/
PUBFUNC void RCM_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_Init(void)
{
	XDEBUG_DEFINE_FUNC(RCM_Init)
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
PUBFUNC XSTATUS RCM_Term(void)
{
	XDEBUG_DEFINE_FUNC(RCM_Term)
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
PUBFUNC XSTATUS RCM_Run(void)
{
	XDEBUG_DEFINE_FUNC(RCM_Run)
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
PUBFUNC XSTATUS RCM_AddClient(
	_in_	RCM_CLIENT			*p_client,
	_out_	RCM_CLIENT_HANDLE	*p_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_AddClient)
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
PUBFUNC XSTATUS RCM_GetNextInstruction (
			_in_		RCM_INSTRUCTION_ITERATOR	instruction_iterator,
			_out_		RCM_CLIENT_INSTRUCTION		*p_instruction,
			_out_		XBOOL						*p_is_valid)
{
	XDEBUG_DEFINE_FUNC(RCM_GetNextInstruction)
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
PUBFUNC XSTATUS RCM_ReleaseInstructionIterator (
			_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator)
{
	XDEBUG_DEFINE_FUNC(RCM_ReleaseInstructionIterator)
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
PUBFUNC XSTATUS RCM_CreateJobParams(
					_out_	RCM_JOB_PARAMS_HANDLE		*p_param_bag)
{
	XDEBUG_DEFINE_FUNC(RCM_CreateJobParams)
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
PUBFUNC XSTATUS RCM_ReleaseJobParams(
					_in_	RCM_JOB_PARAMS_HANDLE			param_bag)
{
	XDEBUG_DEFINE_FUNC(RCM_ReleaseJobParams)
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
PUBFUNC XSTATUS RCM_SetJobType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	RCM_JOB_TYPE			job_type)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobType)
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
PUBFUNC XSTATUS RCM_SetJobSourceLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_source)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobSourceLocator)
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
PUBFUNC XSTATUS RCM_SetJobDestLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_dest)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobDestLocator)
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
PUBFUNC XSTATUS RCM_SetJobStrategy(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XULONG					strategy)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobStrategy)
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
PUBFUNC XSTATUS RCM_SetJobPriorityBefore(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			pre_request_priority)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobPriorityBefore)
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
PUBFUNC XSTATUS RCM_SetJobPriorityAfter(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			post_request_priority)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobPriorityAfter)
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
PUBFUNC XSTATUS RCM_SetHostId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_HOST_ID					host_id)
{
	XDEBUG_DEFINE_FUNC(RCM_SetHostId)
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
PUBFUNC XSTATUS RCM_SetJobSpecificTuner(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_RESOURCE_INSTANCE_ID	specific_tuner_physical_id)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobSpecificTuner)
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
PUBFUNC XSTATUS RCM_SetJobProgHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPROGHANDLE					prog_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobProgHandle)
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
PUBFUNC XSTATUS RCM_SetJobProgId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPROGRAM_ID					prog_id)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobProgId)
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
PUBFUNC XSTATUS RCM_SetJobRbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPVR_RB_HANDLE				rb_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobRbHandle)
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
PUBFUNC XSTATUS RCM_SetJobClientHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_CLIENT_HANDLE			client_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobClientHandle)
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
PUBFUNC XSTATUS RCM_CreateJobWithParams(
					_in_		RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_		XRCM_JOB_HANDLE			*p_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_CreateJobWithParams)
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
PUBFUNC XSTATUS RCM_CreateJob(
					_in_		JOB_PARAMS			*p_params,
					_in_		RCM_CLIENT_HANDLE	client_handle,
					_out_		XRCM_JOB_HANDLE		*p_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_CreateJob)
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
PUBFUNC XSTATUS RCM_DestroyJob(
					_in_		XRCM_JOB_HANDLE			job)
{
	XDEBUG_DEFINE_FUNC(RCM_DestroyJob)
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
PUBFUNC XSTATUS RCM_GetJobInfo(
					_in_		XRCM_JOB_HANDLE					job,
					_out_		RCM_JOB_INFO					*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_GetJobInfo)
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
PUBFUNC XSTATUS RCM_AssignJobResources(
			_in_	XRCM_JOB_HANDLE						job,
			_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
			_out_	RCM_ASSIGNMENT_REQUEST_STATUS		*p_result,
			_out_	RCM_JOB_FAIL_REASON_INFO			*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_AssignJobResources)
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
PUBFUNC XSTATUS	RCM_ResourcesReleased(
	_in_	XRCM_JOB_HANDLE						job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses)
{
	XDEBUG_DEFINE_FUNC(RCM_ResourcesReleased)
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
PUBFUNC XSTATUS	RCM_BeginReleasing(
	_in_	XRCM_JOB_HANDLE						job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses)
{
	XDEBUG_DEFINE_FUNC(RCM_BeginReleasing)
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
PUBFUNC XSTATUS	RCM_BeginBatchUpdate(
					_out_		RCM_BATCH_UPDATE_HANDLE		*p_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_BeginBatchUpdate)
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
PUBFUNC XSTATUS	RCM_EndBatchUpdate(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle)
{
	XDEBUG_DEFINE_FUNC(RCM_EndBatchUpdate)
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
PUBFUNC XSTATUS	RCM_UpdateJob(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle,
					_in_		XRCM_JOB_HANDLE				job,
					_in_		RCM_JOB_UPDATE_INFO			*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_UpdateJob)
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
PUBFUNC XSTATUS	RCM_UpdateJobByProgID(
	_in_		RCM_BATCH_UPDATE_HANDLE		handle,
	_in_		XPROGRAM_ID					prog_id,
	_in_		RCM_JOB_UPDATE_INFO			*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_UpdateJobByProgID)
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
PUBFUNC XSTATUS RCM_UpdateResource(
					_in_		RCM_RESOURCE_UPDATE_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_UpdateResource)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION:
			/* currently there is nothing to do with the update */
			ret = X_OK;
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_NotifyLiveRunning(
					_in_		XRCM_JOB_HANDLE		job)
{
	XDEBUG_DEFINE_FUNC(RCM_NotifyLiveRunning)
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
PUBFUNC XSTATUS	RCM_UpdateSystem(
					_in_		RCM_SYSTEM_UPDATE_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(RCM_UpdateSystem)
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
PUBFUNC XSTATUS RCM_JobGetConId(
					_in_		XRCM_JOB_HANDLE		job,
					_out_		XCONNID				*p_conid)
{
	XDEBUG_DEFINE_FUNC(RCM_JobGetConId)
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
PUBFUNC XSTATUS	RCM_CompareJobs(
					_in_	RCM_JOB_COMPARE_TYPE	compare_type,
					_in_	XRCM_JOB_HANDLE			job1,
					_in_	RCM_JOB_COMPARE_INFO	*p_info1,
					_in_	XRCM_JOB_HANDLE			job2,
					_in_	RCM_JOB_COMPARE_INFO	*p_info2,
					_out_	int						*p_result)
{
	XDEBUG_DEFINE_FUNC(RCM_CompareJobs)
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
PUBFUNC XSTATUS	RCM_TransferOwnership(
				  _in_		XRCM_JOB_HANDLE		orig_job_handle,
				  _in_		RCM_CLIENT_HANDLE	client_handle,
				  _out_ 	XRCM_JOB_HANDLE		*p_new_job_handle)
{
	XDEBUG_DEFINE_FUNC(RCM_TransferOwnership)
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
PUBFUNC XSTATUS RCM_ReceiveMessage (
					_in_	XMSG					*p_msg)
{
	XDEBUG_DEFINE_FUNC(RCM_ReceiveMessage)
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
PUBFUNC XSTATUS RCM_SetJobPriority(XRCM_JOB_HANDLE	job,
								   E_JOB_PRIORITY	priority)
{
	XDEBUG_DEFINE_FUNC(RCM_SetJobPriority)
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
PUBFUNC XSTATUS RCM_SendMessage(
					_in_	XMSG					*p_msg)
{
	XDEBUG_DEFINE_FUNC(RCM_SendMessage)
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
PUBFUNC XSTATUS RCM_RegisterIoClient (
					_in_	RCM_IO_CLIENT			client)
{
	XDEBUG_DEFINE_FUNC(RCM_RegisterIoClient)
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
PUBFUNC XSTATUS RCM_MW_Tuned(void)
{
	XDEBUG_DEFINE_FUNC(RCM_MW_Tuned)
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

                                                                
