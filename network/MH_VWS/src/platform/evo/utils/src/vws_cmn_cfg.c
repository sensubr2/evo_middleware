/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vws_cmn_cfg.c
 * Description : VWS configuration wrapper.
 */
#include <stddef.h>
#include <stdint.h>
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "vws_common.h"
#include "vws_cmn_cfg.h"
#include "vwss_diag.h"

#define SYSTEM_STATUS int

SYSTEM_STATUS VWS_CMN_ReadConfiguration(const char *filename,
                              const struct vws_cfg_element *elements,
                              size_t n_elements)
{
    SYSTEMCONFIG_HANDLE config_handle;
    SYSTEM_STATUS status = VWS_STATUS_OK;
    char proc_name[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];
    uint32_t proc_name_len = sizeof(proc_name);
    /* <Setting Name>_<Process Name> */
    char proc_setting_name[VWS_CFG_MAX_STRING_LEN + 1 +
                            (int)SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("filename [%s]",filename));
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_GetProcessName(proc_name,
            &proc_name_len)))
    {
        proc_name[0] = '\0';
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile(filename,
                                                   &config_handle)))
    {
        status = VWS_STATUS_FILE_NOT_FOUND;
    }
    else
    {
        uint32_t str_len;
        char *c;
        size_t n;

        for (n = 0u; ((n < n_elements) &&
                      (status == VWS_STATUS_OK)); n++)
        {
            /* Create the setting name for the process specific settings */
            (void)snprintf(proc_setting_name, sizeof(proc_setting_name), "%s_%s",
                        elements[n].setting_name, proc_name);

            switch (elements[n].type)
            {
            case VWS_CFG_EL_TYPE_STRING:
                str_len = (uint32_t) VWS_CFG_MAX_STRING_LEN;
                if (SYSTEMCONFIG_GetStringValue(config_handle,
                                                elements[n].section_name,
                                                proc_setting_name,
                                                &str_len,
                                                elements[n].value)
                    != SYSTEMCONFIG_STATUS_OK)
                {
                    if (SYSTEMCONFIG_GetStringValue(config_handle,
                                                    elements[n].section_name,
                                                    elements[n].setting_name,
                                                    &str_len,
                                                    elements[n].value)
                        != SYSTEMCONFIG_STATUS_OK)
                    {
                        status = VWS_STATUS_SETTING_NOT_FOUND;
                    }
                }
                c = elements[n].value;

                VWSS_LOG_INFO(("status [%d], strlen [%d], maxlen [%d]",status,str_len,VWS_CFG_MAX_STRING_LEN));
                if(VWS_STATUS_OK == status
                   && VWS_CFG_MAX_STRING_LEN <= str_len)
                {/*property length > max allowed string length.*/
                    status = VWS_STATUS_SETTING_VALUE_OVERFLOW;
                }
                /* Ensure the string is Null terminated */
                c[VWS_CFG_MAX_STRING_LEN-1] = 0;
                break;

            case VWS_CFG_EL_TYPE_INTEGER:
                if (SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                 elements[n].section_name,
                                                 proc_setting_name,
                                                 elements[n].value)
                    != SYSTEMCONFIG_STATUS_OK)
                {
                    if (SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     elements[n].section_name,
                                                     elements[n].setting_name,
                                                     elements[n].value)
                        != SYSTEMCONFIG_STATUS_OK)
                    {
                        status = VWS_STATUS_SETTING_NOT_FOUND;
                    }
                }
                break;

            case VWS_CFG_EL_TYPE_BOOL:
                if (SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                 elements[n].section_name,
                                                 proc_setting_name,
                                                 elements[n].value)
                    != SYSTEMCONFIG_STATUS_OK)
                {
                    if (SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     elements[n].section_name,
                                                     elements[n].setting_name,
                                                     elements[n].value)
                        != SYSTEMCONFIG_STATUS_OK)
                    {
                        status = VWS_STATUS_SETTING_NOT_FOUND;
                    }
                }
                break;

            case VWS_CFG_EL_TYPE_UNDEF:
            case VWS_CFG_EL_TYPE_LAST_VALUE:
            default:
                status = VWS_STATUS_FAILED;
                break;
            }
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            status = VWS_STATUS_FILE_NOT_CLOSED;
        }
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}
