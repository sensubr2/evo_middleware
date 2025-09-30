/*
 * Copyright (c) NDS Limited 2011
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
 * File :        cds_thread.c
 */

#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#include "system_common.h"

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_thr_handler.h"

#include "cds_dispatcher_int.h"
#include "cds_thread.h"
#include "cds.h"

#ifdef UMS_PRJ_USE_TRANSFORMS
#include "cds_transforms.h"
#endif /* UMS_PRJ_USE_TRANSFORMS */

/*******************/
/* Local Variables */
/*******************/
static const struct ums_handler f_cds_itc_handler[] =
{
    { UMS_CDS_ITC_EV_UPDATE_ALARM,             UMS_CDSS_DISP_handleUpdateAlarm },
    { UMS_CDS_ITC_EV_UPDATE_EVENT,             UMS_CDSS_DISP_handleUpdateEvent },
    { UMS_CDS_ITC_EV_REG_CONTAINER,            UMS_CDSS_DISP_handleRegCont},
    { UMS_CDS_ITC_EV_UNREG_CONTAINER,          UMS_CDSS_DISP_handleUnregCont},
    { UMS_CDS_ITC_EV_SRS_BROWSEMD,             UMS_CDSS_DISP_handleSrsBrowseMD},
    { UMS_CDS_ITC_EV_CB_BROWSE,                UMS_CDSS_handleBrowseEv },
    { UMS_CDS_ITC_EV_CB_SEARCH,                UMS_CDSS_handleSearchEv },
    { UMS_CDS_ITC_EV_CB_GET_SYS_UP_ID,         UMS_CDSS_handleGetSystemUIDEv },
    { UMS_CDS_ITC_EV_CB_DESTROY_OBJECT,        UMS_CDSS_handleDestroyObjEv },
    { UMS_CDS_ITC_EV_CB_UPDATE_OBJECT,         UMS_CDSS_handleUpdateObjEv},
    { UMS_CDS_ITC_EV_CB_VENDOR_ACTION,         UMS_CDSS_handleVendorAction},
    { UMS_CDS_ITC_EV_CB_DELETE_RES,            UMS_CDSS_handleDeleteResEv},
    { UMS_CDS_ITC_EV_GET_OFFER_DETAILS_RESP,   UMS_CDSS_handleGetOfferDetailsResp},

#ifdef UMS_PRJ_USE_TRANSFORMS
    { UMS_CDS_ITC_EV_CB_TRANSFORM,             UMS_CDSS_handleTransformEv},
    { UMS_CDS_ITC_EV_START_TFM_TASK_RESP,      UMS_CDSS_handleStartTfmTaskResp},
    { UMS_CDS_ITC_EV_CUR_TFM_STATUS_LIST_RESP, UMS_CDSS_handleCurTfmStatusListResp},
    { UMS_CDS_ITC_EV_GET_ALL_AVAIL_TFMS_RESP,  UMS_CDSS_handleGetAllAvailTfmsResp},
    { UMS_CDS_ITC_EV_GET_ALLOWED_TFMS_RESP,    UMS_CDSS_handleGetAllowedTfmsResp},
    { UMS_CDS_ITC_EV_CANCEL_TFM_TASK_RESP,     UMS_CDSS_handleCancelTransformTaskResp},
    { UMS_CDS_ITC_EV_GET_TFM_TASK_RESULT_RESP, UMS_CDSS_handleGetTfmTaskResultResp},
    { UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_EVENT,  UMS_CDSS_TFM_handleTfmStatusUpdateEvent},
    { UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_ALARM,  UMS_CDSS_TFM_handleTfmStatusUpdateAlarm},
    { UMS_CDS_ITC_EV_GET_TFM_TASK_POS_RESP,    UMS_CDSS_handleGetTfmTaskPositionResp},
    { UMS_CDS_ITC_EV_SET_TFM_TASK_POS_RESP,    UMS_CDSS_handleSetTfmTaskPositionResp},

#endif /* UMS_PRJ_USE_TRANSFORMS */

    /* terminate list */
    { UMS_EV_LASTVALUE,                         NULL }
};

static struct service_thread f_cds_thread =
{
    "UMS_CDS_SERVER",
    &f_cds_itc_handler[0]
};

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS UMS_CDSS_THR_Init(void)
{
    SYSTEM_STATUS retval = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (UMS_ServiceThreadInit(&f_cds_thread) != UMS_STATUS_OK)
    {
        UMS_LOG_FATAL(("Failed to create %s thread", f_cds_thread.name));
        retval = UMS_STATUS_FAILED;
    }

    return retval;
}

void UMS_CDSS_THR_Term(void)
{
    (void)UMS_ServiceThreadTerm(&f_cds_thread);
}

SYSTEM_STATUS UMS_CDSS_THR_Post(uint32_t event,
                                const void *payload,
                                size_t payloadsize)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS post_status;

    UMS_DECLARE_FN();

    post_status = UMS_ServiceThreadPost(&f_cds_thread,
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
