/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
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

/* project include files */
#include "xtvtypes.h"
#include "rcm.h"
#include "x37_rcm.h"
#include "x37_setup.h"

#include "xtvser_common.h"	/*Applicable for phase1 only*/
#include "x37_ctlg.h" /*Applicable for phase1 only*/
#include "xinfo.h"	/*Applicable for phase1 only*/
#include "ctlg.h" /*Applicable for phase1 only*/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define live1_hndl  0
#define rec1_hndl  1
#define rec2_hndl  2
#define rem_hndl  3
#define live2_hndl  4

/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern int isToReturnConflict;
extern int isResolved;

extern XRCM_NOTIFY_CALLBACK immConflictCallback;

extern const XRCM_CONFLICT_HANDLE tuner_imm_conf_hndl;
extern const XRCM_CONFLICT_HANDLE disk_imm_conf_hndl;

extern XINIT_MODE_BITMASK sys_mode;
extern XINIT_COMMAND_FUNCS	xinit_callback;

static XCLIENT_notifyFUNC xclient_callback = 0;
 /*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

 XSTATUS stub_callback (XULONG notification, XULONG payload)
{
	XCLIENT_notifyParams param ={0};
	param.reason = notification;
	param.identifier = payload;
	xclient_callback(0,&param);
	return 0;
}

 XSTATUS XRCM_RegisterResolverEx(
					 XRCM_NOTIFY_CALLBACK	 callback,
					 XCLIENT_ID					 *client)
{
	 immConflictCallback = callback;
	 *client = 111;
	 return 0;
}

 XSTATUS XRCM_RegisterResolver(
					 XCLIENT_ID 				 client,
					 XRCM_RESOLVER_PARAMS_HANDLE params)
 {
   immConflictCallback = stub_callback;
	 return 0;
 }


 XSTATUS XRCM_GetCatalogItemProgId(
					XRCM_JOB_HANDLE			job_handle,
					XPROGRAM_ID				*p_prog_id   )
{
	return 0;
}



 XSTATUS XRCM_GetRecordJobByProgIdandStrategy(
					XPROGRAM_ID				prog_id,
					XRCM_REC_JOB_STRATEGY	rec_job_strategy,
					XRCM_JOB_HANDLE			*p_job_handle)
{
	return 0;
}


 XSTATUS XRCM_GetRecordJobByProgId(
					XPROGRAM_ID				prog_id,
					XRCM_JOB_HANDLE			*p_job_handle)
{
	return 0;
}

 XSTATUS XRCM_GetJobByLocator(
					XLOCATOR* 			locator, RCM_JOB_TYPE job_type,
					XRCM_JOB_HANDLE			*p_job_handle)
{
	return 0;
}
 XSTATUS XRCM_CreateConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE		*p_param_bag )
{
	return 0;
}

 XSTATUS XRCM_ReleaseConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE			param_bag)
{
	return 0;
}

PUBFUNC XSTATUS XRCM_SetConflictInfo(
					 XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					 XRCM_CONFLICT_INFO_TYPE		conflict_info_type,
					 XDATA							*conflict_data)
{
	return 0;
}
 XSTATUS XRCM_SetConflictType(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XRCM_CONFLICT_TYPE			conflict_type)
{
	return 0;
}
 XSTATUS XRCM_SetConflictStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
                    XRCM_STRATEGY_VAL			strategy)
{
	return 0;
}
 XSTATUS XRCM_SetProgramId(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XPROGRAM_ID					program_id)
{
	return 0;
}
 XSTATUS XRCM_SetLiveSource(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_source		)
{
	return 0;
}
 XSTATUS XRCM_SetLiveDestination(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_dest		)
{
	return 0;
}
 XSTATUS XRCM_SetLiveStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XULONG          			strategy)
{
	return 0;
}
 XSTATUS XRCM_SetLivePriority(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XULONG 		priority)
{
	return 0;
}
 XSTATUS XRCM_SetTargetQuota(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XQUOTA_ID					quota_id)
{
	return 0;
}
PUBFUNC XSTATUS XRCM_GetConflictInfo(
					 XRCM_CONFLICT_HANDLE			conflict_handle,
					 XRCM_CONFLICT_INFO_TYPE		conflict_info_type,
				 XDATA							*p_conflict_data)
{
	return 0;
}
 XSTATUS XRCM_GetConflictHandle(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XCLIENT_ID					client,
					XRCM_CONFLICT_HANDLE		*p_conflict_handle  ,
					XBOOL						*p_exists			 )
{
	if(isToReturnConflict)
		*p_conflict_handle = 1234;
	else
		*p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
		
	return 0;
}

 XSTATUS XRCM_GetConflictType(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_CONFLICT_TYPE		*p_conflict_type)
{
	if(conflict_handle == disk_imm_conf_hndl)
		*p_conflict_type = E_XRCM_TYPE_DISK_IMMEDIATE;
	else
		*p_conflict_type = E_XRCM_TYPE_TUNER_IMMEDIATE;
	
	return 0;
}

 XSTATUS XRCM_ReleaseConflictHandle(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client)
{
	return 0;
}
 XSTATUS XRCM_IsResolved(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XBOOL						*p_is_resolved   )
{
	return 0;
}
 XSTATUS XRCM_BeginConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			*p_session   )
{
	*p_session = 1234;

	return 0;
}

 XSTATUS XRCM_EndConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			session)
{
	return 0;
}
 XSTATUS XRCM_OpenQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_TYPE				query_type,
					XBOOL						consider_resolution,
					XRCM_QUERY_HANDLE			*p_query_handle   )
{
	*p_query_handle = query_type;
	return 0;
}
 XSTATUS XRCM_OpenQueryWithParams(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XRCM_QUERY_TYPE			query_type,
					XBOOL							consider_resolution,
					XRCM_QUERY_PARAMETERS*  query_parameters,
					XRCM_QUERY_HANDLE			*p_query_handle  )
{
	*p_query_handle = query_type;

	return 0;
}

 XSTATUS XRCM_CloseQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle)
{
	return 0;
}

 XSTATUS XRCM_QueryGetNextJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs  )
{
	static int i=0;

	if(E_XRCM_QUERY_TYPE_INITIATING_JOBS == query_handle)
		{
			
			
			p_jobs[0].actual_num_jobs = 1;
			p_jobs[0].p_jobs[0] = rec1_hndl;
		}
		else if(E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING == query_handle)
		{
			
			
			p_jobs[0].actual_num_jobs = 4;
			p_jobs[0].p_jobs[0] = rec1_hndl;
			p_jobs[0].p_jobs[1] = rec2_hndl;
			p_jobs[0].p_jobs[2] = rem_hndl;
			p_jobs[0].p_jobs[3] = live1_hndl;
		}
		else if(E_XRCM_QUERY_TYPE_MONITORING_MONITORED == query_handle)
		{
			
			
			p_jobs[0].actual_num_jobs = 2;
			p_jobs[0].p_jobs[0] = live1_hndl;
			p_jobs[0].p_jobs[1] = live2_hndl;
		}
		else if(E_XRCM_QUERY_TYPE_MONITORING_AFFECTING == query_handle)
		{
			
			
			p_jobs[0].actual_num_jobs = 3;
			p_jobs[0].p_jobs[0] = rec1_hndl;
			p_jobs[0].p_jobs[1] = rec2_hndl;
			p_jobs[0].p_jobs[2] = rem_hndl;
		}
		else if(E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE == query_handle)
		{
			if(i == 0)
			{
				
				p_jobs[0].actual_num_jobs = 1;
				p_jobs[0].p_jobs[0] = rec2_hndl;
	
				i++;
			}
			else
			{
				p_jobs[0].actual_num_jobs = 0;
				i--;
			}
		}

	return 0;
}

 XSTATUS XRCM_QueryGetNextSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs    ,
					int							*p_num_sets  )
{


	if (E_XRCM_QUERY_TYPE_SUFFICIENT_SET == query_handle)
	{
		*p_num_sets = 3;

		 p_jobs[0].actual_num_jobs = 1;
		 p_jobs[0].p_jobs[0] = rec1_hndl;
	
		 p_jobs[1].actual_num_jobs = 1;
		 p_jobs[1].p_jobs[0] = live1_hndl;

		 p_jobs[2].actual_num_jobs = 2;
		 p_jobs[2].p_jobs[0] = rec2_hndl;
		 p_jobs[2].p_jobs[1] = rem_hndl;
	}
	
	
	return 0;
}

 XSTATUS XRCM_AddJobToResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XRCM_CANCEL_PARAMS_HANDLE	cancel_params)
{
	return 0;
}

 XSTATUS XRCM_CommitResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XBOOL					only_if_resolved,
					XBOOL					*is_resolved      )
{
	*is_resolved = isResolved;
	return 0;
}

 XSTATUS XRCM_TestResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XBOOL						*is_resolved      )
{
	return 0;
}



XSTATUS XRCM_GetJobSpecificInfo(
							XRCM_JOB_HANDLE	job,
							XRCM_JOB_SPECIFIC_INFO	*p_info)

{
	if ((job == live1_hndl) || (job == live2_hndl))
	{
		p_info->job_type = E_RCM_JOB_TYPE_LIVE;
	}
	else if(job == rec1_hndl)
	{
		p_info->job_type = E_RCM_JOB_TYPE_RECORDING;
		p_info->prog_id = XPROGHANDLE_ILLEGAL;
		p_info->rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_RECORD;
	}
	else if(job == rec2_hndl)
	{
		p_info->job_type = E_RCM_JOB_TYPE_RECORDING;
		p_info->prog_id = 1234;
		p_info->rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_RECORD;
	}
	else if(job == rem_hndl)
	{
		p_info->job_type = E_RCM_JOB_TYPE_RECORDING;
		p_info->prog_id = 1234;
		p_info->rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_REMINDER;
	}
	
	return 0;
}








PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle )
{

	return 0;
}	

PUBFUNC XSTATUS XCATALOG_GetNumItems (XCATHANDLE cat_handle ,
                                      XULONG *num )
{
	*num = 1;
	return 0;

}

PUBFUNC XSTATUS XCATALOG_GetItem(   XCATHANDLE     cat_handle,
                                  XPROGHANDLE *pProg_handle   ,
                                   XULONG         item_index)
{
 return 0;

}

 PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XLOCATOR_EVENT *event_ref)
{
 return 0;

}

PUBFUNC  XSTATUS CATALOG_IsManualRecordingItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *pB_ManualRec)
{
	*pB_ManualRec = XFALSE;
	return 0;

}

PUBFUNC XSTATUS XCATALOG_GetPropNumber(
					              XCATHANDLE     cat_handle,
					              XPROGHANDLE prog_handle,
					              XCATALOG_PROP prop_num,
					             XULONG         *pVal   )
 {
  return 0;
 
 }


 XSTATUS XSETUP_GetDeletionMode ( XDEL_MODE *pMode )
	 {
		*pMode =  E_XDEL_MODE_MANUAL;
		  return 0;
	 
	 }


XSTATUS XCLIENT_Add( XUCHAR * client_name,
								  XCLIENT_ID *pClient_id)
{
 return 0;

}

PUBFUNC XSTATUS XCLIENT_Open(XCLIENT_ID client_id,
							  XCLIENT_NOTIFY_TYPE notify_type,
							  XCLIENT_notifyFUNC func)
{
	xclient_callback = func;

return 0;
}

XSTATUS XCLIENT_Close(_in_ XCLIENT_ID client_id)
{

return 0;
}

XSTATUS XCLIENT_Delete(_in_ XCLIENT_ID client_id)
{

return 0;
}	

XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID client_id,
								   _in_ XCLIENT_PROP prop_num,
								   _in_ XULONG val)
{

	return 0;
}

 XSTATUS XINIT_GetCurrentMode(XINIT_MODE_BITMASK *pMode)
 {
	 *pMode = sys_mode;
	 return 0;
 }
 

 XSTATUS XINIT_RegisterCommandFuncs(XCHAR* clientName, XINIT_COMMAND_FUNCS command_funcs, XULONG user_data, XINIT_USER_HANDLE* phXinitUser)
 {
 	xinit_callback = command_funcs;
 	 return 0;
 }

 XSTATUS XINIT_UnregisterCommandFuncs(XINIT_USER_HANDLE hXinitUser)
{
		 return 0;
}

 XSTATUS XINIT_ClientEnteredMode (XINIT_USER_HANDLE hXinitUser, XINIT_MODE_BITMASK required_mode, XSTATUS mode_status)
 {
			  return 0;
 }


 XSTATUS XINIT_ClientStoppedDevice(XINIT_USER_HANDLE hXinitUser, XDEVMAN_PHYSICAL_DEVICE_HANDLE stopped_device, XSTATUS stop_status)
 {
				  return 0;
}
	 




 
 XSTATUS PCLIENT_Add( XUCHAR * client_name,
								   XCLIENT_ID *pClient_id)
 {
  return 0;
 
 }

 XSTATUS PCLIENT_Delete(_in_ XCLIENT_ID client_id)
 {
 
 return 0;
 }	 

 XSTATUS PRCM_GetRecordJobByProgId(
					XPROGRAM_ID				prog_id,
					XRCM_JOB_HANDLE			*p_job_handle)
{
	return 0;
}

 XSTATUS PRCM_GetJobByLocator(
					XLOCATOR* 			locator, RCM_JOB_TYPE job_type,
					XRCM_JOB_HANDLE			*p_job_handle)
{
	return 0;
}
 XSTATUS PRCM_CreateConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE		*p_param_bag )
{
	return 0;
}

 XSTATUS PRCM_ReleaseConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE			param_bag)
{
	return 0;
}

PUBFUNC XSTATUS PRCM_SetConflictInfo(
					 XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					 XRCM_CONFLICT_INFO_TYPE		conflict_info_type,
					 XDATA							*conflict_data)
{
	return 0;
}
 XSTATUS PRCM_SetConflictType(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XRCM_CONFLICT_TYPE			conflict_type)
{
	return 0;
}
 XSTATUS PRCM_SetConflictStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
                    XRCM_STRATEGY_VAL			strategy)
{
	return 0;
}
 XSTATUS PRCM_SetProgramId(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XPROGRAM_ID					program_id)
{
	return 0;
}
 XSTATUS PRCM_SetLiveSource(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_source		)
{
	return 0;
}
 XSTATUS PRCM_SetLiveDestination(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_dest		)
{
	return 0;
}
 XSTATUS PRCM_SetLiveStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XULONG          			strategy)
{
	return 0;
}
 XSTATUS PRCM_SetLivePriority(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XULONG 		priority)
{
	return 0;
}
 XSTATUS PRCM_SetTargetQuota(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XQUOTA_ID					quota_id)
{
	return 0;
}
PUBFUNC XSTATUS PRCM_GetConflictInfo(
					 XRCM_CONFLICT_HANDLE			conflict_handle,
					 XRCM_CONFLICT_INFO_TYPE		conflict_info_type,
				 XDATA							*p_conflict_data)
{
	return 0;
}
 XSTATUS PRCM_GetConflictHandle(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XCLIENT_ID					client,
					XRCM_CONFLICT_HANDLE		*p_conflict_handle  ,
					XBOOL						*p_exists			 )
{
	if(isToReturnConflict)
		*p_conflict_handle = 1234;
	else
		*p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
		
	return 0;
}

 XSTATUS PRCM_GetConflictType(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_CONFLICT_TYPE		*p_conflict_type)
{
	return 0;
}

 XSTATUS PRCM_ReleaseConflictHandle(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client)
{
	return 0;
}
 XSTATUS PRCM_IsResolved(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XBOOL						*p_is_resolved   )
{
	return 0;
}
 XSTATUS PRCM_BeginConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			*p_session   )
{
	*p_session = 1234;

	return 0;
}

 XSTATUS PRCM_EndConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			session)
{
	return 0;
}
 XSTATUS PRCM_OpenQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_TYPE				query_type,
					XBOOL						consider_resolution,
					XRCM_QUERY_HANDLE			*p_query_handle   )
{
	*p_query_handle = query_type;
	return 0;
}
 XSTATUS PRCM_OpenQueryWithParams(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XRCM_QUERY_TYPE			query_type,
					XBOOL							consider_resolution,
					XRCM_QUERY_PARAMETERS*  query_parameters,
					XRCM_QUERY_HANDLE			*p_query_handle  )
{
	*p_query_handle = query_type;

	return 0;
}

 XSTATUS PRCM_CloseQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle)
{
	return 0;
}

 XSTATUS PRCM_QueryGetNextJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs  )
{
	static int i=0;

	if(E_XRCM_QUERY_TYPE_INITIATING_JOBS == query_handle)
		{
			
			
			p_jobs[0].actual_num_jobs = 1;
			p_jobs[0].p_jobs[0] = rec1_hndl;
		}
		else if(E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING == query_handle)
		{
			
			
			p_jobs[0].actual_num_jobs = 4;
			p_jobs[0].p_jobs[0] = rec1_hndl;
			p_jobs[0].p_jobs[1] = rec2_hndl;
			p_jobs[0].p_jobs[2] = rem_hndl;
			p_jobs[0].p_jobs[3] = live1_hndl;
		}


	return 0;
}

 XSTATUS PRCM_QueryGetNextSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs    ,
					int							*p_num_sets  )
{


	if (E_XRCM_QUERY_TYPE_SUFFICIENT_SET == query_handle)
	{
		*p_num_sets = 3;

		 p_jobs[0].actual_num_jobs = 1;
		 p_jobs[0].p_jobs[0] = rec1_hndl;
	
		 p_jobs[1].actual_num_jobs = 1;
		 p_jobs[1].p_jobs[0] = live1_hndl;

		 p_jobs[2].actual_num_jobs = 2;
		 p_jobs[2].p_jobs[0] = rec2_hndl;
		 p_jobs[2].p_jobs[1] = rem_hndl;
	}
	
	
	return 0;
}

 XSTATUS PRCM_AddJobToResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XRCM_CANCEL_PARAMS_HANDLE	cancel_params)
{
	return 0;
}

 XSTATUS PRCM_CommitResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XBOOL					only_if_resolved,
					XBOOL					*is_resolved      )
{
	*is_resolved = isResolved;
	return 0;
}

 XSTATUS PRCM_TestResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XBOOL						*is_resolved      )
{
	return 0;
}



XSTATUS PRCM_GetJobSpecificInfo(
							XRCM_JOB_HANDLE	job,
							XRCM_JOB_SPECIFIC_INFO	*p_info)

{
	 if(job == rem_hndl)
	{
		p_info->job_type = E_RCM_JOB_TYPE_RECORDING;
		p_info->prog_id = 1234;
		p_info->rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_REMINDER;
	}
	
	return 0;
}


