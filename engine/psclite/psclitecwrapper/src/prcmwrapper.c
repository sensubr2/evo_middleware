/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name        :  PSC Lite                                           							*
*  Task/Module Name    :  PSC Lite Resource Conflict Module                        				*
*  File Name           :  Prcmwrapper.c                                            						*
*  Author              :  Pranay Jain                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  Handles all the Resourse Conflicts                  					*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. ClearCase for Modification History)                    				*
*  -------------------------------------------------------                    		*
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   Aug 13 2009 16:01:58  $ 				*
*                                                                             								*
****************************************************************************/

#include <time.h>
#include <string.h>

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "x37_rcm.h"
#include "x37_ctlg.h"

/* App Engine specific headers */

#include "memcfg.h"

/*PSC Lite specific headers*/
#include "psclite_nvram.h"
#include "pcatalog.h"
#include "p37_rcm.h"

XSTATUS XRCM_GetConflictHandle(_in_ XRCM_CONFLICT_PARAMS_HANDLE	param_bag, _in_ XCLIENT_ID client, _out_ XRCM_CONFLICT_HANDLE *p_conflict_handle  ,_out_ XBOOL *p_exists)
{
        return PRCM_GetConflictHandle(param_bag, client, p_conflict_handle, p_exists);
}

XSTATUS XRCM_ReleaseConflictHandle(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XCLIENT_ID client)
{
        return PRCM_ReleaseConflictHandle(conflict_handle, client);
}

XSTATUS XRCM_BeginConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XCLIENT_ID client, _out_ XRCM_SESSION_HANDLE *p_session )
{
        return PRCM_BeginConflictSession(conflict_handle,  client,  p_session );
}

XSTATUS XRCM_EndConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XCLIENT_ID client, _in_ XRCM_SESSION_HANDLE session)
{
        return PRCM_EndConflictSession(conflict_handle,  client, session);
}

XSTATUS XRCM_OpenQuery(_in_ XRCM_CONFLICT_HANDLE	conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_TYPE	query_type, _in_ XBOOL consider_resolution,_out_ XRCM_QUERY_HANDLE	*p_query_handle)
{
        return PRCM_OpenQuery(conflict_handle, session_handle, query_type, consider_resolution,p_query_handle);
}

XSTATUS XRCM_OpenQueryWithParams(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_TYPE query_type, _in_ XBOOL consider_resolution, _in_ XRCM_QUERY_PARAMETERS *query_params, _out_ XRCM_QUERY_HANDLE *p_query_handle)
{
        return PRCM_OpenQuery(conflict_handle, session_handle, query_type, consider_resolution,p_query_handle);
}

XSTATUS XRCM_CloseQuery(_in_ XRCM_CONFLICT_HANDLE	conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_HANDLE query_handle)
{
        return PRCM_CloseQuery(conflict_handle,session_handle, query_handle);
}

XSTATUS XRCM_QueryGetNextJobs(_in_ XRCM_CONFLICT_HANDLE	conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_HANDLE query_handle,_out_ XRCM_JOB_SET *p_jobs)
{
        return PRCM_QueryGetNextJobs(conflict_handle,session_handle,query_handle,p_jobs);
}

XSTATUS XRCM_CreateConflictParams(_out_ XRCM_CONFLICT_PARAMS_HANDLE *p_param_bag)
{
	return PRCM_CreateConflictParams(p_param_bag);
}

XSTATUS XRCM_ReleaseConflictParams(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag)
{
	return PRCM_ReleaseConflictParams(param_bag);
}

XSTATUS XRCM_SetProgramId(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag, _in_ XPROGRAM_ID program_id)
{
	return PRCM_SetProgramId(param_bag, program_id);
}

XSTATUS XRCM_SetConflictType(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag,_in_ XRCM_CONFLICT_TYPE conflict_type)
{
	return PRCM_SetConflictType(param_bag,conflict_type);
}

XSTATUS XRCM_GetConflictType(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XRCM_CONFLICT_TYPE *p_conflict_type)
{
	return PRCM_GetConflictType(conflict_handle, p_conflict_type);
}

XSTATUS XRCM_SetConflictStrategy(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag, _in_ XRCM_STRATEGY_VAL strategy)
{
	return PRCM_SetConflictStrategy(param_bag, strategy);
}

XSTATUS XRCM_GetCatalogItemProgId(_in_ XRCM_JOB_HANDLE job_handle, _out_ XPROGRAM_ID *p_prog_id)
{
	return PRCM_GetCatalogItemProgId(job_handle, p_prog_id);
}

XSTATUS XRCM_AddJobToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_JOB_HANDLE job,_in_ XRCM_CANCEL_PARAMS_HANDLE cancel_params)
{
        return PRCM_AddJobToResolution(conflict_handle,session_handle,job,cancel_params);
}

XSTATUS XRCM_GetRecordJobByProgId(_in_ XPROGRAM_ID prog_id, _out_ XRCM_JOB_HANDLE *p_job_handle)
{
	return PRCM_GetRecordJobByProgId(prog_id, p_job_handle);
}

XSTATUS XRCM_ResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle)
{
        return PRCM_ResetResolution(conflict_handle, session_handle);
}

XSTATUS XRCM_CommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL only_if_resolved, _out_ XBOOL *is_resolved)
{
        return PRCM_CommitResolution(conflict_handle, session_handle, only_if_resolved, is_resolved);
}

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING

XSTATUS XRCM_GetJobByLocator(XLOCATOR* locator,RCM_JOB_TYPE job_type,XRCM_JOB_HANDLE *p_job_handle)
{
	return PRCM_GetJobByLocator(locator,job_type,p_job_handle);
}

XSTATUS XRCM_SetConflictInfo(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XRCM_CONFLICT_INFO_TYPE conflict_info_type,XDATA *conflict_data)
{
	return PRCM_SetConflictInfo(param_bag,conflict_info_type,conflict_data);
}

XSTATUS XRCM_GetJobSpecificInfo(XRCM_JOB_HANDLE job_handle,XRCM_JOB_SPECIFIC_INFO *p_info)
{
	return PRCM_GetJobSpecificInfo(job_handle,p_info);
}

#endif

/************************************ STUBS ****************************************/

XSTATUS XRCM_GetDiskConflictMode(XRCM_CONFLICT_HANDLE conflict_handle, XCLIENT_ID client, E_XRCM_DISK_CONF_MODE *p_disk_conf_mode)
{
	return PRCM_GetDiskConflictMode(conflict_handle, client, p_disk_conf_mode);
}

XSTATUS XRCM_SetLiveSource(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XLOCATOR *p_source)
{
	return PRCM_SetLiveSource(param_bag, p_source);
}

XSTATUS XRCM_SetLiveDestination(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XLOCATOR *p_dest)
{
	return PRCM_SetLiveDestination(param_bag, p_dest);
}

XSTATUS XRCM_SetLiveStrategy(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XULONG strategy)
{
	return PRCM_SetLiveStrategy(param_bag, strategy);
}

XSTATUS XRCM_SetLivePriority(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XULONG priority)
{
	return PRCM_SetLivePriority(param_bag, priority);
}

XSTATUS XRCM_RegisterResolver(XCLIENT_ID	client,XRCM_RESOLVER_PARAMS_HANDLE	params)
{
	return PRCM_RegisterResolver(client,params);
}

XSTATUS XRCM_DeRegisterResolver(XCLIENT_ID	client)
{
	return PRCM_DeRegisterResolver(client);
}

XSTATUS XRCM_RemoveJobFromResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_JOB_HANDLE job)
{
	return PRCM_RemoveJobFromResolution(conflict_handle,session_handle, job);
}

XSTATUS XRCM_TestResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XBOOL *is_resolved)
{
	return PRCM_TestResolution(conflict_handle,session_handle,is_resolved);
}

XSTATUS XRCM_IsResolved(XRCM_CONFLICT_HANDLE conflict_handle,XBOOL *p_is_resolved)
{
	return PRCM_IsResolved(conflict_handle,p_is_resolved);
}

/************************************ UNUSED STUBS ****************************************/

XSTATUS XRCM_GetTuneOptions(XLOCATOR *p_dest,XRCM_TUNE_OPTIONS		*p_tune_options)
{
	return PRCM_GetTuneOptions(p_dest,p_tune_options);
}

XSTATUS XRCM_SetSpecificTuner(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,int	specific_physical_tuner)
{
	return PRCM_SetSpecificTuner(param_bag,specific_physical_tuner);
}

XSTATUS XRCM_SetTargetQuota(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XQUOTA_ID					quota_id)
{
	return PRCM_SetTargetQuota(	param_bag,quota_id);
}

XSTATUS XRCM_QueryGetNextSets(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET *p_jobs,int	*p_num_sets)
{
	return PRCM_QueryGetNextSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
}

XSTATUS XRCM_QueryGetPrevJobs(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_QUERY_HANDLE			query_handle,XRCM_JOB_SET				*p_jobs)
{
	return PRCM_QueryGetPrevJobs(conflict_handle,session_handle,query_handle,p_jobs);
}

XSTATUS XRCM_QueryGetPrevSets(XRCM_CONFLICT_HANDLE	conflict_handle,XRCM_SESSION_HANDLE	session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET	*p_jobs,int	*p_num_sets)
{
	return PRCM_QueryGetPrevSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
}

XSTATUS	XRCM_QueryGetNumSets(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_QUERY_HANDLE			query_handle,int							*p_num_sets                                /* \XRPC OUT */ )
{
	return PRCM_QueryGetNumSets(conflict_handle,session_handle,	query_handle,p_num_sets);
}

XSTATUS	XRCM_QueryGetNumJobs(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_QUERY_HANDLE			query_handle,int							set_index,int							*p_num_jobs                                  /* \XRPC OUT */ )
{
	return PRCM_QueryGetNumJobs(conflict_handle,session_handle,query_handle,set_index,p_num_jobs);
}

XSTATUS XRCM_ResolutionIsJobCancelled(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_JOB_HANDLE				job,XBOOL						*p_is_cancelled                                /* \XRPC OUT */ )
{
	return PRCM_ResolutionIsJobCancelled(conflict_handle,session_handle,job,p_is_cancelled);
}

XSTATUS XRCM_GetJobPropValue(XRCM_JOB_HANDLE  job_handle,XRCM_JOB_PROP prop,XDATA *xdata)
{
    return PRCM_GetJobPropValue(job_handle, prop, xdata);
}

