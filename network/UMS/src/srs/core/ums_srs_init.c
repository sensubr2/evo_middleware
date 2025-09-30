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
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemtime.h"

#include "ums_common.h"
#include "ums_cfg.h"
#include "ums_init_helper.h"
#include "ums_common_priv.h"
#include "ums_srs_xml.h"
#include "ums_mem.h"
#include "ustring.h"

#include "ums_srs_upnp_err.h"
#include "ums_upnp_err.h"
#include "ums_cds.h"
#include "ums_cds_srs.h"
#include "ums_srs_thread.h"
#include "ums_srs_ssm.h"
#include "ums_cat.h"
#include "ums_bm.h"
#include "ums_srs_state.h"
#include "ums_srs_st_vars_priv.h"
#include "ums_srs_lcc.h"
#include "ums_srs_browse.h"
#include "ums_srs_priv.h"
#include "ums_srs_props.h"
#include "ums_srss.h"
#include "ums_srs.h"

/* For SafeC Includes */
#include "safe_lib.h"

/** Suffix for locator type attribute */
#define NDS_ID_EXT "_internal"
#define NDS_ID_EXT_LEN (sizeof(NDS_ID_EXT) - 1u)

/** Suffix for scheduledProgramCode type attribute */
#define PROG_CODE_TYPE_SUFFIX       "_URI"
#define PROG_CODE_TYPE_SUFFIX_LEN   4u

/** Suffix for series ID type attributes */
#define SERIES_ID_TYPE_SUFFIX     "_SID"
#define SERIES_ID_TYPE_SUFFIX_LEN 4u

/** Suffix for Push ID type attributes */
#define PUSH_ID_TYPE_SUFFIX     "_PUSH_ID"
#define PUSH_ID_TYPE_SUFFIX_LEN 8u

/** Suffix for desiredRecordQuality type attribute */
#define DES_REC_QUALITY_TYPE_SUFFIX     "_DES_REC_QUALITY"
#define DES_REC_QUALITY_TYPE_SUFFIX_LEN 16u

#define VX_RECORD_TASK_ID_DELIMITER ","
#define VX_RECORD_TASK_ID_DELIMITER_LENGTH 1

/** Used to map error code to corresponding error text */
struct srs_err_code_txt
{
    int32_t err_code;
    const char *err_txt;
};

static SYSTEM_STATUS config_init(void);
static SYSTEM_STATUS config_term(void);
static SYSTEM_STATUS RegisterSrsUpnpErrTxt(void);

/* Note there is no UMS_SRS_PROP_Term as the memory is allocated by UMS common
 * and so will be freed when UMS is terminated. */
static const struct ums_submodule f_submodules[] =
{
    {"SYSTEMTIME",      SYSTEMTIME_Init,       SYSTEMTIME_Term},
    {"SRS SSM",         UMS_SRSS_SSM_Init,     UMS_SRSS_SSM_Term },
    {"SRS UPnP errors", RegisterSrsUpnpErrTxt, NULL},
    {"SRS props",       UMS_SRSS_PROP_Init,    NULL },
    {"SRS STATE",       UMS_SRSS_ST_Init,      UMS_SRSS_ST_Term },
    {"SRS Vendor St Var", UMS_SRSS_STVAR_Init, UMS_SRSS_STVAR_Term },
    {"SRS Last Conflict Change", UMS_SRSS_LCC_Init, UMS_SRSS_LCC_Term },
    {"SRS config",      config_init,           config_term },
    {"SRS Browse",      UMS_SRSS_Browse_Init,  UMS_SRSS_Browse_Term },
    /* keep thread as the last entry, so that it gets terminated first */
    {"SRSS THREAD",     UMS_SRSS_THR_Init,     UMS_SRSS_THR_Term }
};

static const UMS_String f_nds_nsuri;
static UMS_String f_locator_type;
static UMS_String f_prog_code_type;
static UMS_String f_series_id_type;
static UMS_String f_push_id_type;
static UMS_String f_des_rec_quality_type;

/** The following contain the CDS object id prefixes and string lengths. */
static const UMS_String f_services_cds_prefix = NULL;
static size_t f_services_cds_prefix_len = 0u;
static const UMS_String f_epg_cds_prefix = NULL;
static size_t f_epg_cds_prefix_len = 0u;
static const UMS_String f_bookings_cds_prefix = NULL;
static size_t f_bookings_cds_prefix_len = 0u;
static const UMS_String f_review_buff_cds_prefix = NULL;
static size_t f_review_buff_cds_prefix_len = 0u;

/** Booking Manager callbacks */
static struct UMS_BM_Callbacks f_bm_cbs;

/** Catalogue callbacks */
static struct UMS_CAT_Callbacks f_cat_cbs;

/** SRS URI root.
 */
static uint8_t f_srsUriRoot[UMS_CFG_MAX_STRING_LEN];

/* pvr mode type */
static UMS_SRS_PVR_MODE f_pvr_mode = UMS_SRS_PVR_MODE_PVR;

/** Concatenate strings.
 *
 * A buffer is allocated in the server pool to hold the output
 * string.
 *
 * @param[in] a - first part of string.
 *
 * @param[in] b - second part of string.
 *
 * @param[in] a_len - number of characters in \p a, excluding NULL
 * terminator.
 *
 * @param[in] b_len - number of characters in \p b, excluding NULL
 * terminator.
 *
 * @return output string.  The caller should free this by calling
 * #UMS_SV_free.
 */
static char *concat(char *a, char *b, size_t a_len, size_t b_len)
{
    char *out;
    size_t out_bufsize;

    out_bufsize = a_len + b_len + 1u;

    out = UMS_SV_alloc(out_bufsize);
    if (out != NULL)
    {
        (void)snprintf(out, out_bufsize, "%s%s", a, b);
    }

    return out;
}

/** Do SRS server configuration initialisation.
 *
 * Just create the various type strings that other sub-modules will
 * need. Pass the required strings on to the common SRSS XML module.
 *
 * @retval UMS_STATUS_OK - configuration succeeded.
 *
 * @retval UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS config_init(void)
{
    const struct UMS_Configuration *cfg;
    size_t prop_domain_size;
    SYSTEM_STATUS status = UMS_STATUS_OK;

    /* get the proprietary domain identifier */
    cfg = UMS_GetConfiguration();

    prop_domain_size = strlen((char *)cfg->common_options.proprietary_domain);

    f_locator_type = (UMS_String) concat((char *)cfg->common_options.proprietary_domain,
                                         NDS_ID_EXT,
                                         prop_domain_size,
                                         NDS_ID_EXT_LEN);
    f_prog_code_type = (UMS_String) concat((char *)cfg->common_options.proprietary_domain,
                                           PROG_CODE_TYPE_SUFFIX,
                                           prop_domain_size,
                                           PROG_CODE_TYPE_SUFFIX_LEN);
    f_series_id_type = (UMS_String) concat((char *)cfg->common_options.proprietary_domain,
                                           SERIES_ID_TYPE_SUFFIX,
                                           prop_domain_size,
                                           SERIES_ID_TYPE_SUFFIX_LEN);
    f_push_id_type = (UMS_String) concat((char *)cfg->common_options.proprietary_domain,
                                           PUSH_ID_TYPE_SUFFIX,
                                           prop_domain_size,
                                           PUSH_ID_TYPE_SUFFIX_LEN);
    f_des_rec_quality_type = (UMS_String) concat((char *)cfg->common_options.proprietary_domain,
                                           DES_REC_QUALITY_TYPE_SUFFIX,
                                           prop_domain_size,
                                           DES_REC_QUALITY_TYPE_SUFFIX_LEN);

    f_nds_nsuri = cfg->common_options.proprietary_ns;

    (void)snprintf((char *)f_srsUriRoot, sizeof(f_srsUriRoot),
                   "urn:schemas-%s:service:%s:", cfg->srs_options.service_uri_domain,
                   cfg->srs_options.service_name);

    if ((f_locator_type == NULL) ||
        (f_prog_code_type == NULL) ||
        (f_series_id_type == NULL) ||
        (f_push_id_type == NULL) ||
        (f_des_rec_quality_type == NULL))
    {
        status = UMS_STATUS_FAILED;

        if (f_locator_type != NULL)
        {
            (void) UMS_SV_free(f_locator_type);
        }

        if (f_prog_code_type != NULL)
        {
            (void) UMS_SV_free(f_prog_code_type);
        }

        if (f_series_id_type != NULL)
        {
            (void) UMS_SV_free(f_series_id_type);
        }

        if (f_push_id_type != NULL)
        {
            (void) UMS_SV_free(f_push_id_type);
        }

        if (f_des_rec_quality_type != NULL)
        {
            (void) UMS_SV_free(f_des_rec_quality_type);
        }
    }
    else
    {
        /* Tell Browse module about values to be used for "@type" properties */
        UMS_SRSS_Browse_SetLocatorType(f_locator_type);
        UMS_SRSS_Browse_SetProgCodeType(f_prog_code_type);
        UMS_SRSS_Browse_SetSeriesType(f_series_id_type);
        UMS_SRSS_Browse_SetPushType(f_push_id_type);
        UMS_SRSS_Browse_SetRecQualityType(f_des_rec_quality_type);
    }

    return status;
}

/** Undo configuration initialisation.
 *
 * Free all allocated strings.
 *
 * @retval UMS_STATUS_OK - Strings freed.
 *
 * @retval UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS config_term(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS st;

    st = UMS_SV_free(f_locator_type);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        status = UMS_STATUS_FAILED;
    }

    st = UMS_SV_free(f_prog_code_type);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        status = UMS_STATUS_FAILED;
    }

    st = UMS_SV_free(f_series_id_type);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        status = UMS_STATUS_FAILED;
    }

    st = UMS_SV_free(f_push_id_type);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        status = UMS_STATUS_FAILED;
    }

    st = UMS_SV_free(f_des_rec_quality_type);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        status = UMS_STATUS_FAILED;
    }
    return status;
}

/** Registers SRS specific UPnP error codes and corresponding text.
 *
 *  @retval UMS_STATUS_OK - registration ok.
 *  @retval UMS_STATUS_FAILED - registration failed.
 */
static SYSTEM_STATUS RegisterSrsUpnpErrTxt(void)
{
    static const struct srs_err_code_txt srs_errs[] =
    {
        {SRS_E_ARG_VALUE_INVALID, "Argument Value Invalid"},
        {SRS_E_INVALID_SYNTAX, "Invalid Syntax"},
        {SRS_E_INVALID_VALUE, "Invalid Value"},
        {SRS_E_INVALID_RS, "No such recordSchedule ID"},
        {SRS_E_ACTIVE_RT, "Active recordTask"},
        {SRS_E_REQ_PROPERTY, "Required property"},
        {SRS_E_INVALID_SORT, "Unsupported or invalid sort criteria"},
        {SRS_E_INVALID_RT, "No such recordTask ID"},
        {SRS_E_CANNOT_PROCESS, "Cannot process the request"},
        {SRS_E_INVALID_CURR_TAG, "Invalid CurrentTagValue"},
        {SRS_E_INVALID_NEW_TAG, "Invalid NewTagValue"},
        {SRS_E_PARAM_MISMATCH, "Parameter Mismatch"},
        {SRS_E_BAD_METADATA, "Bad metadata"},
        {SRS_E_REQUIRED_TAG, "Required tag"},
        {SRS_E_READ_ONLY_TAG, "Read only tag"}
    };

    uint32_t i;
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;

    for (i = 0u; (i < ARRAY_SIZE(srs_errs)) && (ret_status == UMS_STATUS_OK); i++)
    {
        ret_status = UMS_ERR_SetSRSErrTxt(srs_errs[i].err_code,
                                          srs_errs[i].err_txt);
    }

    return ret_status;
}

static SYSTEM_STATUS GetBookingId(char *str_parse, uint32_t *booking_id)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_OK;

    if (0 == sscanf((const char *)str_parse,
                       "%08x",
                       (int *)booking_id))
    {
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    }

    return ret_status;
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_Init(void)
{
    return UMS_IH_Init(f_submodules, ARRAY_SIZE(f_submodules));
}

SYSTEM_STATUS UMS_SRSS_Term(void)
{
    return UMS_IH_Term(f_submodules, ARRAY_SIZE(f_submodules));
}

SYSTEM_STATUS UMS_SRSS_Start(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();
    UMS_DECLARE_FN();

    if (bm_cbs == NULL)
    {
        status = UMS_STATUS_FAILED;
        UMS_LOG_ERROR(("BM callbacks not registered"));
    }
    else if (cat_cbs == NULL)
    {
        status = UMS_STATUS_FAILED;
        UMS_LOG_ERROR(("CAT callbacks not registered"));
    }
    else
    {
        if (cat_cbs->start_session_cb != NULL)
        {
            if (cat_cbs->start_session_cb() != UMS_CAT_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to start CAT session"));
                status = UMS_STATUS_FAILED;
            }
        }

        if (status == UMS_STATUS_OK)
        {
            status = UMS_SRSS_ST_Start();
            if (status == UMS_STATUS_OK)
            {
                UMS_SRSS_STVAR_InitStateVars();

                status = UMS_SRSS_SSM_Start();
                if (status == UMS_STATUS_OK)
                {
                    if (bm_cbs->start_session_cb != NULL)
                    {
                        if (bm_cbs->start_session_cb() != UMS_BM_STATUS_OK)
                        {
                            UMS_LOG_ERROR(("Failed to start BM session"));
                            status = UMS_STATUS_FAILED;
                            (void)UMS_SRSS_SSM_Stop();
                        }
                    }
                }

                if (status != UMS_STATUS_OK)
                {
                    (void)UMS_SRSS_ST_Stop();
                }
            }

            if ((status != UMS_STATUS_OK) && (cat_cbs->stop_session_cb != NULL))
            {
                if (cat_cbs->stop_session_cb() != UMS_CAT_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to stop CAT session"));
                }
            }
        }
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_Stop(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();
    const struct UMS_CAT_Callbacks *cat_cbs = UMS_SRSS_GetCATCallbacks();

    UMS_LOG_FN_ENTRY();

    if (bm_cbs->stop_session_cb != NULL)
    {
        if (bm_cbs->stop_session_cb() != UMS_BM_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to stop BM session"));
            status = UMS_STATUS_FAILED;
        }
    }

    if (UMS_SRSS_SSM_Stop() != UMS_STATUS_OK)
    {
        status = UMS_STATUS_FAILED;
    }

    if (UMS_SRSS_ST_Stop() != UMS_STATUS_OK)
    {
        status = UMS_STATUS_FAILED;
    }

    if (cat_cbs->stop_session_cb != NULL)
    {
        if (cat_cbs->stop_session_cb() != UMS_CAT_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to stop CAT session"));
            status = UMS_STATUS_FAILED;
        }
    }

    UMS_LOG_RETURN(("status=0x%08x", status));
    UMS_LOG_FN_EXIT(status);
    return status;
}

const UMS_String UMS_SRSS_GetProgCodeType(void)
{
    return f_prog_code_type;
}

const UMS_String UMS_SRSS_GetSeriesIDType(void)
{
    return f_series_id_type;
}

const UMS_String UMS_SRSS_GetDesiredRecQualityType(void)
{
    return f_des_rec_quality_type;
}

const UMS_String UMS_SRSS_GetProprietaryNSURI(void)
{
    return f_nds_nsuri;
}

const UMS_String UMS_SRSS_GetSrsUriRoot(void)
{
    return f_srsUriRoot;
}

void UMS_SRSS_SetServicesCDSPrefix(const UMS_String services_cds_prefix)
{
    f_services_cds_prefix = services_cds_prefix;
    if (f_services_cds_prefix != NULL)
    {
        f_services_cds_prefix_len = ustrlen(f_services_cds_prefix);
    }
    else
    {
        f_services_cds_prefix_len = 0u;
    }
}

void UMS_SRSS_SetEpgCDSPrefix(const UMS_String epg_cds_prefix)
{
    f_epg_cds_prefix = epg_cds_prefix;
    if (f_epg_cds_prefix != NULL)
    {
        f_epg_cds_prefix_len = ustrlen(f_epg_cds_prefix);
    }
    else
    {
        f_epg_cds_prefix_len = 0u;
    }
}

void UMS_SRSS_SetBookingsCDSPrefix(const UMS_String bookings_cds_prefix)
{
    f_bookings_cds_prefix = bookings_cds_prefix;
    if (f_bookings_cds_prefix != NULL)
    {
        f_bookings_cds_prefix_len = ustrlen(f_bookings_cds_prefix);
    }
    else
    {
        f_bookings_cds_prefix_len = 0u;
    }
}

void UMS_SRSS_SetReviewBuffCDSPrefix(const UMS_String review_buff_cds_prefix)
{
    f_review_buff_cds_prefix = review_buff_cds_prefix;
    if (f_review_buff_cds_prefix != NULL)
    {
        f_review_buff_cds_prefix_len = ustrlen(f_review_buff_cds_prefix);
    }
    else
    {
        f_review_buff_cds_prefix_len = 0u;
    }
}

void UMS_SRSS_GetServicesCDSPrefix(const UMS_String *prefix, size_t *prefix_len)
{
    *prefix = f_services_cds_prefix;

    if (prefix_len != NULL)
    {
        *prefix_len = f_services_cds_prefix_len;
    }
}

void UMS_SRSS_GetEpgCDSPrefix(const UMS_String *prefix, size_t *prefix_len)
{
    *prefix = f_epg_cds_prefix;

    if (prefix_len != NULL)
    {
        *prefix_len = f_epg_cds_prefix_len;
    }
}

void UMS_SRSS_GetBookingsCDSPrefix(const UMS_String *prefix, size_t *prefix_len)
{
    *prefix = f_bookings_cds_prefix;

    if (prefix_len != NULL)
    {
        *prefix_len = f_bookings_cds_prefix_len;
    }
}

void UMS_SRSS_GetReviewBuffCDSPrefix(const UMS_String *prefix, size_t *prefix_len)
{
    *prefix = f_review_buff_cds_prefix;

    if (prefix_len != NULL)
    {
        *prefix_len = f_review_buff_cds_prefix_len;
    }
}

void UMS_SRSS_SetBMCallbacks(const struct UMS_BM_Callbacks *bm_cbs)
{
    f_bm_cbs = *bm_cbs;
}

const struct UMS_BM_Callbacks *UMS_SRSS_GetBMCallbacks(void)
{
    return &f_bm_cbs;
}

void UMS_SRSS_SetCATCallbacks(const struct UMS_CAT_Callbacks *cat_cbs)
{
    f_cat_cbs = *cat_cbs;
}

const struct UMS_CAT_Callbacks *UMS_SRSS_GetCATCallbacks(void)
{
    return &f_cat_cbs;
}

SYSTEM_STATUS UMS_SRSS_GetRecordTaskID(uint32_t booking_id,
                                       char *srs_obj_id_buff,
                                       uint32_t srs_obj_id_buff_len)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_INVALID_PARAMETER;

    if (srs_obj_id_buff_len >= UMS_SRS_OBJ_ID_BUFF_LEN)
    {
        (void)snprintf(srs_obj_id_buff,
                       (size_t)srs_obj_id_buff_len,
                       "RT:%08X", booking_id);
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_GetRecordScheduleID(uint32_t record_id,
                                           bool is_signup_id,
                                           char *srs_obj_id_buff,
                                           uint32_t srs_obj_id_buff_len)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_INVALID_PARAMETER;

    if (srs_obj_id_buff_len >= UMS_SRS_OBJ_ID_BUFF_LEN)
    {
        if (is_signup_id == true)
        {
            (void)snprintf(srs_obj_id_buff,
                           (size_t)srs_obj_id_buff_len,
                           "RSS:%08X", record_id);
        }
        else
        {
            (void)snprintf(srs_obj_id_buff,
                           (size_t)srs_obj_id_buff_len,
                           "RSE:%08X", record_id);
        }

        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_ParseRecordScheduleID(const UMS_String rec_sched_id,
                                             struct rec_sch_id *sch_id)
{
    char c;
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
    UMS_DECLARE_FN();
    int num_option = 0;

    num_option = sscanf((const char *)rec_sched_id,
                           "RS%c:%08x,%02x",
                           &c,
                           (int *)&sch_id->id,
                           (int *)&sch_id->cancel_option);
    if ((num_option == 2) || (num_option == 3))
    {
        if (c == 'E')
        {
            sch_id->signup = false;
            ret_status = UMS_SRS_STATUS_OK;
        }
        else
        {
            if (c == 'S')
            {
                sch_id->signup = true;
                ret_status = UMS_SRS_STATUS_OK;
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("Failed to parse RecordSchedule ID %s", rec_sched_id));
    }
    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_XNDSParseRecordTaskIDs(const UMS_String RecordTaskIDs,
                                              struct UMS_BM_RemoveSchedParams *remove_params)
{
    SYSTEM_STATUS ret_status = UMS_SRS_STATUS_OK;
    char *str_parse = RecordTaskIDs;
    uint32_t booking_id_index = 0;
    uint32_t str_len = 0;
    uint32_t *arr_sch_ids = NULL;

    UMS_DECLARE_FN();

    remove_params->num_bookings = 1;
    while((NULL != str_parse) && (0 != (str_len = strlen(str_parse))) &&
          (EOK == strstr_s(str_parse, str_len, VX_RECORD_TASK_ID_DELIMITER,
                           VX_RECORD_TASK_ID_DELIMITER_LENGTH, &str_parse)))
    {
        remove_params->num_bookings++;
        str_parse += VX_RECORD_TASK_ID_DELIMITER_LENGTH; // Skip Delimiter
    }

    arr_sch_ids = UMS_SV_alloc(remove_params->num_bookings * sizeof(uint32_t));
    if (NULL != arr_sch_ids)
    {
        memzero_s(arr_sch_ids, remove_params->num_bookings * sizeof(uint32_t));
        remove_params->booking_id_list = arr_sch_ids;

        str_parse = RecordTaskIDs;
        while ((NULL != str_parse) && (0 != (str_len = strlen(str_parse))) &&
               (UMS_SRS_STATUS_OK == (ret_status = GetBookingId(str_parse, &arr_sch_ids[booking_id_index]))) &&
               (EOK == strstr_s(str_parse, str_len, VX_RECORD_TASK_ID_DELIMITER,
                                VX_RECORD_TASK_ID_DELIMITER_LENGTH, &str_parse)))
        {
            booking_id_index++;
            str_parse += VX_RECORD_TASK_ID_DELIMITER_LENGTH; // Skip Delimiter
        }
    }
    else
    {
        ret_status = UMS_SRS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("UMS_SV_alloc failed."));
    }

    return ret_status;
}

SYSTEM_STATUS UMS_SRSS_ParseRecordTaskID(const UMS_String object_id,
                                         uint32_t *booking_id)
{
    SYSTEM_STATUS status = UMS_SRS_STATUS_FAILED;
    UMS_DECLARE_FN();

    /* SRS RecordTask obj id has format RT:[id] */
    if (sscanf((const char *)object_id,
               "RT:%08X",
               (int *)booking_id) == 1)
    {
        status = UMS_SRS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("Failed to parse RecordTask ID %s", object_id));
    }

    return status;
}

void UMS_SRSS_SetPVRMode(UMS_SRS_PVR_MODE param_pvr_mode)
{
    f_pvr_mode = param_pvr_mode;
}

UMS_SRS_PVR_MODE UMS_SRSS_GetPVRMode(void)
{
    return f_pvr_mode;
}

