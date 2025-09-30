/*
 * Copyright (c) NDS Limited 2012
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
 * File :        ums_cat_if.c
 * Description : This file contains the UMS Catalogue interfaces used by UMS
 *               to get information related to booked recordings and signups
 *               from UMS client.
 *
 */

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_cds_srs.h"
#include "ums_srss.h"
#include "ums_cat.h"

SYSTEM_STATUS UMS_CAT_Init(void)
{
    return UMS_CAT_STATUS_OK;
}

SYSTEM_STATUS UMS_CAT_Term(void)
{
    return UMS_CAT_STATUS_OK;
}

SYSTEM_STATUS UMS_CAT_RegisterCallbacks(const struct UMS_CAT_Callbacks *cat_cbs)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("cat_cbs=%x", cat_cbs));

    if (cat_cbs != NULL)
    {
        UMS_SRSS_SetCATCallbacks(cat_cbs);
        ret_status = UMS_CAT_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("cat_cbs is NULL"));
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CAT_BookingsInserted(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("list=%x n_bookings=%u", list, n_bookings));

    if ((list == UMS_CAT_NULL_LIST_HANDLE) || (n_bookings == 0u))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_SRSS_InsertBookings(list, n_bookings);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CAT_SignupsInserted(UMS_CAT_LIST_HANDLE list, uint32_t n_signups)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("list=%x n_signups=%u", list, n_signups));

    if ((list == UMS_CAT_NULL_LIST_HANDLE) || (n_signups == 0u))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_SRSS_InsertSignups(list, n_signups);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CAT_BookingsModified(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("list=%x n_bookings=%u", list, n_bookings));

    if ((list == UMS_CAT_NULL_LIST_HANDLE) || (n_bookings == 0u))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_SRSS_ModifyBookings(list, n_bookings);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CAT_SignupsModified(UMS_CAT_LIST_HANDLE list, uint32_t n_signups)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("list=%x n_signups=%u", list, n_signups));

    if ((list == UMS_CAT_NULL_LIST_HANDLE) || (n_signups == 0u))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_SRSS_ModifySignups(list, n_signups);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CAT_BookingsDeleted(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("list=%x n_bookings=%u", list, n_bookings));

    if ((list == UMS_CAT_NULL_LIST_HANDLE) || (n_bookings == 0u))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_SRSS_DeleteBookings(list, n_bookings);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CAT_SignupsDeleted(UMS_CAT_LIST_HANDLE list, uint32_t n_signups)
{
    SYSTEM_STATUS ret_status = UMS_CAT_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("list=%x n_signups=%u", list, n_signups));

    if ((list == UMS_CAT_NULL_LIST_HANDLE) || (n_signups == 0u))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CAT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_SRSS_DeleteSignups(list, n_signups);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

void UMS_CAT_UpdateScheduleResponse(uint32_t upnp_error_code,
                                    void *ums_priv)
{
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u priv=%x ",
                     upnp_error_code, ums_priv));

    UMS_SRSS_UpdateScheduleResp(upnp_error_code, ums_priv);

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

