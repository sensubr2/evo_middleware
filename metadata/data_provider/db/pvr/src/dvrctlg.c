/******************************************************************************
*           Copyright (c) 2006       : CISCO
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  pvr zapper handling
*  Task/Module Name    :  Utility Module for NVRAM/XCATALOG access
*  File Name           :  dvrctlg.c
*  Author              :
*  Originated          :
*
*  Description         :  Interface to provide Utitlity for NVRAM or  XCATALOG
*                         Read/Write access
*                      :
*
*******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* API includes */
#include "sqlite3.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

/* Nvram */
/*lint -e322 -e7 */
#include "memcfg.h"
/*lint +e322 +e7 */

/* Internal Includes */
#include "dp_db_planner.h"
#include "dp_internal.h"
#include "dp_api.h"
#include "pvr_internal.h"

#include "pvr_log.h"
#include "pvr_db.h"
#include "pvrqueryutil.h"
#include "pvrquery.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "pvrxctlg.h"
#include "pvrnvctlg.h"
#include "dvrctlg_common.h"
#include "dvrctlg.h"

/***************************************/
/* external function definitions-start */
/***************************************/
void DVRLite_Init(void)
{
    PVR_DECLARE_FUNCTION("DVRLite_Init");
    PVR_LOG_FN_ENTRY();
    /*
     * No additional initialization required except PVR XCATALOG init
     */
    PVRXCTLG_Init();
    PVR_LOG_INFO1(("DVRLite_Init: Successful "));
    PVR_LOG_FN_EXIT (DP_API_STATUS_OK);
}

void DVRLite_SyncPlannerDBWithNVRAM(void *pl)
{
    PVR_DECLARE_FUNCTION("DVRLite_Init");
    PVR_LOG_FN_ENTRY();

    PVRNVCTLG_SyncPlannerDBWithNVRAM(pl);

    PVR_LOG_INFO1(("DVRLite_Init: Successful "));
    PVR_LOG_FN_EXIT (DP_API_STATUS_OK);
}


SYSTEM_STATUS DVRLite_AddEventToCatalog(
                                        _in_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ ULONG num_of_program_ids,
                                        _in_ ULONG *program_id,
                                        _in_ ULONG sources)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_AddEventToCatalog");
    PVR_LOG_FN_ENTRY();

    if (sources & CATALOG_SOURCE_NVRAM)
    {
        sstatus = PVRNVCTLG_AddEventToCatalog(update_content,num_of_program_ids,program_id, sources);
    }

    if ((sources & CATALOG_SOURCE_CATALOG) &&
        (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode()))
    {
        sstatus |= PVRXCTLG_AddEventToCatalog(update_content,num_of_program_ids,program_id, sources);
    }

    PVR_LOG_INFO1(("DVRLite_AddEventToCatalog: Exit sstatus[%d]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS DVRLite_AddRBEventToCatalog(
                                        _in_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ ULONG num_of_program_ids,
                                        _in_ ULONG *program_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_AddEventToCatalog");
    PVR_LOG_FN_ENTRY();

    if (DBP_GetCurrentSystemMode() == DVR_SYSTEM_MODE_PVR)
    {
        sstatus = PVRXCTLG_AddRBEventToCatalog(update_content,num_of_program_ids,program_id);
    }

    PVR_LOG_INFO1(("DVRLite_AddEventToCatalog: Exit sstatus[%d]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

/* PVR_WRAP_CTLG_DeleteItem intention is to delete only from xcatalog and other
    layers are not needed to take any action.
   This function will be only called for xcatalog item deletion */
SYSTEM_STATUS DVRLite_DeleteItemFromCatalog(_in_ ULONG prog_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    if (DBP_GetCurrentSystemMode() == DVR_SYSTEM_MODE_PVR)
    {
        sstatus = PVRXCTLG_DeleteItemFromCatalog(prog_id);
    }

    return sstatus;
}

SYSTEM_STATUS DVRLite_DeleteEventFromCatalog(
                                            _in_ DP_DELETE_CONTENT_REQ_PARAM *dp_db_del_req_param,
                                            _in_ ULONG sources)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_DeleteEventFromCatalog");
    PVR_LOG_FN_ENTRY();

    if (CATALOG_SOURCE_NVRAM & sources)
    {
        sstatus = PVRNVCTLG_DeleteEventFromCatalog(dp_db_del_req_param, sources);
    }

    if((CATALOG_SOURCE_CATALOG & sources)
        && (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode()))
    {
        sstatus |= PVRXCTLG_DeleteEventFromCatalog(dp_db_del_req_param, sources);
    }

    PVR_LOG_INFO1(("DVRLite_DeleteEventFromCatalog: Exit sstatus[%d]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS DVRLite_HandlePropertyUpdate(_in_ DBP_DB_TYPE db_type,
                                           _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                           _in_ DBP_CONTENT_ELEMENT *update_content_element)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_HandlePropertyUpdate");
    PVR_LOG_FN_ENTRY();

    /* Take the remainder decision inside this APIs */
    sstatus = PVRNVCTLG_HandlePropertyUpdate(db_type, filter_content_element,update_content_element);

    if(DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
    {
        sstatus |= PVRXCTLG_HandleXTVPropertyUpdate(db_type, filter_content_element,update_content_element);
    }

    PVR_LOG_INFO1(("DVRLite_HandlePropertyUpdate: Exit sstatus[%d]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS DVRLite_StartChangeProcess(
                                        _in_ ULONG prog_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_StartChangeProcess");
    PVR_LOG_FN_ENTRY();

    /* start change process in nvram */
    sstatus = PVRNVCTLG_StartChangeProcess(prog_id);
    PVR_LOG_INFO1(("DVRLite_StartChangeProcess: nvcatalog finish sstatus[%d]",sstatus));
    if(DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
    {
        /* If the system is in pvr mode, call start process to commit in xcatalog */
        sstatus |= PVRXCTLG_StartChangeProcess(prog_id);
        PVR_LOG_INFO1(("DVRLite_StartChangeProcess: xcatalog finish sstatus[%d]",sstatus));
    }

    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}


SYSTEM_STATUS DVRLite_FinishChangeProcess(
                                        _in_ ULONG prog_id,
                                        _in_ BOOLEAN commit)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_FinishChangeProcess");
    PVR_LOG_FN_ENTRY();

    sstatus = PVRNVCTLG_HandleStrategyChange(prog_id);

    if (DP_API_STATUS_OK == sstatus)
    {
        PVR_LOG_INFO1(("DVRLite_FinishChangeProcess: DVRLite_UpdateEventToCatalog sstatus[0X%x]",sstatus));
        /* Commit the entry in nvram */
        sstatus = PVRNVCTLG_FinishChangeProcess(prog_id, commit);
        PVR_LOG_INFO1(("DVRLite_FinishChangeProcess: nvcatalog finish sstatus[%d]",sstatus));
        if(DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
        {
            /* If the system is in pvr mode, call finish process to commit in xcatalog */
            sstatus |= PVRXCTLG_FinishChangeProcess(prog_id, commit);
            PVR_LOG_INFO1(("DVRLite_FinishChangeProcess: xcatalog finish sstatus[%d]",sstatus));
        }
    }
    else
    {
        PVR_LOG_ERROR(("DVRLite_FinishChangeProcess failed with prog_id[%lu] sstatus: 0x%x", prog_id, sstatus));
    }

    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS DVRLite_GetContent(
                                _in_ ULONG program_id,
                                _in_out_ DBP_CONTENT_RESULT_PROPERTY *property)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    DVR_SYSTEM_MODE system_mode = DBP_GetCurrentSystemMode();

    PVR_DECLARE_FUNCTION("DVRLite_GetContent");
    PVR_LOG_FN_ENTRY();

    if(system_mode == DVR_SYSTEM_MODE_LIVE)
    {
        sstatus = PVRNVCTLG_GetContent(program_id,property);
    }
    else if(system_mode == DVR_SYSTEM_MODE_PVR)
    {
        sstatus = PVRXCTLG_GetXTVProperty(program_id,property);
    }

    PVR_LOG_INFO1(("DVRLite_GetContent: Exit sstatus[%d]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

/*
 * - Only for remainders
 * API to retreive content information by current system mode ie., zapper/dvrlite
 * Reminder reboot case few information will be maintained in NVRAM remaining need
 * to be fetched from stream ie.,Service Name, Genre...
 * For rec/pdl all data will be fetched from Storage
 */
SYSTEM_STATUS DVRLite_GetContentByProp(
                                       _in_ DBP_CONTENT_REQUEST *content_request,
                                       _out_ DBP_CONTENT_RESULT *content_result)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DVRLite_GetContentByProp");
    PVR_LOG_FN_ENTRY();

    /*
        For zapper or lite boxes, there are chances of having
        reminders persisted only in nvram, which means on reboot
        db is populated from nvram and will not have all
        SI data necessary as if in PVR boxes. Hence for reminders
        alone, get properties should be queried also from
        stream not only from db.
    */
    sstatus = PVRNVCTLG_GetContentByProp(
                                        content_request,
                                        content_result);

    /* PVR no case as of now */

    PVR_LOG_INFO1(("DVRLite_GetContentByProp: Exit sstatus[%d] f_dvr_system_mode[%d]",
        sstatus, DBP_GetCurrentSystemMode()));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS DVRLite_GetContentResult(_in_ ULONG prog_id,
                                        _in_out_ DBP_CONTENT_ELEMENT * result)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DVRLite_GetContentResult");
    PVR_LOG_FN_ENTRY();

    sstatus = PVRNVCTLG_GetContentResult(prog_id, result);

    PVR_LOG_FN_EXIT (sstatus);
    return sstatus;
}

SYSTEM_STATUS DVRLite_AddIPEventToCatalog(
                                        _in_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ ULONG program_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    PVR_DECLARE_FUNCTION("DVRLite_AddIPEventToCatalog");
    PVR_LOG_FN_ENTRY();

    if(DBP_GetCurrentSystemMode() == DVR_SYSTEM_MODE_PVR)
    {
        sstatus = PVRXCTLG_AddIPEventToCatalog(update_content,program_id);
    }

    PVR_LOG_INFO1(("DVRLite_AddIPEventToCatalog: Exit sstatus[%d]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

#ifdef ENABLE_SYNC_AND_GO
SYSTEM_STATUS DVRLite_AddTranscodeToCatalog(
                                        _in_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ ULONG src_prog_id,
                                        _in_out_ ULONG *trans_prog_id)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    PVR_DECLARE_FUNCTION("DVRLite_AddTranscodeToCatalog");
    PVR_LOG_FN_ENTRY();

    if(DBP_GetCurrentSystemMode() == DVR_SYSTEM_MODE_PVR)
    {
        sstatus = PVRXCTLG_AddTranscodeToCatalog(update_content,src_prog_id,trans_prog_id);
    }

    PVR_LOG_INFO1(("DVRLite_AddTranscodeToCatalog: Exit sstatus[%d]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}
#endif

SYSTEM_STATUS DVRLite_Lock(void)
{
    DVR_SYSTEM_MODE system_mode = DBP_GetCurrentSystemMode();
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_Lock");
    PVR_LOG_FN_ENTRY();

    if(DVR_SYSTEM_MODE_PVR == system_mode)
    {
        sstatus = PVRXCTLG_Lock();
    }
    else if(DVR_SYSTEM_MODE_LIVE == system_mode)
    {
        sstatus = PVRNVCTLG_Lock();
    }

    PVR_LOG_INFO1(("DVRLite_Lock: Exit sstatus[0x%X]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

SYSTEM_STATUS DVRLite_Unlock(void)
{
    DVR_SYSTEM_MODE system_mode = DBP_GetCurrentSystemMode();
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("DVRLite_Unlock");
    PVR_LOG_FN_ENTRY();

    if(DVR_SYSTEM_MODE_PVR == system_mode)
    {
        sstatus = PVRXCTLG_Unlock();
    }
    else if(DVR_SYSTEM_MODE_LIVE == system_mode)
    {
        sstatus = PVRNVCTLG_Unlock();
    }

    PVR_LOG_INFO1(("DVRLite_Unlock: Exit sstatus[0x%X]",sstatus));
    PVR_LOG_FN_EXIT (sstatus);

    return sstatus;
}

BOOLEAN DVRLite_IsEventAvailable(_in_ ULONG prog_id)
{
    BOOLEAN is_avail = FALSE;
    DVR_SYSTEM_MODE system_mode = DBP_GetCurrentSystemMode();

    PVR_DECLARE_FUNCTION("DVRLite_GetContent");
    PVR_LOG_FN_ENTRY();

    if(system_mode == DVR_SYSTEM_MODE_LIVE)
    {
        is_avail = PVRNVCTLG_IsEventAvailable(prog_id);
    }
    else if(system_mode == DVR_SYSTEM_MODE_PVR)
    {
        is_avail = PVRXCTLG_IsEventAvailable(prog_id);
    }

    PVR_LOG_INFO1(("DVRLite_GetContent: Exit is_avail[%d]", is_avail));

    return is_avail;
}
