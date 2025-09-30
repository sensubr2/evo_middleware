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
 * File :        vwss_cfg.c
 * Description : VWSS server configuration wrapper.
 */

#include<string.h>
 
#include "system_common.h"

#include "vws.h"
#include "vwss_private.h"
#include "vws_cmn_cfg.h"
#include "vwss_server.h"
#include "systemconfig.h"
#include "vwss_diag.h"
#include "vwss_cfg.h"

/* VWSS configuration file elements */

/** Configuration section for VWSS settings */
#define VWSS_CONFIG "VWSS_COMMON"

/** Static storage for configuration */
static struct vwss_sv_configuration f_cfg;

/** VWSSs configuration file */
static const char f_vwss_config_filename[] = "vwss.cfg";


/** VWSS Disk Quota */
#define VWSS_DISK_QUOTA "VWSS_DISK_QUOTA"

#define SUBSYSTEM_NAME_PREFS "PREFS"
#define SUBSYSTEM_NAME_BCCM "BCCM"
#define SUBSYSTEM_NAME_METADATA "METADATA"
#define SUBSYSTEM_NAME_MONITOR "MONITOR"
#define SUBSYSTEM_NAME_ALL  "ALL"
#define SUBSYSTEM_NAME_NONE "NONE"
#define SUBSYSTEM_NAME_MEDIA "MEDIA"


/** Array of all VWSSs configuration settings */
static const struct vws_cfg_element f_vwss_settings[] =
{
    { VWSS_CONFIG, VWSS_DISK_QUOTA, VWS_CFG_EL_TYPE_STRING, &f_cfg.vwss_disk_quota[0] },
};


SYSTEM_STATUS VWSS_SV_ReadConfiguration(const struct vwss_sv_configuration **cfg)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    if (VWS_CMN_ReadConfiguration(f_vwss_config_filename,
                                  &f_vwss_settings[0],
                                  ARRAY_SIZE(f_vwss_settings)) == VWS_STATUS_OK)
    {
        status = VWS_STATUS_OK;
    }

    *cfg = &f_cfg;

    return status;
}

SYSTEM_STATUS VWSS_SV_GetServerModeConfiguration(uint16_t *pVwsServerBmp)
{
   SYSTEM_STATUS status = VWS_STATUS_OK;

    *pVwsServerBmp = VWS_SERVER_MODULE_NONE;
   uint32_t included_subsystems_count = 0;
   const char included_subsystems_section[] = "vwss_included_subsystems";
   SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;

   VWSS_DECLARE_FN();

   VWSS_LOG_INFO(("READING INCLUDED SUBSYSTEMS"));

   if (SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile(f_vwss_config_filename,
                                                  &config_handle)))
    {
        status = VWS_STATUS_FILE_NOT_FOUND;
   
    
        status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                           included_subsystems_section,
                                           "vwss_included_subsystems_num",
                                           &included_subsystems_count);
        if (status != SYSTEMCONFIG_STATUS_OK) 
        {
            VWSS_LOG_INFO(("ERROR in reading vwsc_restful_paths_count from vws.cfg, status = %d", status));
        }
        else
        {
            VWSS_LOG_INFO(("READ number of included subsystems: %d", included_subsystems_count));
        }
    
            *pVwsServerBmp = VWS_SERVER_MODULE_NONE;
        if (included_subsystems_count > 0)
        {
            uint32_t i;
            char included_subsystem_key[80];
            char included_subsystem_name[VWSS_MAX_INCLUDED_SUBSYSTEM_NAME_LENGTH];

            for (i=0;i<included_subsystems_count; i++)
            {
                uint32_t included_subsystem_name_len = VWSS_MAX_INCLUDED_SUBSYSTEM_NAME_LENGTH;

                snprintf(included_subsystem_key, sizeof(included_subsystem_key), "vwss_included_subsystem_%u", i+1);
                if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                                       included_subsystems_section,
                                                                       included_subsystem_key,
                                                                       &included_subsystem_name_len,
                                                                       included_subsystem_name ))
                {
                    VWSS_LOG_ERROR(("ERROR in reading subsystem name index %d", i+1));
        }
        else
                {
                    if (strcmp(included_subsystem_name, SUBSYSTEM_NAME_BCCM) == 0)
        {
            *pVwsServerBmp |= VWS_SERVER_MODULE_BCCM;
                        VWSS_LOG_INFO(("Included subsystem BCCM"));
                    }
                    else if (strcmp(included_subsystem_name, SUBSYSTEM_NAME_PREFS) == 0)
                    {
                        *pVwsServerBmp |= VWS_SERVER_MODULE_PREFS;
                        VWSS_LOG_INFO(("Included subsystem PREFS"));
                    }
                    else if (strcmp(included_subsystem_name, SUBSYSTEM_NAME_METADATA) == 0)
                    {
                        *pVwsServerBmp |= VWS_SERVER_MODULE_MD;
                        VWSS_LOG_INFO(("Included subsystem METADATA"));
                    }
                    else if (strcmp(included_subsystem_name, SUBSYSTEM_NAME_MONITOR) == 0)
                    {
                        *pVwsServerBmp |=  VWS_SERVER_MODULE_MONITOR;
                        VWSS_LOG_INFO(("Included subsystem MONITOR"));
                    }
                    else if (strcmp(included_subsystem_name, SUBSYSTEM_NAME_MEDIA) == 0)
                    {
                        *pVwsServerBmp |= VWS_SERVER_MODULE_MEDIA;
                        VWSS_LOG_INFO(("Included subsystem MEDIA"));
                    }
                    else if (strcmp(included_subsystem_name, SUBSYSTEM_NAME_ALL) == 0)
                    {
                        *pVwsServerBmp |= VWS_SERVER_MODULE_ALL;
                        VWSS_LOG_INFO(("Included ALL SUBSYSTEMS!!"));
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Unknown included subsystem %s index %d", included_subsystem_name, i+1));
                    }
                }
        }
    }
    else
    {
        /* default is to enable all modules */
        *pVwsServerBmp = VWS_SERVER_MODULE_ALL;
            VWSS_LOG_ERROR(("Didn't find any included subsystems in the config file"));
        }
    }
    else
    {
        /* default is to enable all modules */
        *pVwsServerBmp = VWS_SERVER_MODULE_ALL;
        VWSS_LOG_ERROR(("Couldn't open congif file"));
    }

   if ( (config_handle != SYSTEMCONFIG_HANDLE_INVALID) && (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(config_handle) ) ) )
   {
       VWSS_LOG_ERROR(("Failed to close config file"));
   }

   return VWS_STATUS_OK;
}

const struct vwss_sv_configuration *VWSS_SV_GetConfiguration(void)
{
    return &f_cfg;
}

