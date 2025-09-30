/****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm_cbs_common.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the definitions of the callbacks registered
*                      with UMS used for BM and CAT interface
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
    /*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607 -e602*/

#include <stdio.h>
#include <string.h>
#include "systemlocator.h"

#include "ucos.h"
#include "upnp_mgr.h"
/* For UMS DM */
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "type.h"
#include "apitype.h"
#ifndef FEATURE_EMD_SUPPORT
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "ums_srs_dm_cbs.h"
#include "ums_srs_dm.h"
#else
#include "ums_srs_dm_cbs_dp.h"
#include "ums_srs_dm_dp.h"
#endif
#include "coretask.h"

#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif

/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607 +e602*/

/*Mutex to protect the booking_id updation by pcdb and engine callbacks.
  This is used to validate the booking made by SRS by comparing the
  booking id from Engine and PCDB notification callbacks*/
extern OS_EVENT *f_pcdb_engine_bookingid_sync_sem;

/* private data for validation of request/reply */
uint32_t g_priv_data = 0; /* private value is always a ADDRESS */

/* storing private data */
void StorePrivateData(void *p_data)
{
    g_priv_data = (uint32_t)p_data;
}

/* clearing private data */
void ClearPrivateData(void)
{
    /* As private data is always a pointer/address zero is a invalid value */
    g_priv_data = (uint32_t)0;
}

/* private data validation */
STATUS ValidatePrivateData(void *p_data)
{
    STATUS status = NOT_OK;

    if((0 != g_priv_data) && (g_priv_data == (uint32_t)p_data))
    {
        status = OK;
    }

    return status;
}
#ifndef ENABLE_EMD_SUPPORT
/*******************************************************************************
 *  Function Name : CreateParambagForDefaultFilter
 *  Description   : Prepares a default filter param bag
 *  Parameters    : [in] *sch_param_bag=> param bag pointer
 *  Changes       : None
 *  Returns       : OK on SUCCESS
 *                  NOT_OK on FAILURE
 ******************************************************************************/
STATUS CreateParambagForDefaultFilter(UMS_SRS_DM_SEARCH_FILTER *search_filter)
{
    STATUS status = OK;
    ULONG memory_req_size = 0u;

    search_filter->num_of_params = 1u; /* single param bag for default filter */
    memory_req_size = search_filter->num_of_params * sizeof(PCDB_PARAMETER_BAG_PARAMETER);
    search_filter->sch_param_bag = (PCDB_PARAMETER_BAG_PARAMETER *)UPNP_MGR_MemoryAllocate(memory_req_size);

    if(search_filter->sch_param_bag != NULL)
    {
        /* A default filter for all Bookings */
        memset(search_filter->sch_param_bag,0x0,memory_req_size);
        search_filter->sch_param_bag->type = PCDB_PARAM_TYPE_PROGRAM_ID;
        search_filter->sch_param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
        search_filter->sch_param_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
        search_filter->sch_param_bag->data.int_value = 0u;
    }
    else
    {
        status = NOT_OK;
        search_filter->sch_param_bag = NULL;
        search_filter->num_of_params = 0u;
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParambagForDefaultFilter","Memory Allocation Failed !!"));
    }

    return status;
}
#endif
/*******************************************************************************
 *  Function Name : UMS_SRS_DM_PostEvent
 *  Description   : Function for posting an event to Engine
 *  Parameters    : [in] payload => payload data to be sent
 *                  [in] payload_size => payload size
 *                  [in] msg_ev => event number
 *  Changes       : None
 *  Returns       : NOT_OK => If the event posting failed
 *                : OK => posting success
 ******************************************************************************/
STATUS UMS_SRS_DM_PostEvent(void *payload,UBYTE payload_size,ULONG msg_ev)
{
    STATUS status = NOT_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    status = OSQEasyPost(payload,payload_size,APP_EV_QUEUE,OSGetTaskID(),APP_TASK,msg_ev);

#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
    if (PPM_API_STATUS_OK !=
        PPM_API_PostExtEvent(msg_ev, payload, (ULONG)payload_size))
    {
        status = ERROR;
    }
#endif

    if(OK != status)
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,
                        "UMR_SRS_PostEvent","ERROR: OSQEasyPost failed !!"));
    }
    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

