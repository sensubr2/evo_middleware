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
 * File :        ums_srs_if.c
 * Description : This file contains the UMS SRS interfaces exposed to the UMS client
 *               to perform all the SRS related operations.
 *
 */

#include "string.h"

#include "system_common.h"
#include "systemlocator.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_diag.h"
#include "ums_mem.h"
#include "ums_upnp_err.h"
#include "ums_srss.h"
#include "ums_srs_st_vars.h"
#include "ums_cds_srs.h"
#include "ums_srs.h"
#include "systemutil_xml.h"

/*****************/
/* Local defines */
/*****************/

/* prefix for vendor (proprietary) actions and state variables */
#define VENDOR_PREFIX "X_NDS_"
#define VENDOR_PREFIX_LEN 6u

/*******************/
/* Local variables */
/*******************/

/** true when SRS has been initialised by UMS client */
static bool f_srs_init = false;

/** true when SRS service has been started by UMS client */
static bool f_srs_started = false;


/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_SRS_Init(void)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_FAILED;
    UMS_LOG_FN_ENTRY();

    if (f_srs_init == false)
    {
        if (UMS_SRSS_Init() == UMS_STATUS_OK)
        {
            f_srs_init = true;
            ret_status = UMS_SRS_STATUS_OK;
        }
    }
    else
    {
        /* already initialised */
        ret_status = UMS_SRS_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_Term(void)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_FAILED;
    UMS_LOG_FN_ENTRY();

    if (f_srs_init == true)
    {
        (void)UMS_SRSS_SetCDSProps(UMS_CDS_INVALID_CONTAINER_ID,
                                   UMS_CDS_INVALID_CONTAINER_ID,
                                   UMS_CDS_INVALID_CONTAINER_ID,
                                   UMS_CDS_INVALID_CONTAINER_ID);

        if (UMS_SRSS_Term() == UMS_STATUS_OK)
        {
            ret_status = UMS_SRS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("UMS_SRSS_Term failed"));
        }
        f_srs_init = false;
    }
    else
    {
        /* already terminated */
        ret_status = UMS_SRS_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_ConfigureCDS(uint32_t epg_container_id,
                                   uint32_t services_container_id,
                                   uint32_t bookings_container_id,
                                   uint32_t review_buffer_container_id)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_OK;
    const UMS_String cont_prefix;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("epg_container_id = %u services_container_id = %u"
                     "bookings_container_id = %u review_buffer_container_id = %u",
                     epg_container_id, services_container_id,
                     bookings_container_id, review_buffer_container_id));

    if (epg_container_id != UMS_CDS_INVALID_CONTAINER_ID)
    {
        cont_prefix = UMS_CDSS_GetContPrefix(epg_container_id);

        if (cont_prefix == NULL)
        {
            UMS_LOG_ERROR(("Invalid epg_container_id %u", epg_container_id));
            ret_status = UMS_SRS_STATUS_FAILED;
        }
    }
    else
    {
        cont_prefix = NULL;
    }

    if (ret_status == UMS_SRS_STATUS_OK)
    {
        UMS_SRSS_SetEpgCDSPrefix(cont_prefix);

        if (services_container_id != UMS_CDS_INVALID_CONTAINER_ID)
        {
            cont_prefix = UMS_CDSS_GetContPrefix(services_container_id);

            if (cont_prefix == NULL)
            {
                UMS_LOG_ERROR(("Invalid services_container_id %u", services_container_id));
                ret_status = UMS_SRS_STATUS_FAILED;
            }
        }
        else
        {
            cont_prefix = NULL;
        }
    }

    if (ret_status == UMS_SRS_STATUS_OK)
    {
        UMS_SRSS_SetServicesCDSPrefix(cont_prefix);

        if (bookings_container_id != UMS_CDS_INVALID_CONTAINER_ID)
        {
            cont_prefix = UMS_CDSS_GetContPrefix(bookings_container_id);

            if (cont_prefix == NULL)
            {
                UMS_LOG_ERROR(("Invalid bookings_container_id %u", bookings_container_id));
                ret_status = UMS_SRS_STATUS_FAILED;
            }
        }
        else
        {
            cont_prefix = NULL;
        }
    }

    if (ret_status == UMS_SRS_STATUS_OK)
    {
        UMS_SRSS_SetBookingsCDSPrefix(cont_prefix);

        if (review_buffer_container_id != UMS_CDS_INVALID_CONTAINER_ID)
        {
            cont_prefix = UMS_CDSS_GetContPrefix(review_buffer_container_id);

            if (cont_prefix == NULL)
            {
                UMS_LOG_ERROR(("Invalid review_buffer_container_id %u",
                               review_buffer_container_id));
                ret_status = UMS_SRS_STATUS_FAILED;
            }
        }
        else
        {
            cont_prefix = NULL;
        }
    }

    if (ret_status == UMS_SRS_STATUS_OK)
    {
        UMS_SRSS_SetReviewBuffCDSPrefix(cont_prefix);

        if (UMS_SRSS_SetCDSProps(epg_container_id,
                                 services_container_id,
                                 bookings_container_id,
                                 review_buffer_container_id) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to set CDS properties"));
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_SetUpnpErrorText(uint32_t upnp_error_code,
                                       const UMS_String upnp_error_text)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u upnp_error_text=%s", upnp_error_code,
                     upnp_error_text));

    if (upnp_error_text == NULL)
    {
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("Invalid parameter"));
    }
    else
    {
        if (UMS_ERR_SetSRSErrTxt((int32_t)upnp_error_code,
                                 (const char *)upnp_error_text) == UMS_STATUS_OK)
        {
            ret_status = UMS_SRS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_GetRecordTaskID(uint32_t booking_id,
                                      char *srs_obj_id_buff,
                                      uint32_t srs_obj_id_buff_len)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();

    if (srs_obj_id_buff == NULL)
    {
        UMS_LOG_ERROR(("srs_obj_id_buff is NULL"));
    }
    else
    {
        if (UMS_SRSS_GetRecordTaskID(booking_id,
                                     srs_obj_id_buff,
                                     srs_obj_id_buff_len)
                                     == UMS_STATUS_INVALID_PARAMETER)
        {
            UMS_LOG_ERROR(("srs_obj_id_buff_len is invalid"));
        }
        else
        {
            ret_status = UMS_SRS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_GetRecordScheduleID(uint32_t record_id,
                                          bool is_signup_id,
                                          char *srs_obj_id_buff,
                                          uint32_t srs_obj_id_buff_len)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();

    if (srs_obj_id_buff == NULL)
    {
        UMS_LOG_ERROR(("srs_obj_id_buff is NULL"));
    }
    else
    {
        if (UMS_SRSS_GetRecordScheduleID(record_id,
                                         is_signup_id,
                                         srs_obj_id_buff,
                                         srs_obj_id_buff_len)
                                         == UMS_STATUS_INVALID_PARAMETER)
        {
            UMS_LOG_ERROR(("srs_obj_id_buff_len is invalid"));
        }
        else
        {
            ret_status = UMS_SRS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_ParseRecordScheduleID(const UMS_String rec_sched_id,
                                            uint32_t *record_id,
                                            bool *is_signup_id)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();

    if ((NULL == rec_sched_id) || (NULL == record_id) || (is_signup_id == NULL))
    {
        UMS_LOG_ERROR(("One of the Input is NULL"));
    }
    else
    {
        struct rec_sch_id sch_id;

        ret_status = UMS_SRSS_ParseRecordScheduleID(rec_sched_id,
                                                    &sch_id);
        if (SYSTEM_STATUS_IS_OK(ret_status))
        {
            *record_id = sch_id.id;
            *is_signup_id = sch_id.signup;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_ParseRecordTaskID(const UMS_String rec_task_id,
                                        uint32_t *booking_id)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();

    if ((NULL == rec_task_id) || (NULL == booking_id))
    {
        UMS_LOG_ERROR(("One of the Input is NULL"));
    }
    else
    {
        ret_status = UMS_SRSS_ParseRecordTaskID(rec_task_id, booking_id);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_StartService(void)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_OK;
    UMS_LOG_FN_ENTRY();

    if (f_srs_started == false)
    {
        if (UMS_SRSS_Start() == UMS_STATUS_OK)
        {
            f_srs_started = true;
        }
        else
        {
            UMS_LOG_ERROR(("UMS_SRSS_Start failed"));
            ret_status = UMS_SRS_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_StopService(void)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_OK;
    UMS_LOG_FN_ENTRY();

    if (f_srs_started == true)
    {
        if (UMS_SRSS_Stop() != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_SRSS_Stop failed"));
            ret_status = UMS_SRS_STATUS_FAILED;
        }
        f_srs_started = false;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_RegisterVendorAction(const char *action_name,
                                           void *priv,
                                           UMS_SRS_VendorAction action_cb)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("action_name=%s priv=%p action_cb=%p",
                     action_name, priv, action_cb));

    if ((action_name == NULL) || (action_cb == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    }
    else if (strncmp(action_name, VENDOR_PREFIX, VENDOR_PREFIX_LEN) != 0)
    {
        UMS_LOG_ERROR(("Vendor action must begin with " VENDOR_PREFIX));
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_STATUS_OK == UMS_SRS_SSM_RegisterVendorAction(action_name,
                                                              priv,
                                                              action_cb))
        {
            ret_status = UMS_SRS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_SendVendorActionResp(void *request_handle,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           int32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle=%p action_result=%p upnp_error_code=%d",
                     request_handle, action_result, upnp_error_code));

    if (request_handle == NULL)
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_STATUS_OK == UMS_SRS_SSM_SendVendorActionResp(request_handle,
                                                              action_result,
                                                              upnp_error_code))
        {
            ret_status = UMS_SRS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_SRS_RegisterVendorStVar(const char *st_var_name,
                                          void *st_var_priv,
                                          UMS_SRS_GetStVar get_cb,
                                          UMS_SRS_InitStVar init_cb,
                                          UMS_SRS_FreeStVar free_cb,
                                          UMS_SRS_StVarUpdate update_cb)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("st_var_name=%s priv=%x get_cb=%x init_cb=%x free_cb=%x update_cb=%x",
                     st_var_name, st_var_priv, get_cb, init_cb, free_cb, update_cb));

    if ((st_var_name == NULL) || (get_cb == NULL) || (init_cb == NULL) || (update_cb == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameters"));
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    }
    else if (strlen(st_var_name) > UMS_SRS_MAX_SV_NAME_LEN)
    {
        UMS_LOG_ERROR(("State variable name too long : %s", st_var_name));
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    }
    else if (strncmp(st_var_name, VENDOR_PREFIX, VENDOR_PREFIX_LEN) != 0)
    {
        UMS_LOG_ERROR(("Vendor st var must begin with %s", VENDOR_PREFIX));
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_SRSS_STVAR_registerStVar(st_var_name, st_var_priv,
                                         get_cb, init_cb, free_cb, update_cb)
                                         == UMS_STATUS_OK)
        {
            ret_status = UMS_SRS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}


SYSTEM_STATUS UMS_SRS_VendorStVarUpdate(const char *st_var_name,
                                        void *upd_var_priv)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("st_var_name=%s upd_var_priv=%x",
                     st_var_name, upd_var_priv));

    UMS_LOG_FN_EXIT(ret_status);

    if (UMS_SRSS_STVAR_stateVarUpdated(st_var_name, upd_var_priv) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_SRSS_STVAR_stateVarUpdated failed for st var %s upd_var_priv %x",
                        st_var_name, upd_var_priv));
        ret_status = UMS_SRS_STATUS_FAILED;
    }

    return ret_status;
}

void UMS_SRS_UpdatePVRMode(UMS_SRS_PVR_MODE param_pvr_mode)
{
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("pvr_mode:%d", param_pvr_mode));

    UMS_SRSS_SetPVRMode(param_pvr_mode);

    UMS_LOG_FN_EXIT(UMS_STATUS_OK);
}

