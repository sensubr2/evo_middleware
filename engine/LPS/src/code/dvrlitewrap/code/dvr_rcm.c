/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dvr_rcm.c
 *  \brief Resource Conflict Module wrapper for DVR Lite Box
 *
 *  This Module defines the DVRLite wrapper RCM interface exposed to appengine
 *
 *  \see dvr_rcm.h
 *
 *  $$Author: pranayj $
 *  $Revision:   1.0  $Date:   Aug 14 2009 16:01:58  $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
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
#include "apimodem.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"


#include "dvrwrapper.h"
#include "dvr_rcm.h"
#include "dvr_ctlg.h"

/* PSCLite headers */
#include "p37_rcm.h"

#include "lps_debug.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
/*ULive00692598 DVR_RCM_MAX_CONFLICTING_ITEMS should be equal to the
    EPGE_NV_NUM_ALLOWED_BOOKINGS */
#define DVR_RCM_MAX_CONFLICTING_ITEMS ( EPGE_NV_NUM_ALLOWED_BOOKINGS )

XPROGRAM_ID f_dvr_rcm_conflict_resolution_list[DVR_RCM_MAX_CONFLICTING_ITEMS] = {XPROGRAM_ID_ILLEGAL};

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/


/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/

/*******************************************************************************
*                        Static Function Prototypes                             *
*******************************************************************************/
static XSTATUS CommitResolutionList(void);

static XSTATUS RemoveJobFromResolutionList(XRCM_JOB_HANDLE job);

static XSTATUS AddJobToResolutionList(XRCM_JOB_HANDLE job);

static void ResetConflictResolutionList(void);


/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/

/*********************************************************************/
/* Function: DVR_RCM_GetConflictHandle                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_GetConflictHandle(_in_ XRCM_CONFLICT_PARAMS_HANDLE  param_bag, _in_ XCLIENT_ID client, _out_ XRCM_CONFLICT_HANDLE *p_conflict_handle  ,_out_ XBOOL *p_exists)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_GetConflictHandle ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_GetConflictHandle(param_bag, client, p_conflict_handle, p_exists);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_GetConflictHandle(param_bag, client, p_conflict_handle, p_exists);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_GetConflictHandle : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_ReleaseConflictHandle                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_ReleaseConflictHandle(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XCLIENT_ID client)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_ReleaseConflictHandle ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_ReleaseConflictHandle(conflict_handle, client);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_ReleaseConflictHandle(conflict_handle, client);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_ReleaseConflictHandle : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_BeginConflictSession                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_BeginConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XCLIENT_ID client, _out_ XRCM_SESSION_HANDLE *p_session )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_BeginConflictSession ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_BeginConflictSession(conflict_handle,  client,  p_session );
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_BeginConflictSession(conflict_handle,  client,  p_session );
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_BeginConflictSession : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_EndConflictSession                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_EndConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XCLIENT_ID client, _in_ XRCM_SESSION_HANDLE session)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_EndConflictSession ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_EndConflictSession(conflict_handle,  client, session);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_EndConflictSession(conflict_handle,  client, session);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_EndConflictSession : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_OpenQuery                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_OpenQuery(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_TYPE    query_type, _in_ XBOOL consider_resolution,_out_ XRCM_QUERY_HANDLE  *p_query_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_OpenQuery ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_OpenQuery(conflict_handle, session_handle, query_type, consider_resolution,p_query_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_OpenQuery(conflict_handle, session_handle, query_type, consider_resolution,p_query_handle);
        ResetConflictResolutionList();
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_OpenQuery : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_OpenQuery                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_OpenQueryWithParams(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_TYPE query_type,
            _in_ XBOOL consider_resolution, _in_ XRCM_QUERY_PARAMETERS *query_params,
                    _out_ XRCM_QUERY_HANDLE *p_query_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_OpenQuery ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_OpenQuery(conflict_handle, session_handle, query_type, consider_resolution,p_query_handle);
    }
    else if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_OpenQueryWithParams(conflict_handle, session_handle, query_type, consider_resolution, query_params, p_query_handle);
        ResetConflictResolutionList();
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_OpenQuery : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_CloseQuery                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_CloseQuery(_in_ XRCM_CONFLICT_HANDLE    conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_HANDLE query_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_CloseQuery ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_CloseQuery(conflict_handle,session_handle, query_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_CloseQuery(conflict_handle,session_handle, query_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_CloseQuery : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_QueryGetNextJobs                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_QueryGetNextJobs(_in_ XRCM_CONFLICT_HANDLE  conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_QUERY_HANDLE query_handle,_out_ XRCM_JOB_SET *p_jobs)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_QueryGetNextJobs ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_QueryGetNextJobs(conflict_handle,session_handle,query_handle,p_jobs);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_QueryGetNextJobs(conflict_handle,session_handle,query_handle,p_jobs);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_QueryGetNextJobs : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_CreateConflictParams                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_CreateConflictParams(_out_ XRCM_CONFLICT_PARAMS_HANDLE *p_param_bag)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_CreateConflictParams ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_CreateConflictParams(p_param_bag);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_CreateConflictParams(p_param_bag);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_CreateConflictParams : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_ReleaseConflictParams                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_ReleaseConflictParams(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_ReleaseConflictParams ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_ReleaseConflictParams(param_bag);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_ReleaseConflictParams(param_bag);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_ReleaseConflictParams : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetProgramId                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetProgramId(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag, _in_ XPROGRAM_ID program_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetProgramId ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetProgramId(param_bag, program_id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetProgramId(param_bag, program_id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetProgramId : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetConflictType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetConflictType(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag,_in_ XRCM_CONFLICT_TYPE conflict_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetConflictType ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetConflictType(param_bag,conflict_type);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetConflictType(param_bag,conflict_type);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetConflictType : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_GetConflictType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_GetConflictType(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _out_ XRCM_CONFLICT_TYPE *p_conflict_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_GetConflictType ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_GetConflictType(conflict_handle, p_conflict_type);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_GetConflictType(conflict_handle, p_conflict_type);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_GetConflictType : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetConflictStrategy                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetConflictStrategy(_in_ XRCM_CONFLICT_PARAMS_HANDLE param_bag, _in_ XRCM_STRATEGY_VAL strategy)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetConflictStrategy ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetConflictStrategy(param_bag, strategy);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetConflictStrategy(param_bag, strategy);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetConflictStrategy : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_GetCatalogItemProgId                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_GetCatalogItemProgId(_in_ XRCM_JOB_HANDLE job_handle, _out_ XPROGRAM_ID *p_prog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_GetCatalogItemProgId ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_GetCatalogItemProgId(job_handle, p_prog_id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_GetCatalogItemProgId(job_handle, p_prog_id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_GetCatalogItemProgId : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_AddJobToResolution                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_AddJobToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,_in_ XRCM_JOB_HANDLE job,_in_ XRCM_CANCEL_PARAMS_HANDLE cancel_params)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_AddJobToResolution ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_AddJobToResolution(conflict_handle,session_handle,job,cancel_params);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_AddJobToResolution(conflict_handle,session_handle,job,cancel_params);

        /*Update f_dvr_rcm_conflict_resolution_list for synchronizing PCATALOG */
        if(xstatus == XSTATUS_OK)
        {
            AddJobToResolutionList(job);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_AddJobToResolution : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_GetRecordJobByProgId                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_GetRecordJobByProgId(_in_ XPROGRAM_ID prog_id, _out_ XRCM_JOB_HANDLE *p_job_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_GetRecordJobByProgId ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_GetRecordJobByProgId(prog_id, p_job_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_GetRecordJobByProgId(prog_id, p_job_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_GetRecordJobByProgId : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_ResetResolution                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_ResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_ResetResolution ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_ResetResolution(conflict_handle, session_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_ResetResolution(conflict_handle, session_handle);
        ResetConflictResolutionList();
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_ResetResolution : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_CommitResolution                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_CommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL only_if_resolved, _out_ XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_CommitResolution ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_CommitResolution(conflict_handle, session_handle, only_if_resolved, is_resolved);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_CommitResolution(conflict_handle, session_handle, only_if_resolved, is_resolved);

        /*Synchronizing PCATALOG */
        if(xstatus == XSTATUS_OK)
        {
            CommitResolutionList();
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_CommitResolution : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/************************************ STUBS ****************************************/

/*********************************************************************/
/* Function: DVR_RCM_GetDiskConflictMode                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_GetDiskConflictMode(XRCM_CONFLICT_HANDLE conflict_handle, XCLIENT_ID client, E_XRCM_DISK_CONF_MODE *p_disk_conf_mode)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_GetDiskConflictMode ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_GetDiskConflictMode(conflict_handle, client, p_disk_conf_mode);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_GetDiskConflictMode(conflict_handle, client, p_disk_conf_mode);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_GetDiskConflictMode : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetLiveSource                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetLiveSource(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XLOCATOR *p_source)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetLiveSource ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetLiveSource(param_bag, p_source);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetLiveSource(param_bag, p_source);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetLiveSource : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetLiveDestination                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetLiveDestination(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XLOCATOR *p_dest)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetLiveDestination ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetLiveDestination(param_bag, p_dest);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetLiveDestination(param_bag, p_dest);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetLiveDestination : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetLiveStrategy                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetLiveStrategy(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XULONG strategy)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetLiveStrategy ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetLiveStrategy(param_bag, strategy);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetLiveStrategy(param_bag, strategy);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetLiveStrategy : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetLivePriority                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetLivePriority(XRCM_CONFLICT_PARAMS_HANDLE param_bag, XULONG priority)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetLivePriority ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetLivePriority(param_bag, priority);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetLivePriority(param_bag, priority);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetLivePriority : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_RegisterResolver                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_RegisterResolver(XCLIENT_ID client,XRCM_RESOLVER_PARAMS_HANDLE  params)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_RegisterResolver ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_RegisterResolver(client,params);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_RegisterResolver(client,params);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_RegisterResolver : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_DeRegisterResolver                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_DeRegisterResolver(XCLIENT_ID client)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," DVR_RCM_DeRegisterResolver ", "Entry"));

    if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_DeRegisterResolver(client);
    }
    else
    {
        xstatus = PRCM_DeRegisterResolver(client);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," DVR_RCM_DeRegisterResolver : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_RemoveJobFromResolution                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_RemoveJobFromResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_JOB_HANDLE job)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_RemoveJobFromResolution ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_RemoveJobFromResolution(conflict_handle,session_handle, job);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_RemoveJobFromResolution(conflict_handle,session_handle, job);

        /*Update f_dvr_rcm_conflict_resolution_list for synchronizing PCATALOG */
        if(xstatus == XSTATUS_OK)
        {
            RemoveJobFromResolutionList(job);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_RemoveJobFromResolution : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_TestResolution                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_TestResolution(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_TestResolution ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_TestResolution(conflict_handle,session_handle,is_resolved);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_TestResolution(conflict_handle,session_handle,is_resolved);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_TestResolution : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_IsResolved                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_IsResolved(XRCM_CONFLICT_HANDLE conflict_handle,XBOOL *p_is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_IsResolved ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_IsResolved(conflict_handle,p_is_resolved);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_IsResolved(conflict_handle,p_is_resolved);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_IsResolved : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/************************************ UNUSED STUBS ****************************************/

/*********************************************************************/
/* Function: DVR_RCM_GetTuneOptions                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_GetTuneOptions(XLOCATOR *p_dest,XRCM_TUNE_OPTIONS       *p_tune_options)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_GetTuneOptions ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_GetTuneOptions(p_dest,p_tune_options);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_GetTuneOptions(p_dest,p_tune_options);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_GetTuneOptions : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetSpecificTuner                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetSpecificTuner(XRCM_CONFLICT_PARAMS_HANDLE    param_bag,int   specific_physical_tuner)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetSpecificTuner ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetSpecificTuner(param_bag,specific_physical_tuner);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetSpecificTuner(param_bag,specific_physical_tuner);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetSpecificTuner : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_SetTargetQuota                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_SetTargetQuota(XRCM_CONFLICT_PARAMS_HANDLE  param_bag,XQUOTA_ID                 quota_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_SetTargetQuota ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_SetTargetQuota(  param_bag,quota_id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_SetTargetQuota(  param_bag,quota_id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_SetTargetQuota : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_QueryGetNextSets                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_QueryGetNextSets(XRCM_CONFLICT_HANDLE conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET *p_jobs,int   *p_num_sets)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_QueryGetNextSets ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_QueryGetNextSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_QueryGetNextSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_QueryGetNextSets : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_QueryGetPrevJobs                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_QueryGetPrevJobs(XRCM_CONFLICT_HANDLE       conflict_handle,XRCM_SESSION_HANDLE         session_handle,XRCM_QUERY_HANDLE            query_handle,XRCM_JOB_SET               *p_jobs)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_QueryGetPrevJobs ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_QueryGetPrevJobs(conflict_handle,session_handle,query_handle,p_jobs);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_QueryGetPrevJobs(conflict_handle,session_handle,query_handle,p_jobs);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_QueryGetPrevJobs : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_QueryGetPrevSets                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_QueryGetPrevSets(XRCM_CONFLICT_HANDLE   conflict_handle,XRCM_SESSION_HANDLE session_handle,XRCM_QUERY_HANDLE query_handle,int max_sets,XRCM_JOB_SET *p_jobs,int *p_num_sets)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_QueryGetPrevSets ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_QueryGetPrevSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_QueryGetPrevSets(conflict_handle,session_handle,query_handle,max_sets,p_jobs,p_num_sets);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_QueryGetPrevSets : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_QueryGetNumSets                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_QueryGetNumSets(XRCM_CONFLICT_HANDLE        conflict_handle,XRCM_SESSION_HANDLE         session_handle,XRCM_QUERY_HANDLE            query_handle,int                            *p_num_sets                                /* \XRPC OUT */ )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_QueryGetNumSets ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_QueryGetNumSets(conflict_handle,session_handle,  query_handle,p_num_sets);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_QueryGetNumSets(conflict_handle,session_handle,  query_handle,p_num_sets);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_QueryGetNumSets : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_QueryGetNumJobs                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_QueryGetNumJobs(XRCM_CONFLICT_HANDLE        conflict_handle,XRCM_SESSION_HANDLE         session_handle,XRCM_QUERY_HANDLE            query_handle,int                            set_index,int                           *p_num_jobs                                  /* \XRPC OUT */ )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_QueryGetNumJobs ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_QueryGetNumJobs(conflict_handle,session_handle,query_handle,set_index,p_num_jobs);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_QueryGetNumJobs(conflict_handle,session_handle,query_handle,set_index,p_num_jobs);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_QueryGetNumJobs : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_RCM_ResolutionIsJobCancelled                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_RCM_ResolutionIsJobCancelled(XRCM_CONFLICT_HANDLE       conflict_handle,XRCM_SESSION_HANDLE         session_handle,XRCM_JOB_HANDLE              job,XBOOL                       *p_is_cancelled                                /* \XRPC OUT */ )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_ResolutionIsJobCancelled ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_ResolutionIsJobCancelled(conflict_handle,session_handle,job,p_is_cancelled);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_ResolutionIsJobCancelled(conflict_handle,session_handle,job,p_is_cancelled);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_ResolutionIsJobCancelled : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

XSTATUS DVR_RCM_GetJobPropValue(_in_ XRCM_JOB_HANDLE  job_handle,
                             _in_ XRCM_JOB_PROP prop, _in_out_ XDATA *xdata)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_RCM_GetJobPropValue ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PRCM_GetJobPropValue(job_handle, prop, xdata);
    }
    else if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XRCM_GetJobPropValue(job_handle, prop, xdata);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_RCM_GetJobPropValue : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/**********************************************************************************/
/*                              Static Functions                                        */
/**********************************************************************************/

static void ResetConflictResolutionList(void)
{
    XUSHORT list_index = 0;
    while(list_index < DVR_RCM_MAX_CONFLICTING_ITEMS)
    {
        f_dvr_rcm_conflict_resolution_list[list_index] = XPROGRAM_ID_ILLEGAL;
        list_index++;
    }
}

static XSTATUS AddJobToResolutionList(XRCM_JOB_HANDLE job)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT list_index = 0;
    XPROGRAM_ID xtv_prog_id = XPROGRAM_ID_ILLEGAL;

    while(list_index < DVR_RCM_MAX_CONFLICTING_ITEMS)
    {
        if(f_dvr_rcm_conflict_resolution_list[list_index] == XPROGRAM_ID_ILLEGAL)
        {
            xstatus = XRCM_GetCatalogItemProgId(job, &xtv_prog_id);
            f_dvr_rcm_conflict_resolution_list[list_index] = xtv_prog_id;
            break;
        }
        list_index++;
    }

    return xstatus;
}

static XSTATUS RemoveJobFromResolutionList(XRCM_JOB_HANDLE job)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE list_index = 0;
    XPROGRAM_ID xtv_prog_id = XPROGRAM_ID_ILLEGAL;

    xstatus = XRCM_GetCatalogItemProgId(job, &xtv_prog_id);
    while(f_dvr_rcm_conflict_resolution_list[list_index] != xtv_prog_id)
    {
        list_index++;
    }
    f_dvr_rcm_conflict_resolution_list[list_index] = XPROGRAM_ID_ILLEGAL;

    return xstatus;
}

static XSTATUS CommitResolutionList(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT list_index = 0;

    while(list_index < DVR_RCM_MAX_CONFLICTING_ITEMS)
    {
        if(f_dvr_rcm_conflict_resolution_list[list_index] != XPROGRAM_ID_ILLEGAL)
        {
            xstatus = DVRWRAP_DeleteJobFromPCatalog(f_dvr_rcm_conflict_resolution_list[list_index]);
            if(xstatus == XSTATUS_OK)
            {
                f_dvr_rcm_conflict_resolution_list[list_index] = XPROGRAM_ID_ILLEGAL;
            }
        }
        list_index++;
    }

    return xstatus;
}

