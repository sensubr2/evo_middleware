/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        ums_srs_thread.c
 */

#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#include "system_common.h"

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_thr_handler.h"
#include "ums_srs_ssm.h"
#include "ums_srs_book.h"
#include "ums_srs_state.h"
#include "ums_srs_st_vars_priv.h"
#include "ums_srs_conflicts.h"
#include "ums_srs_thread.h"

/*******************/
/* Local Variables */
/*******************/
static const struct ums_handler f_srss_itc_handler[] =
{
    { UMS_SRS_S_ITC_EV_THR_ACTION, UMS_SRSS_SSM_ThreadedAction },
    { UMS_SRS_S_ITC_EV_LAST_CHANGE, UMS_SRSS_SendLastChangeDoc },
    { UMS_SRS_S_ITC_EV_BOOKING_RESPONSE, UMS_SRSS_BookingResponse },
    { UMS_SRS_S_ITC_EV_STATUS_RESPONSE, UMS_SRSS_StatusResponse },
    { UMS_SRS_S_ITC_EV_CATALOGUE_UPDATED, UMS_SRSS_CatalogueUpdateHandler },
    { UMS_SRS_S_ITC_EV_ST_VAR_UPDATED, UMS_SRSS_STVAR_stateVarUpdateHandler },
    { UMS_SRS_S_ITC_EV_UPDATE_ALARM, UMS_SRSS_STVAR_updateAlarmHandler },
    { UMS_SRS_S_ITC_EV_GET_RT_CNF_RESP, UMS_SRSS_GetRtConfRespHandler },
    { UMS_SRS_S_ITC_EV_GET_SESSION_HDL_RESP, UMS_SRSS_GetSessHdlRespHandler},
    { UMS_SRS_S_ITC_EV_HANDLE_CNF_RES_RESP, UMS_SRSS_CnfResRespHandler},
    { UMS_SRS_S_ITC_EV_IGNORE_CONFLICT_RESP, UMS_SRSS_IgnoreCnfRespHandler},
    /* terminate list */
    { UMS_EV_LASTVALUE, NULL }
};

static struct service_thread f_srss_thread =
{
    "UMS_SRS_SERVER",
    &f_srss_itc_handler[0]
};

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_THR_Init(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (UMS_ServiceThreadInit(&f_srss_thread) != UMS_STATUS_OK)
    {
        UMS_LOG_FATAL(("Failed to create %s thread", f_srss_thread.name));
        retval = UMS_STATUS_FAILED;
    }

    return retval;
}

SYSTEM_STATUS UMS_SRSS_THR_Term(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;

    retval = UMS_ServiceThreadTerm(&f_srss_thread);

    return retval;
}

SYSTEM_STATUS UMS_SRSS_THR_Post(uint32_t event,
                                const void *payload,
                                size_t payloadsize)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS post_status;

    UMS_DECLARE_FN();

    post_status = UMS_ServiceThreadPost(&f_srss_thread,
                                        event,
                                        payload,
                                        payloadsize);

    if (!SYSTEM_STATUS_IS_OK(post_status))
    {
        UMS_LOG_WARN(("Failed to post event %u, reason 0x%08x",
                      event,
                      post_status));
        status = UMS_STATUS_FAILED;
    }

    return status;
}
