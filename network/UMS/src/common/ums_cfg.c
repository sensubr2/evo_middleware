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
 * File :        ums_cfg.c
 * Description : UMS configuration wrapper.
 */
#include <stddef.h>
#include <stdint.h>

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_diag.h"

#include "ums_cfg.h"
#include "ums.h"


/*********************/
/* Local definitions */
/*********************/

/***********************************/
/* UMS configuration file elements */
/***********************************/

/** Configuration section for memory resources. */
#define MEM_CONFIG "MEMORY_CONFIGURATION"

/** Configuration section for common CDS and SRS settings */
#define UMS_CONFIG "UMS_COMMON"

/** Configuration section for CDS server settings */
#define CDS_CONFIG "CDS_SERVER"

/** Configuration section for SRS server settings */
#define SRS_CONFIG "SRS_SERVER"

/** Name for main memory pool. */
#define POOL_NAME "POOL_NAME"
/** Size of main memory pool. */
#define POOL_SIZE "POOL_SIZE"

/** Name for system memory pool. */
#define SYS_POOL_NAME "SYS_POOL_NAME"
/** Size of system memory pool. */
#define SYS_POOL_SIZE "SYS_POOL_SIZE"

/** Name for CDS Update Data memory pool. */
#define CDS_UD_POOL_NAME "CDS_UD_POOL_NAME"
/** Size of CDS Update Data memory pool. */
#define CDS_UD_POOL_SIZE "CDS_UD_POOL_SIZE"

/** Name for NDS proprietary name space*/
#define PROPRIETARY_UPNP_NS "PROPRIETARY_UPNP_NS"
/** Name for NDS proprietary domain */
#define PROPRIETARY_ICANN_DOMAIN "PROPRIETARY_ICANN_DOMAIN"
/** Response XML parse buffer size  */
#define RESPONSE_XML_PARSE_BUFF_SIZE "RESPONSE_XML_PARSE_BUFF_SIZE"
/** Whether to format locators using the public URI form. */
#define USE_LOCATOR_TYPE_URI "USE_LOCATOR_TYPE_URI"

/** CDS/SRS service name */
#define SERVICE_NAME "SERVICE_NAME"
/** CDS/SRS service domain */
#define SERVICE_URI_DOMAIN "SERVICE_URI_DOMAIN"

/** CDS server state variable update period */
#define ST_VAR_PERIOD_MS "ST_VAR_PERIOD_MS"

/** Flag to enable SRS Confilicts */
#define ENABLE_SRS_CONFILCTS "ENABLE_SRS_CONFLICTS"

/** CDS/SRS server limit on outstanding, unserviced action requests. */
#define MAX_CONC_ASYNC_ACTION_REQ "MAX_CONC_ASYNC_ACTION_REQ"
/* Max returned items in browse\search */
#define MAX_RETURNED_ITEMS "MAX_RETURNED_ITEMS"
/* Max number of updates in a single UpdateObject request */
#define MAX_OBJ_UPDATES_PER_REQ "MAX_OBJ_UPDATES_PER_REQ"
/* Number of retries for a Browse, Search or Get, if update(s) occur when
 *  in progress */
#define MAX_ACTION_ATTEMPTS "MAX_ACTION_ATTEMPTS"
/* Time in mS between Browse/Get retries. */
#define ACTION_RETRY_INTERVAL "ACTION_RETRY_INTERVAL"

/** CDS server UpdateData max cached updates */
#define UPDATE_DATA_MAX_UPDATES "UPDATE_DATA_MAX_UPDATES"
/** CDS server UpdateData size limit per update */
#define UPDATE_DATA_MAX_UPDATE_SIZE "UPDATE_DATA_MAX_UPDATE_SIZE"

/* Add @searchable container property */
#define ADD_SEARCHABLE_PROP "ADD_SEARCHABLE_PROP"
/* Add @childCount container property */
#define ADD_CHILD_COUNT_PROP "ADD_CHILD_COUNT_PROP"

/***************/
/* Local types */
/***************/

/** Whether an element is a boolean, integer or a string.
 *
 * All integers are unsigned 32 bit.
 */
enum el_type
{
    EL_TYPE_UNDEF,

    EL_TYPE_BOOL, /**< Element is a boolean */
    EL_TYPE_INTEGER, /**< Element is unsigned 32 bit integer */
    EL_TYPE_STRING, /**< Element is a string - #UMS_CFG_MAX_STRING_LEN */
    EL_TYPE_LAST_VALUE
};

/** Encapsulates info on each configuration setting for UMS.
 */
struct cfg_element
{
    char *section_name; /**< Section to find setting */
    char *setting_name; /**< Name of the setting
                         * @note A Process specific setting will be used if a
                         * setting with the same name but with a _<Process Name>
                         * suffix is found.
                         */
    enum el_type type; /**< Value type stored in the setting */
    void *value; /**< Where to store the value */
};

/*******************/
/* Local variables */
/*******************/

/** Static storage for configuration */
static struct UMS_Configuration f_cfg;

/** UMS's configuration file */
static const char f_ums_config_filename[] = "ums.cfg";

/** Array of all UMS's configuration settings */
static const struct cfg_element f_ums_settings[] =
{
    { MEM_CONFIG, POOL_NAME, EL_TYPE_STRING, &f_cfg.ums_mem.pool_name[0] },
    { MEM_CONFIG, POOL_SIZE, EL_TYPE_INTEGER, &f_cfg.ums_mem.pool_size },
    { MEM_CONFIG, SYS_POOL_NAME, EL_TYPE_STRING, &f_cfg.sys_mem.pool_name[0] },
    { MEM_CONFIG, SYS_POOL_SIZE, EL_TYPE_INTEGER, &f_cfg.sys_mem.pool_size },
    { MEM_CONFIG, CDS_UD_POOL_NAME, EL_TYPE_STRING, &f_cfg.ud_mem.pool_name[0] },
    { MEM_CONFIG, CDS_UD_POOL_SIZE, EL_TYPE_INTEGER, &f_cfg.ud_mem.pool_size },

    /* SRS/CDS common config */
    { UMS_CONFIG, PROPRIETARY_UPNP_NS, EL_TYPE_STRING,
      &f_cfg.common_options.proprietary_ns[0] },
    { UMS_CONFIG, PROPRIETARY_ICANN_DOMAIN, EL_TYPE_STRING,
      &f_cfg.common_options.proprietary_domain[0] },
    { UMS_CONFIG, RESPONSE_XML_PARSE_BUFF_SIZE, EL_TYPE_INTEGER,
      &f_cfg.common_options.resp_xml_parse_buffer_size},
    { UMS_CONFIG, USE_LOCATOR_TYPE_URI, EL_TYPE_BOOL,
      &f_cfg.common_options.use_locator_type_uri },

    /* CDS server config */
    { CDS_CONFIG, SERVICE_NAME, EL_TYPE_STRING,
      &f_cfg.cds_options.service_name[0] },
    { CDS_CONFIG, SERVICE_URI_DOMAIN, EL_TYPE_STRING,
      &f_cfg.cds_options.service_uri_domain[0] },
    { CDS_CONFIG, ST_VAR_PERIOD_MS, EL_TYPE_INTEGER,
      &f_cfg.cds_options.st_var_period_ms},
    { CDS_CONFIG, MAX_CONC_ASYNC_ACTION_REQ, EL_TYPE_INTEGER,
      &f_cfg.cds_options.max_conc_async_req},
    { CDS_CONFIG, MAX_RETURNED_ITEMS, EL_TYPE_INTEGER,
      &f_cfg.cds_options.max_returned_items },
    { CDS_CONFIG, MAX_OBJ_UPDATES_PER_REQ, EL_TYPE_INTEGER,
      &f_cfg.cds_options.max_obj_updates},
    { CDS_CONFIG, MAX_ACTION_ATTEMPTS, EL_TYPE_INTEGER,
      &f_cfg.cds_options.max_action_attempts},
    { CDS_CONFIG, UPDATE_DATA_MAX_UPDATES, EL_TYPE_INTEGER,
      &f_cfg.cds_options.max_ud_doc_updates },
    { CDS_CONFIG, UPDATE_DATA_MAX_UPDATE_SIZE, EL_TYPE_INTEGER,
      &f_cfg.cds_options.max_ud_doc_update_size },
    { CDS_CONFIG, ADD_SEARCHABLE_PROP, EL_TYPE_BOOL,
      &f_cfg.cds_options.add_searchable_prop},
    { CDS_CONFIG, ADD_CHILD_COUNT_PROP, EL_TYPE_BOOL,
      &f_cfg.cds_options.add_child_count_prop},

    /* SRS server config */
    { SRS_CONFIG, SERVICE_NAME, EL_TYPE_STRING,
      &f_cfg.srs_options.service_name[0] },
    { SRS_CONFIG, SERVICE_URI_DOMAIN, EL_TYPE_STRING,
      &f_cfg.srs_options.service_uri_domain[0] },
    { SRS_CONFIG, MAX_CONC_ASYNC_ACTION_REQ, EL_TYPE_INTEGER,
      &f_cfg.srs_options.max_conc_async_req},
    { SRS_CONFIG, MAX_RETURNED_ITEMS, EL_TYPE_INTEGER,
      &f_cfg.srs_options.max_returned_items },
    { SRS_CONFIG, MAX_ACTION_ATTEMPTS, EL_TYPE_INTEGER,
      &f_cfg.srs_options.max_action_attempts},
    { SRS_CONFIG, ACTION_RETRY_INTERVAL, EL_TYPE_INTEGER,
      &f_cfg.srs_options.action_retry_interval},
    { SRS_CONFIG, ST_VAR_PERIOD_MS, EL_TYPE_INTEGER,
      &f_cfg.srs_options.st_var_period_ms},
    { SRS_CONFIG, ENABLE_SRS_CONFILCTS, EL_TYPE_BOOL,
      &f_cfg.srs_options.enable_srs_confilcts},
};

SYSTEM_STATUS UMS_ReadConfiguration(const struct UMS_Configuration **cfg)
{
    SYSTEMCONFIG_HANDLE config_handle;
    SYSTEM_STATUS status = UMS_STATUS_OK;

#ifdef UMS_PRJ_USE_PROCESS_CFG
    char proc_name[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];
    uint32_t proc_name_len = sizeof(proc_name);
    /* <Setting Name>_<Process Name> */
    char proc_setting_name[UMS_CFG_MAX_STRING_LEN + 1 +
                            (int)SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];
#endif

    UMS_DECLARE_FN();

#ifdef UMS_PRJ_USE_PROCESS_CFG
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_GetProcessName(proc_name,
            &proc_name_len)))
    {
        proc_name[0] = '\0';
    }
#endif

    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile(f_ums_config_filename,
                                                   &config_handle)))
    {
        UMS_LOG_FATAL(("Config file not found"));
        status = UMS_STATUS_FAILED;
    }
    else
    {
        uint32_t string_len;
        char *c;
        size_t n;
        size_t n_elements = ARRAY_SIZE(f_ums_settings);

        for (n = 0u; ((n < n_elements) &&
                      (status == UMS_STATUS_OK)); n++)
        {
#ifdef UMS_PRJ_USE_PROCESS_CFG
            /* Create the setting name for the process specific settings */
            (void)snprintf(proc_setting_name, sizeof(proc_setting_name), "%s_%s",
                        f_ums_settings[n].setting_name, proc_name);
#endif

            switch (f_ums_settings[n].type)
            {
            case EL_TYPE_STRING:
                string_len = (uint32_t) UMS_CFG_MAX_STRING_LEN;

#ifdef UMS_PRJ_USE_PROCESS_CFG
                if (SYSTEMCONFIG_GetStringValue(config_handle,
                                                f_ums_settings[n].section_name,
                                                proc_setting_name,
                                                &string_len,
                                                f_ums_settings[n].value)
                    != SYSTEMCONFIG_STATUS_OK)
#endif
                {
                    if (SYSTEMCONFIG_GetStringValue(config_handle,
                                                    f_ums_settings[n].section_name,
                                                    f_ums_settings[n].setting_name,
                                                    &string_len,
                                                    f_ums_settings[n].value)
                        != SYSTEMCONFIG_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Setting not found - %s",
                                        f_ums_settings[n].setting_name));
                        status = UMS_STATUS_FAILED;
                    }
                }
                /* Ensure the string is Null terminated */
                c = f_ums_settings[n].value;
                c[UMS_CFG_MAX_STRING_LEN-1] = 0;
                break;

            case EL_TYPE_INTEGER:

#ifdef UMS_PRJ_USE_PROCESS_CFG
                if (SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                 f_ums_settings[n].section_name,
                                                 proc_setting_name,
                                                 f_ums_settings[n].value)
                    != SYSTEMCONFIG_STATUS_OK)
#endif
                {
                    if (SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     f_ums_settings[n].section_name,
                                                     f_ums_settings[n].setting_name,
                                                     f_ums_settings[n].value)
                        != SYSTEMCONFIG_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Setting not found - %s",
                                        f_ums_settings[n].setting_name));
                        status = UMS_STATUS_FAILED;
                    }
                }
                break;

            case EL_TYPE_BOOL:

#ifdef UMS_PRJ_USE_PROCESS_CFG
                if (SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                 f_ums_settings[n].section_name,
                                                 proc_setting_name,
                                                 f_ums_settings[n].value)
                    != SYSTEMCONFIG_STATUS_OK)
#endif
                {
                    if (SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     f_ums_settings[n].section_name,
                                                     f_ums_settings[n].setting_name,
                                                     f_ums_settings[n].value)
                        != SYSTEMCONFIG_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Setting not found - %s",
                                        f_ums_settings[n].setting_name));
                        status = UMS_STATUS_FAILED;
                    }
                }
                break;

            case EL_TYPE_UNDEF:
            case EL_TYPE_LAST_VALUE:
            default:
                status = UMS_STATUS_FAILED;
                break;
            }
        }

        *cfg = &f_cfg;

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            UMS_LOG_ERROR(("Config file not closed"));
            status = UMS_STATUS_FAILED;
        }
    }

    return status;
}

void UMS_SetConfiguration(const struct UMS_Configuration *cfg)
{
    f_cfg = *cfg;
}

const struct UMS_Configuration *UMS_GetConfiguration(void)
{
    return &f_cfg;
}

