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
*  File Name           :  Prcm.c                                            							*
*  Author              :  Pranay Jain                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  Handles all the Resourse Conflicts                  					*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. ClearCase for Modification History)                 					*
*  -------------------------------------------------------                    		*
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   May 25 2009 16:01:58  $ 			*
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
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "xt_t048.h"
#endif
/* App Engine specific headers */

#include "memcfg.h"

/*PSC Lite specific headers*/
#include "psclite_nvram.h"
#include "pcatalog.h"
#include "p37_rcm.h"
#include "p37_ctlg.h"
#include "debuglog.h"

typedef struct
_PSC_CONFLICT_PARAMS
{
    XPROGHANDLE     			prog_handle;
    XRCM_CONFLICT_TYPE		conflict_type;
    XRCM_STRATEGY_VAL		conflict_strategy;	
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
	XULONG					start_time;
	XULONG					duration;	
	XLOCATOR				initiator_locator;
#endif

}PSC_CONFLICT_PARAMS;

typedef struct _CONFLICT_PARAMS_ENTRY
{
    /* PSC Conflict Params */
    PSC_CONFLICT_PARAMS conflict_params;
    /* Boolean denoting whether the entry is free for use or not. If the value is
    XTRUE then the entry is free for use, otherwise it is already occupied */
    XBOOL is_free;
} CONFLICT_PARAMS_ENTRY;

/*ULive00692598 PRCM_MAX_CONFLICTING_ITEMS should be equal to the    
    EPGE_NV_NUM_ALLOWED_BOOKINGS */  
#define PRCM_MAX_CONFLICTING_ITEMS ( EPGE_NV_NUM_ALLOWED_BOOKINGS )  

typedef struct
_CANCELLED_CONFLICT_LIST {
    XPROGHANDLE		prog_handle[PRCM_MAX_CONFLICTING_ITEMS];
    USHORT		list_size;
    BOOLEAN		is_valid_event_list;
}CANCELLED_CONFLICT_LIST;

typedef struct
_PSC_CONFLICT_INFO
{
    XRCM_CONFLICT_HANDLE    conflict_handle;
    XRCM_SESSION_HANDLE	session_handle;
    XRCM_QUERY_HANDLE		query_handle;
    XPROGHANDLE 			conflict_initiator;
    XRCM_STRATEGY_VAL		conflict_strategy;
    XRCM_CONFLICT_TYPE		conflict_type;
    CANCELLED_CONFLICT_LIST	cancelled_conf_events;

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
	XLOCATOR				initiator_locator;
	XULONG					start_time;
	XULONG					duration;
#endif

}PSC_CONFLICT_INFO;

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#define PRCM_TEMP_PROG_HNDL 0xFFFF /*Prog handle for the item which is not yet booked in pcatalog*/
#define PRCM_TEMP_JOB_HNDL 0xFFFFFFFE /*Job handle of the temp program*/
#endif

/* This module presently supports only single conflict handle at a time as per the requirement for zapper boxes.
Though in future this design can be extended to support multiple conflict handles and session if required*/ 
#define PRCM_VALID_PARAM_BAG	(1)
#define PRCM_VALID_CONFLICT_HANDLE	(1)
#define PRCM_VALID_SESSION_HANDLE	(1)
#define PRCM_VALID_QUERY_HANDLE	(1)

static PSC_CONFLICT_INFO f_conflict_info = {0};

static CONFLICT_PARAMS_ENTRY f_conflict_params = {{0}};

static XCATHANDLE f_general_cat_handle = XCATHANDLE_ILLEGAL;

static XCATHANDLE f_booked_cat_handle = XCATHANDLE_ILLEGAL;

/********************************************** static functions **************************************************/

static void InitialiseConflictParams(void);

static void InitialiseConflictInfo(void);

static void InitialiseCancelledConflictEventsList(void);

static void GenerateValidConflictHandle(XRCM_CONFLICT_HANDLE *p_conflict_handle,XPROGHANDLE     initiating_program_handle);

static XBOOL CheckForStartTimesConflict(_in_ NDS_TIME *start1,_in_ NDS_TIME *start2);

static XBOOL CheckForTimesOverlap(_in_ NDS_TIME *start1,_in_ NDS_TIME *end1,_in_ NDS_TIME *start2,_in_ NDS_TIME *end2);

static XSTATUS 
    GetEventTime(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle, _out_ NDS_TIME *program_start_time, _out_ NDS_TIME *program_end_time);

static XSTATUS CheckConflict(_in_ XPROGHANDLE program_handle, _in_ XRCM_STRATEGY_VAL conflict_strategy, _out_ XBOOL *p_is_exists);

/********************************************** PRCM APIs **************************************************/

XSTATUS PRCM_GetConflictHandle(_in_ XRCM_CONFLICT_PARAMS_HANDLE	param_bag, _in_ XCLIENT_ID client, _out_ XRCM_CONFLICT_HANDLE *p_conflict_handle  ,_out_ XBOOL *p_exists)
{
    XSTATUS         status							= XSTATUS_ERROR;
    static XBOOL	is_conflict_info_initialised	= XFALSE;

    PSC_ENTRY_DBG(("PRCM_GetConflictHandle"));

    if(is_conflict_info_initialised==XFALSE)
    {
        InitialiseConflictInfo();
        is_conflict_info_initialised = XTRUE;
    }
    
    if(p_conflict_handle!=NULL && p_exists!= NULL && param_bag == PRCM_VALID_PARAM_BAG)
    {
        *p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
        *p_exists = XFALSE;
        
        if(f_conflict_params.conflict_params.conflict_type == E_XRCM_TYPE_TUNER_BOOKING)
        {
            if(f_conflict_params.is_free == XFALSE)
            {
                /* check if conflict exists with the initiating program handle */
                status = CheckConflict(f_conflict_params.conflict_params.prog_handle, f_conflict_params.conflict_params.conflict_strategy, p_exists);
                if((status == XSTATUS_OK) && (*p_exists == XTRUE))
                {
                    GenerateValidConflictHandle(p_conflict_handle,f_conflict_params.conflict_params.prog_handle);
                }	
                else
                {
                    PSC_ERROR_DBG(("PRCM_GetConflictHandle: Error in CheckConflict"));
                }
            }
            else
            {
                PSC_ERROR_DBG(("PRCM_GetConflictHandle: Invalid Param Bag"));
            }
        }
        else
        if(f_conflict_params.conflict_params.conflict_type == E_XRCM_TYPE_TUNER_IMMEDIATE)
        {
            /*For Tuner Immediate Conflict this API must return XSTATUS_OK*/
            status = XSTATUS_OK;
        }
        else
        {
            PSC_ERROR_DBG(("PRCM_GetConflictHandle: Invalid conflict type"));
        }
    }
    PSC_EXIT_DBG(("PRCM_GetConflictHandle : status = %d",status));
    
    return status;
}


XSTATUS PRCM_ReleaseConflictHandle(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XCLIENT_ID client)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_ReleaseConflictHandle"));
    
    if((f_conflict_info.conflict_handle == PRCM_VALID_CONFLICT_HANDLE)&&
        (conflict_handle == f_conflict_info.conflict_handle))
    {
        InitialiseConflictInfo();
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_ReleaseConflictHandle: Invalid Conflict Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_ReleaseConflictHandle = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_BeginConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XCLIENT_ID client, _out_ XRCM_SESSION_HANDLE *p_session )
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_BeginConflictSession"));
    
    if((conflict_handle == PRCM_VALID_CONFLICT_HANDLE)&& 
        (f_conflict_info.session_handle == XRCM_SESSION_HANDLE_ILLEGAL)&&
        (p_session!=NULL))  
    {
        f_conflict_info.session_handle = PRCM_VALID_SESSION_HANDLE;
        *p_session = f_conflict_info.session_handle;
        InitialiseCancelledConflictEventsList();
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_BeginConflictSession: Invalid Conflict Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_BeginConflictSession = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_EndConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XCLIENT_ID client, _in_ XRCM_SESSION_HANDLE session)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_EndConflictSession"));
    
    if((conflict_handle == PRCM_VALID_CONFLICT_HANDLE)&& 
        (f_conflict_info.session_handle == PRCM_VALID_SESSION_HANDLE)&&
        (session == f_conflict_info.session_handle))
    {
        f_conflict_info.session_handle = XRCM_SESSION_HANDLE_ILLEGAL;
        f_conflict_info.cancelled_conf_events.is_valid_event_list = XFALSE;
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_EndConflictSession: Invalid Conflict Handle or Session Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_EndConflictSession = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_OpenQuery(_in_ XRCM_CONFLICT_HANDLE	conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_TYPE	query_type, _in_ XBOOL consider_resolution,_out_ XRCM_QUERY_HANDLE	*p_query_handle)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_OpenQuery"));
    
    if((conflict_handle == PRCM_VALID_CONFLICT_HANDLE)&& 
        (session_handle == PRCM_VALID_SESSION_HANDLE)&&
        (f_conflict_info.query_handle == XRCM_QUERY_HANDLE_ILLEGAL)&&
        (p_query_handle!=NULL))
    {
        switch(query_type)
        {
        case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER:
        case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER_SAME_START_TIME:
			
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
		case E_XRCM_QUERY_TYPE_INITIATING_JOBS:
		case E_XRCM_QUERY_TYPE_SUFFICIENT_SET:
            f_conflict_info.query_handle = query_type;
#else
	   		f_conflict_info.query_handle = PRCM_VALID_QUERY_HANDLE;
#endif			
            *p_query_handle = f_conflict_info.query_handle;
            xstatus = XSTATUS_OK;
            break;
        default:
            break;
        }
        
    }else
    {
        PSC_ERROR_DBG(("XRCM_OpenQuery: Invalid Conflict Handle or Session Handle or Query Type"));
    }
    
    PSC_EXIT_DBG(("XRCM_OpenQuery = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_CloseQuery(_in_ XRCM_CONFLICT_HANDLE	conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_HANDLE query_handle)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_CloseQuery"));
    
    if((conflict_handle == PRCM_VALID_CONFLICT_HANDLE)&& 
        (session_handle == PRCM_VALID_SESSION_HANDLE)&& 
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
        (f_conflict_info.query_handle != XRCM_QUERY_HANDLE_ILLEGAL)&& 
#else
		(f_conflict_info.query_handle == PRCM_VALID_QUERY_HANDLE)&& 
#endif
        (query_handle == f_conflict_info.query_handle))
    {
        f_conflict_info.query_handle = XRCM_QUERY_HANDLE_ILLEGAL;
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_CloseQuery: Invalid Conflict Handle or Session Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_CloseQuery = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_QueryGetNextJobs(_in_ XRCM_CONFLICT_HANDLE	conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_HANDLE query_handle,_out_ XRCM_JOB_SET *p_jobs)
{
    XSTATUS         status                  = XSTATUS_ERROR;
    XSTATUS         lock_status             = XSTATUS_ERROR;    
    XULONG		num_catalog_entries = 0;
    XPROGHANDLE     initiating_program_handle          = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE     comparing_program_handle          = XPROGHANDLE_ILLEGAL;
    NDS_TIME        conflict_start_time     = {0};
    NDS_TIME        conflict_end_time       = {0};
    ULONG            conflict_duration = 0;
    NDS_TIME        program_start_time     = {0};
    NDS_TIME        program_end_time       = {0};
    ULONG            program_duration = 0;
    XRCM_JOB_HANDLE job_handle_index 	= XRCM_JOB_HANDLE_ILLEGAL;
    ULONG		time_stamp = 0;
    ULONG      prog_id = 0;
    
    PSC_ENTRY_DBG(("XRCM_QueryGetNextJobs"));
    PSC_DEBUG_DBG(("XRCM_QueryGetNextJobs : conflict_handle = %ld",conflict_handle));
    
    if ((conflict_handle == PRCM_VALID_CONFLICT_HANDLE)&&
        (session_handle == PRCM_VALID_SESSION_HANDLE)&& 
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
		(query_handle != XRCM_QUERY_HANDLE_ILLEGAL)&& 
#else
		(query_handle == PRCM_VALID_QUERY_HANDLE)&& 
#endif
        (p_jobs != NULL))
    {
    	initiating_program_handle = f_conflict_info.conflict_initiator;
    
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    	if ((query_handle == E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER) || (query_handle == E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER_SAME_START_TIME))
    	{
    		status = PCATALOG_Lock(f_general_cat_handle);
			
			if(status == XSTATUS_OK)
			{
				if(initiating_program_handle == PRCM_TEMP_PROG_HNDL)
				{
					time_stamp = f_conflict_info.start_time;
					conflict_duration = f_conflict_info.duration;
					status = XSTATUS_OK;
				}
				else
#endif
				{
	        		status = PCATALOG_GetPropNumber(f_general_cat_handle,initiating_program_handle,E_XCATALOG_PROP_START_TIME,&time_stamp);
					status |= PCATALOG_GetPropNumber(f_general_cat_handle,initiating_program_handle,E_XCATALOG_PROP_DURATION,&conflict_duration);
				}
		        APIAnsiTimeTypeToNdsTime(&time_stamp, &conflict_start_time);
		        /* Convert duration from milliseconds to seconds */
		        conflict_duration = conflict_duration/1000;
		        status |= PCATALOG_GetNumItems(f_booked_cat_handle, &num_catalog_entries);
		        
		        if(status == XSTATUS_OK)
		        {
		            conflict_end_time.mjd = conflict_start_time.mjd;
		            conflict_end_time.mutc = conflict_start_time.mutc;
		            APIAddSecondsToNdsTime(&conflict_end_time, conflict_duration);
		            
		            /* Iterate through all items present in BOOKED CATALOG and look for conflicts*/
		            status = PCATALOG_FindFirstType(f_booked_cat_handle,E_XSORT_TIME, &comparing_program_handle);
		            if((status == XSTATUS_OK)&&(comparing_program_handle!=XPROGHANDLE_ILLEGAL))
		            {
		                while(comparing_program_handle!=XPROGHANDLE_ILLEGAL)
		                {
		                    /* Check if comparing_program_handle is not same as initiating_program_handle */
		                    if(initiating_program_handle != comparing_program_handle)
		                    {
		                    
		                        status = PSCLITE_GetPropNumber(f_booked_cat_handle,comparing_program_handle,E_XCATALOG_PROP_START_TIME,&time_stamp);
		                        APIAnsiTimeTypeToNdsTime(&time_stamp, &program_start_time);
		                        status |= PSCLITE_GetPropNumber(f_booked_cat_handle,comparing_program_handle,E_XCATALOG_PROP_DURATION,&program_duration);
		                        program_duration = program_duration/1000;

		                        if(status== XSTATUS_OK)
		                        {
		                            program_end_time.mjd = program_start_time.mjd;
		                            program_end_time.mutc = program_start_time.mutc;
		                            APIAddSecondsToNdsTime(&program_end_time, program_duration);
		                            
		                            /*check for start time conflict*/
		                            if ((f_conflict_info.conflict_strategy == E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS) 
		                                && (CheckForStartTimesConflict(&program_start_time, &conflict_start_time) == XTRUE))
		                            {
		                                PSCLITE_GetPropNumber(f_general_cat_handle,comparing_program_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
		                                p_jobs->p_jobs[job_handle_index++] = prog_id;
		                                PSC_DEBUG_DBG(("PRCM_GetConflictHandle: Start Time Conflict found : prog_id = %lu",prog_id));
		                            }
		                            else /*check for overlap*/
		                                if((CheckForTimesOverlap(&program_start_time,&program_end_time,&conflict_start_time,&conflict_end_time) == XTRUE)
		                                    && f_conflict_info.conflict_strategy != E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS)
		                                {
		                                    PSCLITE_GetPropNumber(f_general_cat_handle,comparing_program_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);	
		                                    p_jobs->p_jobs[job_handle_index++] = prog_id;
		                                    PSC_DEBUG_DBG(("PRCM_GetConflictHandle: Overlap Conflict found : prog_id = %lu",prog_id));
		                                }
		                        }
		                        else
		                        {
		                            status = XSTATUS_OK;
		                        }
		                    }
		                    else
		                    {
		                        PSC_EXIT_DBG(("XRCM_QueryGetNextJobs : initiating_program_handle = %d",initiating_program_handle));
		                    }
		                    status = PCATALOG_FindNextType(f_booked_cat_handle,E_XSORT_TIME, comparing_program_handle, &comparing_program_handle);
		                    if((status != XSTATUS_OK) || (comparing_program_handle == XPROGHANDLE_ILLEGAL))
		                    {
		                        /* We have reached end of filtered catalog ... break from while*/
		                        status = XSTATUS_OK;
		                        break;
		                    }				
		                }
		            }
		            p_jobs->actual_num_jobs = job_handle_index;
		            PSC_DEBUG_DBG(("XRCM_QueryGetNextJobs : actual_num_jobs = %ld",job_handle_index));
		        }
		        else
		        {
		            PSC_ERROR_DBG(("XRCM_QueryGetNextJobs: Invalid Program Handle"));
		        }

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING				
				lock_status = PCATALOG_Unlock(f_general_cat_handle);
				if(status == XSTATUS_OK)
				{
					status = lock_status;	
				}
			}	
    	}
		else if(query_handle == E_XRCM_QUERY_TYPE_INITIATING_JOBS)
		{
			p_jobs->p_jobs[0] = PRCM_TEMP_JOB_HNDL;
			p_jobs->actual_num_jobs = 1;
			status = XSTATUS_OK;
		}
		else
		{
			PSC_ERROR_DBG(("XRCM_QueryGetNextJobs: Invalid Query handle"));
		}
#endif		
	}
    else
    {
        PSC_ERROR_DBG(("XRCM_QueryGetNextJobs: Invalid Conflict Handle or Session Handle or Query Type"));
    }
    
    PSC_EXIT_DBG(("XRCM_QueryGetNextJobs : status = %d",status));
    
    return status;
}

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING				
XSTATUS PRCM_QueryGetNextSets(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET *p_jobs,int	*p_num_sets)
{
    XSTATUS         status                  = XSTATUS_ERROR;

    PSC_ENTRY_DBG(("XRCM_QueryGetNextSets"));
    PSC_DEBUG_DBG(("XRCM_QueryGetNextSets : conflict_handle = %ld",conflict_handle));
	
	if ((conflict_handle == PRCM_VALID_CONFLICT_HANDLE)&&
        (session_handle == PRCM_VALID_SESSION_HANDLE)&& 
        (query_handle != XRCM_QUERY_HANDLE_ILLEGAL)&&
        (p_jobs != NULL) && (p_num_sets != NULL) && (max_sets >=2) )
    {
    	if (query_handle == E_XRCM_QUERY_TYPE_SUFFICIENT_SET)
    	{
    		status = PRCM_QueryGetNextJobs(conflict_handle,session_handle,E_XRCM_QUERY_TYPE_INITIATING_JOBS,&(p_jobs[0]));

			if(status == XSTATUS_OK)
    			status = PRCM_QueryGetNextJobs(conflict_handle,session_handle,E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER,&(p_jobs[1]));

			if(status == XSTATUS_OK)
    			*p_num_sets = 2;
    	}
		else
		{
			PSC_ERROR_DBG(("XRCM_QueryGetNextSets: Invalid Query handle"));
		}
	}
    else
    {
        PSC_ERROR_DBG(("XRCM_QueryGetNextSets: Invalid Conflict Handle or Session Handle or Query Type"));
    }
    
    PSC_EXIT_DBG(("XRCM_QueryGetNextSets : status = %d",status));

	return status;
}
#endif

XSTATUS PRCM_CreateConflictParams(_out_ XRCM_CONFLICT_PARAMS_HANDLE *p_param_bag)
{
    XSTATUS xstatus =  XSTATUS_ERROR;
    static XBOOL conflict_params_initialised = XFALSE;
    
    PSC_ENTRY_DBG(("XRCM_CreateConflictParams"));
    if(p_param_bag!=NULL)
    {
        if(conflict_params_initialised == XFALSE)
        {
            InitialiseConflictParams();
            conflict_params_initialised = XTRUE;
        }
        
        if(f_conflict_params.is_free == XTRUE)
        {
            f_conflict_params.is_free = XFALSE;
            *p_param_bag = PRCM_VALID_PARAM_BAG;
            xstatus = XSTATUS_OK;
        }
    }
    
    PSC_EXIT_DBG(("XRCM_CreateConflictParams = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_ReleaseConflictParams(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag)
{
    XSTATUS xstatus =  XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_ReleaseConflictParams"));
    
    if((param_bag == PRCM_VALID_PARAM_BAG)&&
        (f_conflict_params.is_free == XFALSE))
    {
        InitialiseConflictParams();
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_ReleaseConflictParams: Invalid Param Bag"));
    }
    
    PSC_EXIT_DBG(("XRCM_ReleaseConflictParams = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_SetProgramId(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag, _in_ XPROGRAM_ID program_id)
{
    XSTATUS xstatus =  XSTATUS_ERROR;    
    XSTATUS         lock_status             = XSTATUS_ERROR;    
    
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    PSC_ENTRY_DBG(("XRCM_SetProgramId"));
    
    if(param_bag == PRCM_VALID_PARAM_BAG)
    {
        if((f_general_cat_handle == XCATHANDLE_ILLEGAL)||(f_booked_cat_handle == XCATHANDLE_ILLEGAL))
        {
            f_general_cat_handle = PSCLITE_GetCatalogHandle(CATALOG_GENERAL_ID);
            f_booked_cat_handle = PSCLITE_GetCatalogHandle(CATALOG_BOOKED_ID);
        }

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING				
		xstatus = PCATALOG_Lock(f_general_cat_handle);
		
		if(xstatus == XSTATUS_OK)
		{
#endif
			xstatus	 = PCATALOG_FindById(f_general_cat_handle,&prog_handle,program_id);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
			lock_status = PCATALOG_Unlock(f_general_cat_handle);
			if(xstatus == XSTATUS_OK)
			{
				xstatus = lock_status;	
			}
		}
#endif		
        if(xstatus == XSTATUS_OK)
        {
            f_conflict_params.conflict_params.prog_handle = prog_handle;
        }else
        {
            PSC_ERROR_DBG(("XRCM_SetProgramId: Invalid Program ID"));
        }
    }else
    {
        PSC_ERROR_DBG(("XRCM_SetProgramId: Invalid Param Bag"));
    }
    
    PSC_EXIT_DBG(("XRCM_SetProgramId = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_SetConflictType(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag,_in_ XRCM_CONFLICT_TYPE conflict_type)
{
    XSTATUS xstatus =  XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_SetConflictType"));

    /* This module supports only Tuner Booking Conflicts and returns OK for all Tuner Immediate Conflicts related calls*/ 
    if((param_bag == PRCM_VALID_PARAM_BAG)&&
        ((conflict_type == E_XRCM_TYPE_TUNER_BOOKING)||(conflict_type == E_XRCM_TYPE_TUNER_IMMEDIATE)))
    {
        f_conflict_params.conflict_params.conflict_type = conflict_type;
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_SetConflictType: Invalid Param Bag"));
    }
    
    PSC_EXIT_DBG(("XRCM_SetConflictType = %d",xstatus));
    
    return xstatus;
    
}

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING				
XSTATUS PRCM_SetConflictInfo(XRCM_CONFLICT_PARAMS_HANDLE param_bag,XRCM_CONFLICT_INFO_TYPE conflict_info_type,XDATA* conflict_data)
{
    XSTATUS xstatus =  XSTATUS_OK;
    
    PSC_ENTRY_DBG(("XRCM_SetConflictInfo"));

    if (param_bag == PRCM_VALID_PARAM_BAG)
    {
    	switch (conflict_info_type)
		{
			case E_XRCM_CONFLICT_LOCATOR:
					memcpy((void*)&(f_conflict_params.conflict_params.initiator_locator),(void*)conflict_data->data,conflict_data->length);
					break;
			
			case E_XRCM_CONFLICT_START_TIME:
					f_conflict_params.conflict_params.start_time = *((XULONG*)conflict_data->data);
					break;
					
			case E_XRCM_CONFLICT_DURATION:
					f_conflict_params.conflict_params.duration = *((XULONG*)conflict_data->data);
					break;

			case E_XRCM_CONFLICT_SUBTYPE:
					break;

			default:
				PSC_ERROR_DBG(("XRCM_SetConflictType: Invalid info type"));
				xstatus = XSTATUS_ERROR;	
    	}
        
    }
	else
    {
        PSC_ERROR_DBG(("XRCM_SetConflictType: Invalid Param Bag"));
		xstatus = XSTATUS_ERROR;
    }
    
    PSC_EXIT_DBG(("XRCM_SetConflictType = %d",xstatus));
    
    return xstatus;
    
}
#endif

XSTATUS PRCM_GetConflictType(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XRCM_CONFLICT_TYPE *p_conflict_type)
{
    XSTATUS xstatus =  XSTATUS_ERROR;
    
    PSC_ENTRY_DBG((" XRCM_GetConflictType"));
    
    if(conflict_handle == PRCM_VALID_CONFLICT_HANDLE && p_conflict_type!=NULL)
    {
        if(f_conflict_info.conflict_type == E_XRCM_TYPE_TUNER_BOOKING)
        {
            *p_conflict_type = f_conflict_info.conflict_type;
            xstatus = XSTATUS_OK;
        }else
           {
                PSC_ERROR_DBG(("XRCM_GetConflictType: Invalid Conflict Type"));
           }
    }else
    {
        PSC_ERROR_DBG(("XRCM_GetConflictType: Invalid Conflict Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_GetConflictType = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_SetConflictStrategy(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag, _in_ XRCM_STRATEGY_VAL strategy)
{
    XSTATUS xstatus =  XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_SetConflictStrategy"));
    
    if(param_bag == PRCM_VALID_PARAM_BAG)
    {
        f_conflict_params.conflict_params.conflict_strategy= strategy;
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_SetConflictStrategy: Invalid Param Bag"));
    }
    
    PSC_EXIT_DBG(("XRCM_SetConflictStrategy = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_GetCatalogItemProgId(_in_ XRCM_JOB_HANDLE job_handle, _out_ XPROGRAM_ID *p_prog_id)
{
    XSTATUS xstatus =  XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_GetCatalogItemProgId"));
    
    if(job_handle != XRCM_JOB_HANDLE_ILLEGAL && p_prog_id != NULL)
    {
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING				
    	if(job_handle == PRCM_TEMP_JOB_HNDL)
			*p_prog_id = XPROGRAM_ID_ILLEGAL; /*Illegal prog ID returned if the job handle is temp*/
		else
#endif
			*p_prog_id = job_handle;
        
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_GetCatalogItemProgId: Invalid Job Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_GetCatalogItemProgId = %d",xstatus));
    
    return xstatus;
}

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING				
XSTATUS PRCM_GetJobSpecificInfo(XRCM_JOB_HANDLE job_handle,XRCM_JOB_SPECIFIC_INFO *p_info)
{
	XSTATUS xstatus =  XSTATUS_ERROR;
	
	PSC_ENTRY_DBG(("XRCM_GetJobSpecificInfo"));
	
	if(p_info != NULL)
	{
		if(job_handle == PRCM_TEMP_JOB_HNDL)
		{
			p_info->prog_id = XPROGRAM_ID_ILLEGAL;
			memcpy((void*)&(p_info->locator),(void*)&(f_conflict_info.initiator_locator),sizeof(XLOCATOR));
		}
		else
		{
			p_info->prog_id = job_handle;
			XMW_LOCATOR_MakeNull(&(p_info->locator));
		}
		
		p_info->job_type = E_RCM_JOB_TYPE_RECORDING;
		p_info->rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_REMINDER;
		
        xstatus = XSTATUS_OK;
	}
	else
	{
		PSC_ERROR_DBG(("XRCM_GetJobSpecificInfo: Invalid info"));
	}
	
	PSC_EXIT_DBG(("XRCM_GetJobSpecificInfo = %d",xstatus));
	
	return xstatus;
}

XSTATUS PRCM_GetJobByLocator(XLOCATOR* locator,RCM_JOB_TYPE job_type,XRCM_JOB_HANDLE *p_job_handle)
{
	XSTATUS xstatus =  XSTATUS_ERROR;
	XBOOL is_same = XFALSE;
	
	PSC_ENTRY_DBG(("XRCM_GetJobByLocator"));
	
	if(p_job_handle != NULL && locator != NULL)
	{
		xstatus = XMW_LOCATOR_EVENT_IsSame(&(locator->type.event),&(f_conflict_info.initiator_locator.type.event),&is_same);
		
		if(xstatus == XSTATUS_OK && is_same == XTRUE)
		{
			*p_job_handle = PRCM_TEMP_JOB_HNDL;
		}
		
	}
	else
	{
		PSC_ERROR_DBG(("XRCM_GetJobByLocator: Invalid Job Handle"));
	}
	
	PSC_EXIT_DBG(("XRCM_GetJobByLocator = %d",xstatus));
	
	return xstatus;
}
#endif

XSTATUS PRCM_AddJobToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_JOB_HANDLE job,_in_ XRCM_CANCEL_PARAMS_HANDLE cancel_params)
{
    XSTATUS                 xstatus             = XSTATUS_ERROR;
	XSTATUS                 lock_status             = XSTATUS_ERROR;
    USHORT                  rcm_index               = 0;
    
    ULONG					prog_id 			= 0;
    XPROGHANDLE             prog_handle         = XPROGHANDLE_ILLEGAL;
    PSC_ENTRY_DBG(("XRCM_AddJobToResolution"));
    
    if(conflict_handle == PRCM_VALID_CONFLICT_HANDLE && session_handle == PRCM_VALID_SESSION_HANDLE)
    {
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING				
		xstatus = PCATALOG_Lock(f_general_cat_handle);
		
		if(xstatus == XSTATUS_OK)
		{
#endif	
			prog_id = job;
			xstatus  = PCATALOG_FindById(f_general_cat_handle,&prog_handle,prog_id);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
			lock_status = PCATALOG_Unlock(f_general_cat_handle);
			if(xstatus == XSTATUS_OK)
			{
				xstatus = lock_status;	
			}
		}
#endif	
        
        PSC_DEBUG_DBG(("XRCM_AddJobToResolution prog_id = %lu prog_handle = %d",prog_id,prog_handle));
        if(xstatus == XSTATUS_OK && f_conflict_info.cancelled_conf_events.is_valid_event_list == XTRUE)
        {
            rcm_index = f_conflict_info.cancelled_conf_events.list_size;
            f_conflict_info.cancelled_conf_events.prog_handle[rcm_index] = prog_handle;
            f_conflict_info.cancelled_conf_events.list_size++;
            PSC_DEBUG_DBG(("XRCM_AddJobToResolution: added prog_id = %lu, prog_handle = %d",job,prog_handle));
        }
    }
    else
    {
        PSC_ERROR_DBG(("XRCM_AddJobToResolution: Invalid Conflict Handle or Session Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_AddJobToResolution = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_GetRecordJobByProgId(_in_ XPROGRAM_ID prog_id, _out_ XRCM_JOB_HANDLE *p_job_handle)
{
    XSTATUS xstatus =  XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_GetRecordJobByProgId"));
    
    
    if(p_job_handle != NULL)
    {
        *p_job_handle = prog_id;
        PSC_DEBUG_DBG(("XRCM_GetRecordJobByProgId prog_id = %d",prog_id));
        xstatus = XSTATUS_OK;
    }
    else
    {
        PSC_ERROR_DBG(("XRCM_GetRecordJobByProgId: Invalid Program ID"));
    }
    
    
    PSC_EXIT_DBG(("XRCM_GetRecordJobByProgId = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_ResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    
    PSC_ENTRY_DBG(("XRCM_ResetResolution"));
    
    if(conflict_handle == PRCM_VALID_CONFLICT_HANDLE && session_handle == PRCM_VALID_SESSION_HANDLE && f_conflict_info.cancelled_conf_events.is_valid_event_list == XTRUE)
    {
        InitialiseCancelledConflictEventsList();
        xstatus = XSTATUS_OK;
    }else
    {
        PSC_ERROR_DBG(("XRCM_ResetResolution: Invalid Conflict Handle or Session Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_ResetResolution = %d",xstatus));
    
    return xstatus;
}


XSTATUS PRCM_CommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL only_if_resolved, _out_ XBOOL *is_resolved)
{
    XSTATUS     xstatus             = XSTATUS_ERROR;
	XSTATUS     lock_status             = XSTATUS_ERROR;
    USHORT      rcm_index               = 0;
    XBOOL is_conflicting = XFALSE;
    
    PSC_ENTRY_DBG(("XRCM_CommitResolution"));
    
    if(conflict_handle == PRCM_VALID_CONFLICT_HANDLE && session_handle == PRCM_VALID_SESSION_HANDLE
        && only_if_resolved == XFALSE && is_resolved != NULL && f_conflict_info.cancelled_conf_events.is_valid_event_list == XTRUE)
    {
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
      	xstatus = PCATALOG_Lock(f_general_cat_handle);
		
		if(xstatus == XSTATUS_OK)
		{
#endif		
	        for(rcm_index = 0,xstatus == XSTATUS_OK; rcm_index < f_conflict_info.cancelled_conf_events.list_size; rcm_index++)
	        {
	            PSC_DEBUG_DBG(("XRCM_CommitResolution::f_conflict_info.cancelled_conf_events.prog_handle[rcm_index] = %d",f_conflict_info.cancelled_conf_events.prog_handle[rcm_index]));
	            xstatus = PCATALOG_CommitDeleteItem(f_general_cat_handle,f_conflict_info.cancelled_conf_events.prog_handle[rcm_index]);
	            if(xstatus != XSTATUS_OK)
	            {
	                is_conflicting = XTRUE;
	            }
	        }
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
			lock_status = PCATALOG_Unlock(f_general_cat_handle);
			if(xstatus == XSTATUS_OK)
			{
				xstatus = lock_status;	
			}
		}
#endif        
        if(is_conflicting == XFALSE)
        {
            *is_resolved = XTRUE;
            InitialiseCancelledConflictEventsList();
        }
    }
    else
    {
        PSC_ERROR_DBG(("XRCM_CommitResolution: Invalid Conflict Handle or Session Handle"));
    }
    
    PSC_EXIT_DBG(("XRCM_CommitResolution = %d",xstatus));
    
    return xstatus;
}

XSTATUS PRCM_IsResolved(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XBOOL *p_is_resolved)
{
    XSTATUS			status						= XSTATUS_ERROR;
    XBOOL			is_conflict_exists			= XFALSE;

    PSC_ENTRY_DBG(("PRCM_IsResolved"));

    if((conflict_handle == PRCM_VALID_CONFLICT_HANDLE) && (p_is_resolved != NULL) && 
        (f_conflict_info.conflict_handle == PRCM_VALID_CONFLICT_HANDLE))
    {
        status = CheckConflict(f_conflict_info.conflict_initiator, f_conflict_info.conflict_strategy, &is_conflict_exists);
        if(status == XSTATUS_OK)
        {
            *p_is_resolved = !is_conflict_exists;
        }
        else
        {
            PSC_ERROR_DBG(("PRCM_IsResolved: Error in CheckConflict"));
        }
        PSC_DEBUG_DBG(("PRCM_IsResolved : is_resolved = %d",*p_is_resolved));
    }
    else
    {
        PSC_ERROR_DBG(("PRCM_IsResolved: Invalid Program Handle"));
    }
    
    PSC_EXIT_DBG(("PRCM_IsResolved : status = %d",status));

    return status;
}


/************************************ STUBS ****************************************/

XSTATUS PRCM_GetDiskConflictMode(XRCM_CONFLICT_HANDLE conflict_handle, XCLIENT_ID client, E_XRCM_DISK_CONF_MODE *p_disk_conf_mode)
{
    return XSTATUS_OK;
}

XSTATUS PRCM_SetLiveSource(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XLOCATOR *p_source)
{
    return XSTATUS_OK;
}

XSTATUS PRCM_SetLiveDestination(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XLOCATOR *p_dest)
{
    return XSTATUS_OK;
}

XSTATUS PRCM_SetLiveStrategy(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XULONG strategy)
{
    return XSTATUS_OK;
}

XSTATUS PRCM_SetLivePriority(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XULONG priority)
{
    return XSTATUS_OK;
}

XSTATUS PRCM_RegisterResolver(XCLIENT_ID	client,XRCM_RESOLVER_PARAMS_HANDLE	params)
{
    return XSTATUS_OK;
}

XSTATUS PRCM_DeRegisterResolver(XCLIENT_ID	client)
{
    return XSTATUS_OK;
}

XSTATUS PRCM_RemoveJobFromResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_JOB_HANDLE job)
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_TestResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XBOOL *is_resolved)
{
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
    return XSTATUS_OK;
#else
	return XSTATUS_ERROR;
#endif
}

/************************************ UNUSED STUBS ****************************************/

XSTATUS PRCM_GetTuneOptions(XLOCATOR *p_dest,XRCM_TUNE_OPTIONS		*p_tune_options)
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_SetSpecificTuner(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,int	specific_physical_tuner)
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_SetTargetQuota(XRCM_CONFLICT_PARAMS_HANDLE	param_bag,XQUOTA_ID					quota_id)
{
    return XSTATUS_ERROR;
}

#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
XSTATUS PRCM_QueryGetNextSets(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET *p_jobs,int	*p_num_sets)
{
    return XSTATUS_ERROR;
}
#endif

XSTATUS PRCM_QueryGetPrevJobs(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_QUERY_HANDLE			query_handle,XRCM_JOB_SET				*p_jobs)
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_QueryGetPrevSets(XRCM_CONFLICT_HANDLE	conflict_handle,XRCM_SESSION_HANDLE	session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET	*p_jobs,int	*p_num_sets)
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_QueryGetNumSets(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_QUERY_HANDLE			query_handle,int							*p_num_sets                                /* \XRPC OUT */ )
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_QueryGetNumJobs(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_QUERY_HANDLE			query_handle,int							set_index,int							*p_num_jobs                                  /* \XRPC OUT */ )
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_ResolutionIsJobCancelled(XRCM_CONFLICT_HANDLE		conflict_handle,XRCM_SESSION_HANDLE			session_handle,XRCM_JOB_HANDLE				job,XBOOL						*p_is_cancelled                                /* \XRPC OUT */ )
{
    return XSTATUS_ERROR;
}

XSTATUS PRCM_GetJobPropValue(XRCM_JOB_HANDLE  job_handle,XRCM_JOB_PROP prop, XDATA *xdata)
{
    return XSTATUS_ERROR;
}

/************************************Static Functions****************************************/

static XBOOL CheckForStartTimesConflict(_in_ NDS_TIME *start1,_in_ NDS_TIME *start2)
{
    XBOOL conflict = XFALSE;
    XDURATION conflict_interval = 0;
    LONG time_diff = 0;
    ULONG time_ansi_1 = 0;
    ULONG time_ansi_2 = 0;

#ifdef ENABLE_ADV_REMIND_SUPPORT 
    XSETUP_GetConflictIntervalTime(&conflict_interval);
#endif                    
    APINdsTimeToAnsiTimeType(start1, &time_ansi_1);
    APINdsTimeToAnsiTimeType(start2, &time_ansi_2);
    time_diff = (LONG)time_ansi_2 - (LONG)time_ansi_1;

    if ((time_diff >= -conflict_interval) && (time_diff <= conflict_interval))
    {
        conflict = XTRUE;
    }
    return conflict;
}

static XBOOL CheckForTimesOverlap(NDS_TIME *start1,NDS_TIME *end1, NDS_TIME *start2,
                                  NDS_TIME *end2)
{
    XSTATUS xstatus = XSTATUS_OK;
    XBOOL conflict = XFALSE;
    
    /*  check if both programs start at the same time */
    if ((start1->mjd == start2->mjd) && (start1->mutc == start2->mutc))
    {
        conflict = XTRUE;
    }
    
    /*  check if program 2 starts during program 1 */
    
    /*  check if  program 1 starts & ends on different dates */
    if (start1->mjd < end1->mjd)
    {
        if (((start2->mjd == start1->mjd) && (start2->mutc > start1->mutc)) ||
            ((start2->mjd > start1->mjd)  && (start2->mjd < end1->mjd))   ||
            ((start2->mjd == end1->mjd)   && (start2->mutc < end1->mutc)))
        {
            conflict = XTRUE;
        }
    }
    /*  check if program 1 starts & ends on the same day, & if the end time */
    /*  is later than the start time */
    else if ((start1->mjd == end1->mjd) && (start1->mutc < end1->mutc))
    {
        if ((start2->mjd == start1->mjd) && (start2->mutc > start1->mutc) &&
            (start2->mutc < end1->mutc))
        {
            conflict = XTRUE;
        }
    }
    else /*  end date is earlier than start date!?! */
    {
        xstatus = XSTATUS_ERROR;
    }
    
    if (xstatus == XSTATUS_OK)
    {
        /*  check if program 1 starts during program 2 */
        
        /*  check if  program 2 starts & ends on different dates */
        if (start2->mjd < end2->mjd)
        {
            if (((start1->mjd == start2->mjd) && (start1->mutc > start2->mutc)) ||
                ((start1->mjd > start2->mjd)  && (start1->mjd < end2->mjd))   ||
                ((start1->mjd == end2->mjd)   && (start1->mutc < end2->mutc)))
            {
                conflict = XTRUE;
            }
        }
        /*  check if program 2 starts & ends on the same day, & if the end time */
        /*  is later than the start time */
        else if ((start2->mjd == end2->mjd) && (start2->mutc < end2->mutc))
        {
            if ((start1->mjd == start2->mjd) && (start1->mutc > start2->mutc) &&
                (start1->mutc < end2->mutc))
            {
                conflict = XTRUE;
            }
        }
        else /*  end date/time is earlier than start date/time */
        {
            xstatus = XSTATUS_ERROR;
        }
    }
    return conflict;
}

static void InitialiseConflictParams(void)
{
    f_conflict_params.is_free=XTRUE;
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
    f_conflict_params.conflict_params.prog_handle = PRCM_TEMP_PROG_HNDL;
#else
	f_conflict_params.conflict_params.prog_handle = XPROGHANDLE_ILLEGAL;
#endif
    f_conflict_params.conflict_params.conflict_strategy = E_XRCM_STRATEGY_VAL_UNDEF;
    f_conflict_params.conflict_params.conflict_type = E_XRCM_TYPE_UNDEF;
}

static void InitialiseConflictInfo(void)
{
    
    f_conflict_info.conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    f_conflict_info.session_handle = XRCM_SESSION_HANDLE_ILLEGAL;
    f_conflict_info.query_handle = XRCM_QUERY_HANDLE_ILLEGAL;
    f_conflict_info.conflict_initiator = XPROGHANDLE_ILLEGAL;
    f_conflict_info.conflict_strategy = E_XRCM_STRATEGY_VAL_UNDEF;
    f_conflict_info.conflict_type = E_XRCM_TYPE_UNDEF;
    f_conflict_info.cancelled_conf_events.is_valid_event_list = XFALSE;
}

static void InitialiseCancelledConflictEventsList(void)
{
    USHORT arr_index;
    for(arr_index=0; arr_index<XRCM_MAX_CONFLICT_PARAMS;arr_index++)
    {
        f_conflict_info.cancelled_conf_events.prog_handle[arr_index] = XPROGHANDLE_ILLEGAL;
    }
    f_conflict_info.cancelled_conf_events.list_size = 0;
    f_conflict_info.cancelled_conf_events.is_valid_event_list = XTRUE;
}

static void GenerateValidConflictHandle(XRCM_CONFLICT_HANDLE *p_conflict_handle,XPROGHANDLE     initiating_program_handle)
{
    *p_conflict_handle = PRCM_VALID_CONFLICT_HANDLE;
    f_conflict_info.conflict_initiator = initiating_program_handle;
    f_conflict_info.conflict_handle = *p_conflict_handle;
    f_conflict_info.conflict_strategy = f_conflict_params.conflict_params.conflict_strategy;
    f_conflict_info.conflict_type= f_conflict_params.conflict_params.conflict_type;
	
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
    f_conflict_info.start_time = f_conflict_params.conflict_params.start_time;
    f_conflict_info.duration = f_conflict_params.conflict_params.duration;
	memcpy((void*)&(f_conflict_info.initiator_locator),(void*)&(f_conflict_params.conflict_params.initiator_locator),sizeof(XLOCATOR));
#endif

}

/* Get the start and end times of a program with the given program handle from the catalog */
static XSTATUS 
    GetEventTime(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle, _out_ NDS_TIME *program_start_time, _out_ NDS_TIME *program_end_time)
{
    XSTATUS     status		=	XSTATUS_ERROR;
	XSTATUS     lock_status		=	XSTATUS_ERROR;	
    XULONG		start_time	=	0;
    XULONG		duration	=	0;

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
	status = PCATALOG_Lock(f_general_cat_handle);
		
	if(status == XSTATUS_OK)
	{
	    /* Get start time */
		if(program_handle == PRCM_TEMP_PROG_HNDL)
		{
			start_time = f_conflict_params.conflict_params.start_time;
		}
		else
#endif			
		{
			status = PSCLITE_GetPropNumber(catalog_handle,program_handle,E_XCATALOG_PROP_START_TIME,&start_time);
		}
	    if(status == XSTATUS_OK)
	    {
	        APIAnsiTimeTypeToNdsTime(&start_time, program_start_time);
	        /* Get program duration */
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING			
			if(program_handle == PRCM_TEMP_PROG_HNDL)
			{
				duration = f_conflict_params.conflict_params.duration;
			}
			else
#endif				
			{
				status = PSCLITE_GetPropNumber(catalog_handle,program_handle,E_XCATALOG_PROP_DURATION,&duration);
			}

	        if(status == XSTATUS_OK)
	        {
	            duration = duration/1000;
	            program_end_time->mjd = program_start_time->mjd;
	            program_end_time->mutc = program_start_time->mutc;
	            APIAddSecondsToNdsTime(program_end_time,duration);
	        }
	    }

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
		lock_status = PCATALOG_Unlock(f_general_cat_handle);
		if(status == XSTATUS_OK)
		{
			status = lock_status;	
		}
	}
#endif

	return status;
}

/* Check if any booking conflict exists for the given conflict initiating program handle*/
static XSTATUS CheckConflict(_in_ XPROGHANDLE program_handle, _in_ XRCM_STRATEGY_VAL conflict_strategy, _out_ XBOOL *p_is_exists)
{
    XSTATUS         status						= XSTATUS_ERROR;	
	XSTATUS     	lock_status					= XSTATUS_ERROR;	
    XULONG			num_catalog_entries			= 0;
    NDS_TIME        conflict_start_time			= {0};
    NDS_TIME        conflict_end_time			= {0};
    NDS_TIME        program_start_time			= {0};
    NDS_TIME        program_end_time			= {0};
    XPROGHANDLE     comparing_program_handle    = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE     prev_program_handle			= XPROGHANDLE_ILLEGAL;

    PSC_ENTRY_DBG(("CheckConflict"));

    if((f_general_cat_handle == XCATHANDLE_ILLEGAL)||(f_booked_cat_handle == XCATHANDLE_ILLEGAL))
    {		
        f_general_cat_handle = PSCLITE_GetCatalogHandle(CATALOG_GENERAL_ID);
        f_booked_cat_handle = PSCLITE_GetCatalogHandle(CATALOG_BOOKED_ID);
    }

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
	status = PCATALOG_Lock(f_general_cat_handle);
		
	if(status == XSTATUS_OK)
	{
#endif
	    /* Get start time and duration of initiating program handler */
	    status = GetEventTime(f_general_cat_handle, program_handle, &conflict_start_time, &conflict_end_time);

	    if(status == XSTATUS_OK)
	    {
	        status = PCATALOG_GetNumItems(f_booked_cat_handle, &num_catalog_entries);
	        PSC_DEBUG_DBG(("CheckConflict: Number of Booked Catalog entries = %d",num_catalog_entries));

	        /* Iterate through all items present in BOOKED CATALOG and look for conflicts*/ 
	        status |= PCATALOG_FindFirstType(f_booked_cat_handle,E_XSORT_TIME, &comparing_program_handle);

	        /* Iterate through the booking catalog and look for conflicting records*/
	        while((status == XSTATUS_OK) && (comparing_program_handle != XPROGHANDLE_ILLEGAL))
	        {
	            /* Check if it is nvram_slot is not same as that of the event for which conflict is being checked (initiator) */
	            if(program_handle != comparing_program_handle)
	            {
	                /* Get start time and duration of comparing program */
	                status = GetEventTime(f_booked_cat_handle, comparing_program_handle, &program_start_time, &program_end_time);

	                if(status == XSTATUS_OK && conflict_strategy == E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS)
	                {
	                    /*check for start time conflicts */
	                    *p_is_exists = CheckForStartTimesConflict(&program_start_time, &conflict_start_time);
	                }
	                else if(status == XSTATUS_OK && conflict_strategy == E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS)
	                {
	                    /*check for overlap conflicts*/
	                    *p_is_exists = CheckForTimesOverlap(&program_start_time,&program_end_time,&conflict_start_time,&conflict_end_time);
	                }
	                else
	                {
	                    status = XSTATUS_OK;
	                }

	                if(*p_is_exists == XTRUE)
	                {
	                    /* conflict exists, break from while */
	                    break;
	                }
	            }
	            /*Get Program handle of the next event in Catalog */				
	            prev_program_handle = comparing_program_handle;
	            status = PCATALOG_FindNextType(f_booked_cat_handle,E_XSORT_TIME, prev_program_handle, &comparing_program_handle);              
	        }
	        if((status != XSTATUS_OK) || (comparing_program_handle == XPROGHANDLE_ILLEGAL))
	        {
	            /* We have reached end of filtered catalog, without finding any conflicting program. Break from While*/
	            *p_is_exists = XFALSE;
	            status = XSTATUS_OK;
	            PSC_DEBUG_DBG(("CheckConflict: Conflict resolved. Unable to find conflicting records"));
	        }
	    }
	    else
	    {
	        /* Unable to find the conflict initiating program in the catalog. Conflict no longer exists */
	        *p_is_exists = XFALSE;
	        status = XSTATUS_OK;
	    }
		
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
		lock_status = PCATALOG_Unlock(f_general_cat_handle);
		if(status == XSTATUS_OK)
		{
			status = lock_status;	
		}
	}
#endif
    PSC_DEBUG_DBG(("CheckConflict : p_is_exists = %d",*p_is_exists));
    PSC_EXIT_DBG(("CheckConflict : status = %d",status));

    return status;
}


