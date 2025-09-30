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
 * File :        ums_upnp_err.c
 *
 * This file provides functions to translate UPNP error code to corresponding
 * error description.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "system_common.h"

#include "ssm_upnp.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_upnp_err.h"
#include "ums_mem.h"
#include "ums_diag.h"
#include "ustring.h"
#include "ums_av.h"


/***************/
/* Local types */
/***************/
struct err_code_txt
{
    int32_t err_code;
    const char *err_txt;
};

struct err_code_txt_list
{
    struct err_code_txt *error_code_list;
    uint32_t list_size;
    uint32_t curr_indx;
    bool initialised;
};

/************************************/
/* Lookup table for UPNP error code */
/************************************/

/* Error codes common to both SRS and CDS */
static const struct err_code_txt f_cmn_lookup[] =
{
    {SSM_UPNP_SOAP_E_INVALID_ACTION, "Invalid Action"},
    {SSM_UPNP_SOAP_E_INVALID_ARGS, "Invalid Args"},
    {SSM_UPNP_SOAP_E_INVALID_VAR, "Invalid Var"},
    {SSM_UPNP_SOAP_E_ACTION_FAILED, "Action Failed"},
    {UPNP_SOAP_E_ARG_VALUE_INVALID, "Argument Value Invalid"},
    {UPNP_SOAP_E_ARG_VALUE_OOR, "Argument Value Out of Range"},
    {UPNP_SOAP_E_OUT_OF_MEMORY, "Out Of Memory"}
};

#if defined(UMS_PRJ_USE_CDS)
/* List to hold the error codes registered for CDS */
struct err_code_txt_list f_cds_err_txt_list = {NULL , 0u, 0u, false };
#endif /* UMS_PRJ_USE_CDS */

#if defined(UMS_PRJ_USE_SRS)
/* List to hold the error codes registered for SRS */
struct err_code_txt_list f_srs_err_txt_list = {NULL , 0u, 0u, false };
#endif /* UMS_PRJ_USE_SRS */

/* Initial size of the err_code_list that is created */
#define UMS_ERR_LIST_INIT_SIZE   (10u)

/* Size by which the list is incremented when the list size is exceeded */
#define UMS_ERR_LIST_INC_SIZE    (5u)

/**
 * Searches the specified lookup table to find matching error code and retrieves
 * its error description
 *
 * @param[in] lookup - the error code lookup table
 * @param[in] arr_size - size of the lookup table
 * @param[in] err_code - error code to match
 *
 * @return Corresponding error description or NULL if no match
 */
static const char *get_err_code_txt(const struct err_code_txt *lookup,
                                    uint32_t arr_size,
                                    int32_t err_code)
{
    const char *val = NULL;
    uint32_t i;

    for (i = 0U; i < arr_size; i++)
    {
        if (lookup[i].err_code == err_code)
        {
            val = lookup[i].err_txt;
            break;
        }
    }

    return val;
}
/**
 * Allocates memory and initialises the error list with the size passed
 *
 *
 * @param[in] list - Pointer to the list that is to be allocated
 * @param[in] size - size of the error table
 *
 *
 * @return UMS_STATUS_OK - If allocation was successful.
 * @return UMS_STATUS_FAILED - If allocation fails.
 */
static SYSTEM_STATUS init_error_list(struct err_code_txt_list *list,
                                     size_t size)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    list->error_code_list = UMS_SV_calloc(size, sizeof(struct err_code_txt));

    if (list->error_code_list == NULL)
    {
        UMS_LOG_FATAL(("Failed to alloc memory for the error text list"));
        status = UMS_STATUS_FAILED;
    }
    else
    {
        list->curr_indx = 0u;
        list->list_size = size;
        list->initialised = true;
    }

    return status;

}
/**
 * Adds the error code and the corresponding text in the list passed.
 * If the size of the list has reached maximum then the list will be
 * resized by UMS_ERR_LIST_INC_SIZE and then the new error code and text are
 * stored
 *
 * @param[in] list - Pointer to list where the error code and text to be added
 * @param[in] upnp_err_code - UPNP error code to be added.
 * @param[in] upnp_err_txt - Corresponding UPNP error text to be added.
 *
 *
 * @return UMS_STATUS_OK - If addition was successfull
 * @return UMS_STATUS_FAILED - If addition fails.
 */
static SYSTEM_STATUS add_err_code_txt(struct err_code_txt_list *list,
                                      int32_t upnp_err_code,
                                      const char *upnp_err_txt)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t i;
    bool err_code_exists = false;

    UMS_DECLARE_FN();

    /* check error code hasn't already been added */

    for (i = 0u; i < list->curr_indx; i++)
    {
        if (list->error_code_list[i].err_code == upnp_err_code)
        {
            err_code_exists = true;
            break;
        }
    }

    if (err_code_exists == true)
    {
        UMS_LOG_ERROR(("upnp error code %d already added", upnp_err_code));
    }
    else
    {
        if (list->curr_indx >= list->list_size)
        {
            uint32_t new_list_size = list->list_size + UMS_ERR_LIST_INC_SIZE;
            uint32_t size = sizeof(struct err_code_txt);
            uint32_t memsize = (new_list_size * size);

            list->error_code_list = UMS_SV_realloc(list->error_code_list,
                                                   (size_t)memsize);
            list->list_size = new_list_size;
        }

        if (list->error_code_list != NULL)
        {
            list->error_code_list[list->curr_indx].err_code = upnp_err_code;
            list->error_code_list[list->curr_indx].err_txt = upnp_err_txt;
            list->curr_indx++;
            status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("Failed to add the entry to error text list"));
        }
    }

    return status;
}

SYSTEM_STATUS UMS_ERR_Init(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

#if defined(UMS_PRJ_USE_CDS)
    if (f_cds_err_txt_list.initialised == false)
    {
        status = init_error_list(&f_cds_err_txt_list , UMS_ERR_LIST_INIT_SIZE);
    }
#endif /* UMS_PRJ_USE_CDS */

#if defined(UMS_PRJ_USE_SRS)
    if (f_srs_err_txt_list.initialised == false)
    {
        status = init_error_list(&f_srs_err_txt_list , UMS_ERR_LIST_INIT_SIZE);
    }
#endif /* UMS_PRJ_USE_SRS */

    return status;
}

SYSTEM_STATUS UMS_ERR_Term(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

#if defined(UMS_PRJ_USE_CDS)
    if (NULL != f_cds_err_txt_list.error_code_list)
    {
        (void)UMS_SV_free(f_cds_err_txt_list.error_code_list);
        f_cds_err_txt_list.error_code_list = NULL;
        f_cds_err_txt_list.initialised = false;
        f_cds_err_txt_list.curr_indx = 0u;
        f_cds_err_txt_list.list_size = 0u;
    }
#endif /* UMS_PRJ_USE_CDS */

#if defined(UMS_PRJ_USE_SRS)
    if (NULL != f_srs_err_txt_list.error_code_list)
    {
        (void)UMS_SV_free(f_srs_err_txt_list.error_code_list);
        f_srs_err_txt_list.error_code_list = NULL;
        f_srs_err_txt_list.initialised = false;
        f_srs_err_txt_list.curr_indx = 0u;
        f_srs_err_txt_list.list_size = 0u;
    }
#endif /* UMS_PRJ_USE_SRS */

    return status;
}

#if defined(UMS_PRJ_USE_CDS)
const char *UMS_ERR_GetCDSErrTxt(int32_t *err_code)
{
    const char *txt = NULL;
    uint32_t tmp_err;

    txt = get_err_code_txt(f_cmn_lookup,
                           ARRAY_SIZE(f_cmn_lookup),
                           *err_code);

    if (txt == NULL)
    {
        if (f_cds_err_txt_list.initialised == true)
        {
            /* If no match in the common table, search for
             * a match in the CDS error code lookup table  */
            txt = get_err_code_txt(f_cds_err_txt_list.error_code_list,
                                   f_cds_err_txt_list.curr_indx,
                                   *err_code);
        }
    }

    tmp_err = ((uint32_t)*err_code & UPNP_ERR_NUM_MASK);
    *err_code = (int32_t)tmp_err;

    return txt;
}

SYSTEM_STATUS UMS_ERR_SetCDSErrTxt(int32_t upnp_err_code,
                                   const char *upnp_err_text)
{
    SYSTEM_STATUS status;

    status = add_err_code_txt(&f_cds_err_txt_list , upnp_err_code,
                              upnp_err_text);

    return status;
}
#endif /* UMS_PRJ_USE_CDS */

#if defined(UMS_PRJ_USE_SRS)
const char *UMS_ERR_GetSRSErrTxt(int32_t *err_code)
{
    const char *txt = NULL;
    uint32_t tmp_err;

    txt = get_err_code_txt(f_cmn_lookup,
                           ARRAY_SIZE(f_cmn_lookup),
                           *err_code);

    if (txt == NULL)
    {
        if (f_srs_err_txt_list.initialised == true)
        {
            /* If no match in the common table, search for
             * a match in the SRS error code lookup table  */
            txt = get_err_code_txt(f_srs_err_txt_list.error_code_list,
                                   f_srs_err_txt_list.curr_indx,
                                   *err_code);
        }
    }

    tmp_err = ((uint32_t)*err_code & UPNP_ERR_NUM_MASK);
    *err_code = (int32_t)tmp_err;

    return txt;
}


SYSTEM_STATUS UMS_ERR_SetSRSErrTxt(int32_t upnp_err_code,
                                   const char *upnp_err_text)
{
    SYSTEM_STATUS status;

    status = add_err_code_txt(&f_srs_err_txt_list , upnp_err_code,
                              upnp_err_text);

    return status;

}
#endif /* UMS_PRJ_USE_SRS */
