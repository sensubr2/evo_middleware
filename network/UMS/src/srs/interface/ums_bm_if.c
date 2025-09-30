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
 * File :        ums_bm_if.c
 * Description : This file contains the UMS Booking Manager interfaces exposed to the UMS client
 *               to perform all the Booking related operations.
 *
 */
#include "systemlocator.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_diag.h"
#include "ums_srss.h"
#include "ums_bm.h"


SYSTEM_STATUS UMS_BM_Init(void)
{
    return UMS_BM_STATUS_OK;
}

SYSTEM_STATUS UMS_BM_Term(void)
{
    return UMS_BM_STATUS_OK;
}

SYSTEM_STATUS UMS_BM_RegisterCallbacks(const struct UMS_BM_Callbacks *bm_cbs)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("bm_cbs=%x", bm_cbs));

    if (bm_cbs != NULL)
    {
        UMS_SRSS_SetBMCallbacks(bm_cbs);
        ret_status = UMS_BM_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("bm_cbs is NULL"));
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

void UMS_BM_BookingComplete(uint32_t upnp_error_code,
                            void *priv,
                            uint32_t booking_id)
{
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u priv=%x booking_id=%u",
                     upnp_error_code, priv, booking_id));

    UMS_SRSS_BookingComplete(upnp_error_code, priv, booking_id);

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

void UMS_BM_SeriesLinkComplete(uint32_t upnp_error_code,
                               void *priv,
                               uint32_t signup_id)
{
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u priv=%x signup_id=%u",
                     upnp_error_code, priv, signup_id));

    UMS_SRSS_BookingComplete(upnp_error_code, priv, signup_id);

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

void UMS_BM_ActionComplete(uint32_t upnp_error_code,
                           void *priv)
{
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u priv=%x", upnp_error_code, priv));

    UMS_SRSS_BMActionComplete(upnp_error_code, priv);

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

