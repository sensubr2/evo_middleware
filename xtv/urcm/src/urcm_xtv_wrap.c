/*  ==============================================================================
  \Implementation Details:
	Implemenatation of wrapers for interfaces exposed by XTV.

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* project include files */
#include "xdebug_ng.h"
#include "urcm_xtv_wrap.h"
#include "x37_init.h"

#if ((defined FEATURE_XTV_TWO_STEP_INIT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
#include "p37_client.h"
#include "p37_rcm.h"
#endif

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* debug definitions */
XDEBUG_DEFINE_FILE("urcm_xwrap", URCM)

#define URCM_CLIENT_NAME	"URCM"

/*Enumeration of xtv mode*/
typedef enum URCM_XWRAP_MODE_
{
	URCM_XWRAP_MODE_NONE,			/*Defualt mode*/
	URCM_XWRAP_MODE_PRCM,			/*PRCM mode*/
	URCM_XWRAP_MODE_XRCM,			/*XRCM mode*/
	
}URCM_XWRAP_MODE;

extern XSTATUS URCM_RCM_NotifyCallback(ULONG notification, ULONG payload);


/******************************************************************************\
  \Function prototypes
\******************************************************************************/

static XSTATUS URCM_XWrap_Xclient_Callback (XCLIENT_ID client_id, XCLIENT_notifyParams *params );

#ifdef FEATURE_XTV_TWO_STEP_INIT
static XSTATUS URCM_XWrap_Enter_Mode_Callback(XINIT_MODE_BITMASK mode,	 XULONG	user_data);
static XSTATUS URCM_XWrap_Stop_Dev_Callback	(XDEVMAN_PHYSICAL_DEVICE_HANDLE	hPDevice,XINIT_STOP_DEVICE_REASON reason, XULONG user_data);
#endif

/******************************************************************************\
  \Variables
\******************************************************************************/

extern XCLIENT_ID rcm_client_id; /*RCM client ID*/

#ifdef FEATURE_XTV_TWO_STEP_INIT
static XINIT_USER_HANDLE xinit_hndl = XINIT_ILLEGAL_HANDLE; /*XINIT user handle*/
#endif

static URCM_XWRAP_MODE xwrap_mode = URCM_XWRAP_MODE_NONE; /*XWrap Mode*/

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/
URCM_STATUS URCM_XWrap_Init(void)
{
	XDEBUG_DEFINE_FUNC("URCM_XWrap_Init")

	XSTATUS stat = XSTATUS_OK;

#ifdef FEATURE_XTV_TWO_STEP_INIT
	XINIT_MODE_BITMASK xinit_mode = E_XINIT_MODE_UNDEF;
	XINIT_COMMAND_FUNCS xinit_func = {0};

	//Gets the current XTV mode
	stat = XINIT_GetCurrentMode(&xinit_mode);

	XDEBUG_HIGH_REPORT_2(0u,"XINIT_GetCurrentMode: %d with stat: %d",xinit_mode,stat);

	if(XSTATUS_OK == stat)
	{
		if(XINIT_MODE_FULL_PVR == xinit_mode)
		{
			xwrap_mode = URCM_XWRAP_MODE_XRCM;//Set wrap mode as XRCM if XTV is already in PVR mode.
		}
		else
		{
			xwrap_mode = URCM_XWRAP_MODE_PRCM;//Set wrap mode as XRCM if XTV is not yet in PVR mode.
		}

		xinit_func.entering_mode_func = URCM_XWrap_Enter_Mode_Callback;
		xinit_func.stop_device_activity_func = URCM_XWrap_Stop_Dev_Callback;

		//Register with XINIT for XTV mode changes
		stat = XINIT_RegisterCommandFuncs((XCHAR*)URCM_CLIENT_NAME,xinit_func,0,&xinit_hndl);
	}
#else
	xwrap_mode = URCM_XWRAP_MODE_XRCM; //XWrap mode will always be XRCM incase of PVR and Zapper.
#endif

	if(XSTATUS_OK == stat)
	{

		if(URCM_XWRAP_MODE_XRCM == xwrap_mode)//If the XTV is PVR mode
		{
			//Add to XCLIENT as a client
			stat = XCLIENT_Add((XUCHAR*)URCM_CLIENT_NAME,&rcm_client_id);

			//Set the RCM notification function with xclient
			if(XSTATUS_OK == stat)
			{
				stat = XCLIENT_Open(rcm_client_id,E_XCLIENT_NOTIFY_TYPE_FUNCTION,URCM_XWrap_Xclient_Callback);
			}

			//Register for XRCM notifications
			if(XSTATUS_OK == stat)
			{
				stat = XCLIENT_SetPropNumber(rcm_client_id,E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED);
			}

			//Register with RCM as resolver using xclient ID.
			if(XSTATUS_OK == stat)
			{
				stat = XRCM_RegisterResolver(rcm_client_id,0);
			}
			
		}
#if ((defined FEATURE_XTV_TWO_STEP_INIT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
		else //If the XTV is not in PVR mode
		{
			//Add to PCLIENt as a client
			stat = PCLIENT_Add((XUCHAR*)URCM_CLIENT_NAME,&rcm_client_id);
		}
#endif
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	if(XSTATUS_OK == stat)
		return URCM_STATUS_OK;
	else
		return URCM_STATUS_ERROR;
}

URCM_STATUS URCM_XWrap_Term(void)
{
	XDEBUG_DEFINE_FUNC("URCM_XWrap_Term")

	XSTATUS stat = XSTATUS_OK;

#ifdef FEATURE_XTV_TWO_STEP_INIT
	//Unregister with XINIT
	stat = XINIT_UnregisterCommandFuncs(xinit_hndl);
	xinit_hndl = XINIT_ILLEGAL_HANDLE;
#endif

	if(XSTATUS_OK == stat)
	{
		if(URCM_XWRAP_MODE_XRCM == xwrap_mode)//If the XTV is PVR mode
		{
			//Close xclient ID
			stat = XCLIENT_Close(rcm_client_id);

			if(XSTATUS_OK == stat)
			{	
				//Delete xclient ID
				stat = XCLIENT_Delete(rcm_client_id);
			}
		}
#if ((defined FEATURE_XTV_TWO_STEP_INIT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
		else //If the XTV is not in PVR mode
		{
			//Delete pclient ID
			stat = PCLIENT_Delete(rcm_client_id);
		}
#endif		
		xwrap_mode = URCM_XWRAP_MODE_NONE;
		
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
	if(XSTATUS_OK == stat)
		return URCM_STATUS_OK;
	else
		return URCM_STATUS_ERROR;
}


void URCM_XWrap_HandleMsg (URCM_MSG* msg)
{
	XDEBUG_DEFINE_FUNC("URCM_XWrap_HandleMsg")

	URCM_STATUS stat = URCM_STATUS_OK;	

#ifdef FEATURE_XTV_TWO_STEP_INIT
	XSTATUS xstat = XSTATUS_OK;
	XINIT_MODE_BITMASK xinit_mode = E_XINIT_MODE_UNDEF;

	if(URCM_MSG_TYPE_XINIT_MODE_CHANGE == (URCM_MSG_TYPE)msg->type)//If message is XTV mode change
	{
		xinit_mode = (XINIT_MODE_BITMASK)msg->data;
		
		XDEBUG_LOW_REPORT_1(0u,"Called for mode: %d",xinit_mode);

		//If transition of from LIVE to PVR
		if((URCM_XWRAP_MODE_PRCM == xwrap_mode) && (XINIT_MODE_FULL_PVR == xinit_mode))
		{
			xwrap_mode = URCM_XWRAP_MODE_XRCM;//Set wrap mode as XRCM
			
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
			xstat = PCLIENT_Delete(rcm_client_id);//Delete pclient ID.
#endif
			if(XSTATUS_OK == xstat)
			{
				//Add to XCLIENT as a client
				xstat = XCLIENT_Add((XUCHAR*)URCM_CLIENT_NAME,&rcm_client_id);
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the RCM notification function with xclient
				xstat = XCLIENT_Open(rcm_client_id,E_XCLIENT_NOTIFY_TYPE_FUNCTION,URCM_XWrap_Xclient_Callback);
			}
			
			//Register for XRCM notifications
			if(XSTATUS_OK == stat)
			{
				stat = XCLIENT_SetPropNumber(rcm_client_id,E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED);
			}
			
			if(XSTATUS_OK == xstat)
			{
				//Register with RCM as resolver using xclient ID.
				xstat = XRCM_RegisterResolver(rcm_client_id,0);
			}


		}
		else if ((URCM_XWRAP_MODE_XRCM == xwrap_mode) && (XINIT_MODE_LIVE_ONLY == xinit_mode))	//If transition of from PVR to LIVE
		{
			xwrap_mode = URCM_XWRAP_MODE_PRCM;//Set wrap mode as XRCM

			//Close xclient ID
			xstat = XCLIENT_Close(rcm_client_id);

			if(XSTATUS_OK == xstat)
			{
				//Delete xclient ID
				xstat = XCLIENT_Delete(rcm_client_id);
			}
			
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
			if(XSTATUS_OK == xstat)
			{
				//Add to PCLIENt as a client
				xstat = PCLIENT_Add((XUCHAR*)URCM_CLIENT_NAME,&rcm_client_id);
			}
#endif			
		}

		if(XSTATUS_OK == xstat)//Inform XINIT that the transition is handled
			stat = (URCM_STATUS)XINIT_ClientEnteredMode(xinit_hndl,xinit_mode,XSTATUS_OK);
	}
	else if(URCM_MSG_TYPE_XINIT_STOP_DEV == (URCM_MSG_TYPE)msg->type)//If message type is stop device
	{
		XDEBUG_LOW_REPORT_1(0u,"Called for stop device: %d",msg->data);
		
		//Inform XINIT that the device stop is handled
		stat = (URCM_STATUS)XINIT_ClientStoppedDevice(xinit_hndl,(XDEVMAN_PHYSICAL_DEVICE_HANDLE)msg->data,XSTATUS_OK);
	}
	else
#endif		
	{
		stat = URCM_STATUS_INVALID_PARAMETER;
	}
	
	XDEBUG_ASSERT(URCM_STATUS_OK == stat) ;
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
}

URCM_STATUS URCM_XWrap_ValidateRequest (URCM_REQUEST_TYPE request_type)
{
	URCM_STATUS stat = URCM_STATUS_OK;

	if(URCM_XWRAP_MODE_PRCM == xwrap_mode)//Only live and remind request are valid in PRCM mode
	{
		if((URCM_REQUEST_TYPE_LIVE != request_type) && (URCM_REQUEST_TYPE_REMIND != request_type))
			stat = URCM_STATUS_INVALID_PARAMETER;
	}

	return stat;
}

#if ((defined FEATURE_XTV_TWO_STEP_INIT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
XSTATUS URCM_XWrap_CreateConflictParams(XRCM_CONFLICT_PARAMS_HANDLE	 *p_param_bag)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_CreateConflictParams(p_param_bag);
	}
	else
	{
		stat = PRCM_CreateConflictParams(p_param_bag);
	}

	return stat;
}

XSTATUS URCM_XWrap_GetConflictType(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_CONFLICT_TYPE *p_conflict_type)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_GetConflictType(conflict_handle,p_conflict_type);
	}
	else
	{
		stat = PRCM_GetConflictType(conflict_handle,p_conflict_type);
	}

	return stat;
}

XSTATUS URCM_XWrap_IsResolved(	XRCM_CONFLICT_HANDLE conflict_handle,XBOOL *p_is_resolved)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_IsResolved(conflict_handle,p_is_resolved);
	}
	else
	{
		stat = PRCM_IsResolved(conflict_handle,p_is_resolved);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetConflictType(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XRCM_CONFLICT_TYPE conflict_type)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetConflictType(param_bag,conflict_type);
	}
	else
	{
		stat = PRCM_SetConflictType(param_bag,conflict_type);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetConflictStrategy(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XRCM_STRATEGY_VAL strategy)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetConflictStrategy(param_bag,strategy);
	}
	else
	{
		stat = PRCM_SetConflictStrategy(param_bag,strategy);
	}

	return stat;
}

XSTATUS URCM_XWrap_GetConflictHandle(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XCLIENT_ID client,XRCM_CONFLICT_HANDLE *p_conflict_handle,XBOOL *p_exists)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_GetConflictHandle(param_bag,client,p_conflict_handle,p_exists);
	}
	else
	{
		stat = PRCM_GetConflictHandle(param_bag,client,p_conflict_handle,p_exists);
	}

	return stat;
}

XSTATUS URCM_XWrap_ReleaseConflictParams(XRCM_CONFLICT_PARAMS_HANDLE param_bag)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_ReleaseConflictParams(param_bag);
	}
	else
	{
		stat = PRCM_ReleaseConflictParams(param_bag);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetTargetQuota(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XQUOTA_ID quota_id)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetTargetQuota(param_bag,quota_id);
	}
	else
	{
		stat = PRCM_SetTargetQuota(param_bag,quota_id);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetLiveStrategy(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XULONG strategy)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetLiveStrategy(param_bag,strategy);
	}
	else
	{
		stat = PRCM_SetLiveStrategy(param_bag,strategy);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetLivePriority(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XULONG priority)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetLivePriority(param_bag,priority);
	}
	else
	{
		stat = PRCM_SetLivePriority(param_bag,priority);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetLiveSource(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XLOCATOR *p_source)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetLiveSource(param_bag,p_source);
	}
	else
	{
		stat = PRCM_SetLiveSource(param_bag,p_source);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetLiveDestination(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XLOCATOR *p_dest)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetLiveDestination(param_bag,p_dest);
	}
	else
	{
		stat = PRCM_SetLiveDestination(param_bag,p_dest);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetProgramId(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XPROGRAM_ID program_id)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetProgramId(param_bag,program_id);
	}
	else
	{
		stat = PRCM_SetProgramId(param_bag,program_id);
	}

	return stat;
}

XSTATUS URCM_XWrap_BeginConflictSession(XRCM_CONFLICT_HANDLE conflict_handle,XCLIENT_ID client,XRCM_SESSION_HANDLE *p_session)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_BeginConflictSession(conflict_handle,client,p_session);
	}
	else
	{
		stat = PRCM_BeginConflictSession(conflict_handle,client,p_session);
	}

	return stat;
}

XSTATUS URCM_XWrap_AddJobToResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_JOB_HANDLE job,XRCM_CANCEL_PARAMS_HANDLE cancel_params)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_AddJobToResolution(conflict_handle,session_handle,job,cancel_params);
	}
	else
	{
		stat = PRCM_AddJobToResolution(conflict_handle,session_handle,job,cancel_params);
	}

	return stat;
}

XSTATUS URCM_XWrap_TestResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XBOOL *is_resolved)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_TestResolution(conflict_handle,session_handle,is_resolved);
	}
	else
	{
		//It shall not retuen error
		stat = PRCM_TestResolution(conflict_handle,session_handle,is_resolved);
	}

	return stat;
}

XSTATUS URCM_XWrap_CommitResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XBOOL only_if_resolved,XBOOL *is_resolved)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_CommitResolution(conflict_handle,session_handle,only_if_resolved,is_resolved);
	}
	else
	{
		stat = PRCM_CommitResolution(conflict_handle,session_handle,only_if_resolved,is_resolved);
	}

	return stat;
}

XSTATUS URCM_XWrap_EndConflictSession(XRCM_CONFLICT_HANDLE conflict_handle,XCLIENT_ID client,XRCM_SESSION_HANDLE session)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_EndConflictSession(conflict_handle,client,session);
	}
	else
	{
		stat = PRCM_EndConflictSession(conflict_handle,client,session);
	}

	return stat;
}

XSTATUS URCM_XWrap_GetRecordJobByProgId(XPROGRAM_ID prog_id,XRCM_JOB_HANDLE	*p_job_handle)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_GetRecordJobByProgId(prog_id,p_job_handle);
	}
	else
	{
		stat = PRCM_GetRecordJobByProgId(prog_id,p_job_handle);
	}

	return stat;
}

XSTATUS URCM_XWrap_OpenQueryWithParams(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_TYPE query_type,XBOOL consider_resolution,XRCM_QUERY_PARAMETERS* query_parameters,XRCM_QUERY_HANDLE *p_query_handle)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_OpenQueryWithParams(conflict_handle,session_handle,query_type,consider_resolution,query_parameters,p_query_handle);
	}
	else
	{	
		//PRCM doesn`t require the params
		stat = PRCM_OpenQuery(conflict_handle,session_handle,query_type,consider_resolution,p_query_handle);
	}

	return stat;
}

XSTATUS URCM_XWrap_QueryGetNextSets(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET *p_jobs,int *p_num_sets)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_QueryGetNextSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
	}
	else
	{//It shall not retuen error
		stat = PRCM_QueryGetNextSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
	}

	return stat;
}

XSTATUS URCM_XWrap_QueryGetNextJobs(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,XRCM_JOB_SET *p_jobs)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_QueryGetNextJobs(conflict_handle,session_handle,query_handle,p_jobs);
	}
	else
	{
		stat = PRCM_QueryGetNextJobs(conflict_handle,session_handle,query_handle,p_jobs);
	}

	return stat;
}

XSTATUS URCM_XWrap_CloseQuery(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_CloseQuery(conflict_handle,session_handle,query_handle);
	}
	else
	{
		stat = PRCM_CloseQuery(conflict_handle,session_handle,query_handle);
	}

	return stat;
}

XSTATUS URCM_XWrap_ReleaseConflictHandle(XRCM_CONFLICT_HANDLE conflict_handle,XCLIENT_ID client)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_ReleaseConflictHandle(conflict_handle,client);
	}
	else
	{
		stat = PRCM_ReleaseConflictHandle(conflict_handle,client);
	}

	return stat;
}

XSTATUS URCM_XWrap_GetJobByLocator(XLOCATOR* locator,RCM_JOB_TYPE job_type,XRCM_JOB_HANDLE *p_job_handle)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_GetJobByLocator(locator,job_type,p_job_handle);
	}
	else
	{
		stat = PRCM_GetJobByLocator(locator,job_type,p_job_handle);
	}

	return stat;
}

XSTATUS URCM_XWrap_SetConflictInfo(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XRCM_CONFLICT_INFO_TYPE conflict_info_type,XDATA *conflict_data)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_SetConflictInfo(param_bag,conflict_info_type,conflict_data);
	}
	else
	{
		stat = PRCM_SetConflictInfo(param_bag,conflict_info_type,conflict_data);
	}

	return stat;
}

XSTATUS URCM_XWrap_GetJobSpecificInfo(XRCM_JOB_HANDLE job_handle,XRCM_JOB_SPECIFIC_INFO *p_info)
{
	XSTATUS stat = XSTATUS_OK;

	if(URCM_XWRAP_MODE_XRCM == xwrap_mode)
	{
		stat = XRCM_GetJobSpecificInfo(job_handle,p_info);
	}
	else
	{
		stat = PRCM_GetJobSpecificInfo(job_handle,p_info);
	}

	return stat;
}

#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

static XSTATUS URCM_XWrap_Enter_Mode_Callback(XINIT_MODE_BITMASK mode,	 XULONG	user_data)
{
	XDEBUG_DEFINE_FUNC("URCM_XWrap_Enter_Mode_Callback")

	XSTATUS stat = XSTATUS_OK;
	URCM_MSG 	msg = {0};
	
	XDEBUG_LOW_REPORT_1(0u,"Called for mode: %d",mode);
	
	msg.module = URCM_RCM_MODULE;
	msg.type   = URCM_MSG_TYPE_XINIT_MODE_CHANGE;
	msg.data   = (ULONG)mode;

	stat = URCM_SendMsg(&msg);
	
	if(URCM_STATUS_OK == stat)
		stat = XSTATUS_OK;
	else
		stat = XSTATUS_ERROR;
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;

}

static XSTATUS URCM_XWrap_Stop_Dev_Callback	(XDEVMAN_PHYSICAL_DEVICE_HANDLE	hPDevice,XINIT_STOP_DEVICE_REASON reason, XULONG user_data)
{
	XDEBUG_DEFINE_FUNC("URCM_XWrap_Stop_Dev_Callback")

	XSTATUS stat = XSTATUS_OK;
	URCM_MSG 	msg = {0};
	
	XDEBUG_LOW_REPORT_1(0u,"Called for device: %d",hPDevice);
	
	msg.module = URCM_RCM_MODULE;
	msg.type   = URCM_MSG_TYPE_XINIT_STOP_DEV;
	msg.data   = (ULONG)hPDevice;

	stat = URCM_SendMsg(&msg);
	
	if(URCM_STATUS_OK == stat)
		stat = XSTATUS_OK;
	else
		stat = XSTATUS_ERROR;
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;

}

#endif

static XSTATUS URCM_XWrap_Xclient_Callback (XCLIENT_ID client_id, XCLIENT_notifyParams *params )
{
	XDEBUG_DEFINE_FUNC("URCM_XWrap_Xclient_Callback")

	XSTATUS stat = XSTATUS_OK;

	XDEBUG_LOW_REPORT_2(0u,"Called for notification: %d and handle: 0x%x",params->reason,params->identifier);
	
	stat =	URCM_RCM_NotifyCallback(params->reason,params->identifier);

	if(URCM_STATUS_OK == stat)
		stat = XSTATUS_OK;
	else
		stat = XSTATUS_ERROR;
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;

}

