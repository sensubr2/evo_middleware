/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           : cmcf-systemconfig-mock.c
*  Author              :
*  Originated          :
*
*  Description         : Mock Implementation of CMCF SYSTEMCONFIG
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include "systemconfig.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "cmcf-systemconfig-mock.h"
#include "iris-impl-test-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const char* f_p_op_mode_str = LIVE_OP_MODE_DEFAULT;
static uint32_t    f_steady_state_timer_val = IRIS_IMPL_TEST_STEADY_STATE_TIMER_DEFAULT;
static bool    f_def_tenantid = true;
static char    *f_tenantid = "efghi";
static char    *f_useragentid = "OSNIRIS/2.0 (NEWCO; HUMAXHDR1002S; BCM7356)";
static bool f_def_disable_iris_service=false;
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */



/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle)
{
    *handle = SYSTEMCONFIG_STATUS_OK;
    return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_Init()
{
    return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_Term()
{
    return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(  SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *buffer_len,
                                            char *buffer)
{
    if (strcmp(section, "TRACE_INFO") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "TEST_SEG") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWIPR!<>()") +1;
            snprintf(buffer,*buffer_len,"%s","AFEMWIPR!<>()");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "COMMON") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_TIME") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_LIVE") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_DATA") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "DAI_MPL_NS") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_PS") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_SYSINFO") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_NWM") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_HTTP") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "MPL_EXT_FS") == 0))
        {
           *buffer_len = (uint32_t)strlen("AFEMWI") +1;
            snprintf(buffer,*buffer_len,"%s","FEMWI");
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_MPL_LIVE") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "LIVE_OPERATION_MODE") == 0))
        {
           *buffer_len = (uint32_t) strlen(f_p_op_mode_str) + 1;
            snprintf(buffer, *buffer_len, "%s", f_p_op_mode_str);
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_SDK_CONFIG") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "IRIS_TEMP_STORAGE_PATH") == 0))
        {
           *buffer_len = (uint32_t)strlen("/tmp") +1;
            snprintf(buffer,*buffer_len,"%s","/tmp");
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IP") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "USERAGENTID") == 0))
        {
           *buffer_len = (uint32_t)strlen(f_useragentid) +1;
            snprintf(buffer,*buffer_len,"%s",f_useragentid);
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "DEV_TENANT") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "DEV_TENANTID") == 0))
        {
           *buffer_len = (uint32_t)strlen("kxddtl5a") +1;
            snprintf(buffer,*buffer_len,"%s","kxddtl5a");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "DEV_ENDPOINT_URL") == 0))
        {
           *buffer_len = (uint32_t)strlen("https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json") +1;
            snprintf(buffer,*buffer_len,"%s","https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json");
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "INTEGRATION_TENANT") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "INT_TENANTID") == 0))
        {
           *buffer_len = (uint32_t)strlen("ora90src") +1;
            snprintf(buffer,*buffer_len,"%s","ora90src");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "INT_ENDPOINT_URL") == 0))
        {
           *buffer_len = (uint32_t)strlen("https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json") +1;
            snprintf(buffer,*buffer_len,"%s","https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json");
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "PRODUCTION_TENANT") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "PROD_TENANTID") == 0))
        {
           *buffer_len = (uint32_t)strlen("osmwqc5f") +1;
            snprintf(buffer,*buffer_len,"%s","osmwqc5f");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "PROD_ENDPOINT_URL") == 0))
        {
           *buffer_len = (uint32_t)strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json") +1;
            snprintf(buffer,*buffer_len,"%s","https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json");
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "SIMULATION_TENANT") == 0)
    {
        if ((buffer !=NULL) && (strcmp(keyword, "SIM_TENANTID") == 0))
        {
           *buffer_len = (uint32_t)strlen("") +1;
            snprintf(buffer,*buffer_len,"%s","");
        }
        else if ((buffer !=NULL) && (strcmp(keyword, "SIM_ENDPOINT_URL") == 0))
        {
           *buffer_len = (uint32_t)strlen("https://iris-vast.iris.synamedia.com/vast_ad_simulator_new/json/discovery.json") +1;
            snprintf(buffer,*buffer_len,"%s","https://iris-vast.iris.synamedia.com/vast_ad_simulator_new/json/discovery.json");
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else
    {
        TEST_LOG_FATAL("SECTION '%s' not MOCKED !!!", section);
        return SYSTEMCONFIG_STATUS_NOT_OK;
    }

    return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value)
{
    if (strcmp(section, "MEM_INFO") == 0)
    {
        if (strcmp(keyword, "POOL_SIZE") == 0)
        {
          *value = 50*1024*1024;  //50MB
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if(strcmp(section, "IRIS_SDK_CONFIG") == 0)
    {
        if (strcmp(keyword, "LIVE_READ_INTERVAL_MS") == 0)
        {
            *value = 25;
        }
        else if (strcmp(keyword, "IRIS_DATA_ADSTORAGE_SIZE_IN_BYTES") == 0)
        {
            *value = 20*1024*1024;  //20MB
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "SWTSP") == 0)
    {
        if (strcmp(keyword, "TUNER_DMXOUT_SOURCE_POLL_TIMEOUT") == 0)
        {
            *value = 50;
        }
        else if (strcmp(keyword, "FILE_SOURCE_POLL_TIMEOUT") == 0)
        {
            *value = 100;
        }
        else if (strcmp(keyword, "PROC_UNTIL_AUDIO_PTS_DIFF") == 0)
        {
            *value = 14400;
        }
        else if (strcmp(keyword, "INITIAL_BUFFERING_PERIOD") == 0)
        {
            *value = 200;
        }
        else if (strcmp(keyword, "PROC_UNTIL_PTS_TOLERANCE") == 0)
        {
            *value = 180000;
        }
        else if (strcmp(keyword, "PROC_FROM_PTS_TOLERANCE") == 0)
        {
            *value = 450000;
        }
        else if (strcmp(keyword, "LIVE_PTS_RESTAMP_OFFSET") == 0)
        {
            *value = 150;
        }
        else if (strcmp(keyword, "AD_INJECTION_PACING_BUFFER_AHEAD_MS") == 0)
        {
            *value = 2000;
        }
        else if (strcmp(keyword, "AVOID_AD_INJECTION_PACING_BOF_MS") == 0)
        {
            *value = 0;
        }
        else if (strcmp(keyword, "AVOID_AD_INJECTION_PACING_EOF_MS") == 0)
        {
            *value = 0;
        }
        else if (strcmp(keyword, "MIN_THRESHOLD_LIMIT_IN_BUFFER") == 0)
        {
            *value = 0;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "TUNER_DEMUX_OUTPUT") == 0)
    {
        if (strcmp(keyword, "MaxDemuxOutputBufferSize188") == 0)
        {
            *value = 2068000;
        }
        else if (strcmp(keyword, "WriteThresholdPercentage") == 0)
        {
            *value = 50;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "DECODER_DEMUX_INPUT") == 0)
    {
        if (strcmp(keyword, "DemuxInputBufferMaxQueueSize") == 0)
        {
            *value = 16;
        }
        else if (strcmp(keyword, "LocalDemuxInputBufferSize188") == 0)
        {
            *value = 1128000;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "DAI_DEVICE_CONFIG") == 0)
    {
        if (strcmp(keyword, "CLOCK_USER_JITTER_IN_MS") == 0)
        {
            *value = 0;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_MPL_SCD") == 0)
    {
        if (strcmp(keyword, "IRIS_SCD_SERV_DEFAULT_PID") == 0)
        {
            *value = 100;
        }
        else if (strcmp(keyword, "IRIS_TMS_DEFAULT_PID") == 0)
        {
            *value = 480;
        }
        else if (strcmp(keyword, "IRIS_SCD_RESTART_TIMEOUT") == 0)
        {
            *value = 10000;
        }

        else if (strcmp(keyword, "IRIS_ESFILTER_BUFFER_SIZE") == 0)
        {
            *value = 10000;
        }
        else if (strcmp(keyword, "IRIS_USER_BUFFER_SIZE") == 0)
        {
            *value = 10000;
        }
        else if (strcmp(keyword, "PES_FILTER_READ_INTERVAL_MS") == 0)
        {
            *value = 100;
        }
        else if (strcmp(keyword, "IRIS_DMXOUTPUT_BUFFER_SIZE") == 0)
        {
            *value = 577536;
        }
        else if (strcmp(keyword, "MAX_BYTE_PER_READ") == 0)
        {
            *value = 0;
        }
        else if (strcmp(keyword, "SCD_SVC_FAIL_RETRY_DELAY") == 0)
        {
            *value = 1000;
        }
        else if (strcmp(keyword, "SCD_RECENT_FAIL_THRESHOLD") == 0)
        {
            *value = 3000;
        }
        else if (strcmp(keyword, "SCD_BOOT_IDLE_TIME_MS") == 0)
        {
            *value = 0;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_DAI_SERVICE") == 0)
    {
        if (strcmp(keyword, "SERVICE_LIST_SIZE") == 0)
        {
            *value = 30;
        }
        else if (strcmp(keyword, "TRANSPONDER_LIST_SIZE") == 0)
        {
            *value = 50;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_MPL_POOL_DATA") == 0)
    {
        if (strcmp(keyword, "IRIS_MPL_POOL_SIZE") == 0)
        {
            *value = 7680;
        }
        else if (strcmp(keyword, "IRIS_MPL_POOL_CHUNK_SIZE") == 0)
        {
            *value = 7680;
        }
        else if (strcmp(keyword, "IRIS_MPL_POOL_FLAGS") == 0)
        {
            *value = 0;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "SCD_XCON_MGR") == 0)
    {
        if (strcmp(keyword, "SCD_XCON_CONFIG_RUN_TIMEOUT") == 0)
        {
            *value = 1000;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "SCD_XCON_MGR_FIXED_SERVICE") == 0)
    {
        if (strcmp(keyword, "DEFAULT_SCD_SERVICE_PID") == 0)
        {
            *value = 0;
        }
        else if (strcmp(keyword, "SCD_ONID") == 0)
        {
            *value = 0;
        }
        else if (strcmp(keyword, "SCD_TSID") == 0)
        {
            *value = 0;
        }
        else if (strcmp(keyword, "SCD_SERVICE_ID") == 0)
        {
            *value = 0;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_MPL_LIVE") == 0)
    {
        if (strcmp(keyword, "STEADY_STATE_DELAY_TIMEOUT") == 0)
        {
            *value = f_steady_state_timer_val;
        }
        else if (strcmp(keyword, "IRIS_DYNAMIC_BIT_DISABLED_VALUE") == 0)
        {
            *value = 8191;
        }
        else if (strcmp(keyword, "IRIS_DYNAMIC_BIT_DEFAULT_VALUE") == 0)
        {
            *value = 12287 /*0x2FFF*/;
        }
        else if (strcmp(keyword, "IRIS_DYNAMIC_BIT_DELETE_VALUE") == 0)
        {
            *value = 8189;
        }
        else if (strcmp(keyword, "IRIS_DYNAMIC_BIT_ENABLED_VALUE") == 0)
        {
            *value = 100;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IP") == 0)
    {
        if (strcmp(keyword, "NIT_WAIT_TIMEOUT") == 0)
        {
            *value = 5;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else
    {
        TEST_LOG_FATAL("SECTION '%s' not MOCKED !!!", section);
        return SYSTEMCONFIG_STATUS_NOT_OK;
    }

    return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            bool *value)
{
    if (strcmp(section, "IRIS_SDK_CONFIG") == 0)
    {
        if (strcmp(keyword, "LIVE_USE_EXTERNAL_BUFFER") == 0)
        {
          *value = true;
        }
        else if(strcmp(keyword, "IRIS_DATA_PARTIAL_PROCESSING_SUPPORTED") == 0)
        {
          *value = true;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "SWTSP") == 0)
    {
        if (strcmp(keyword, "CLOCK_DRIFT_RECOVERY_NEEDED") == 0)
        {
            *value = false;
        }
        else if (strcmp(keyword, "ENABLE_LIVE_READER_RECOVERY") == 0)
        {
            *value = false;
        }
        else if (strcmp(keyword, "LIVE_PTS_RESTAMP_ENABLED") == 0)
        {
            *value = false;
        }
        else if (strcmp(keyword, "AD_INJECTION_PACING_ENABLED") == 0)
        {
            *value = false;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "DAI_DEVICE_CONFIG") == 0)
    {
        if (strcmp(keyword, "DAI_CONFIG_DESCRAMBLER_IN_PLAYBACK_CHAIN") == 0)
        {
            *value = true;
        }
        else if (strcmp(keyword, "DAI_CONFIG_PCR_BASELINE") == 0)
        {
            *value = false;
        }
        else if (strcmp(keyword, "DAI_AVOID_DOLBY_PLUS_CONFIG") == 0)
        {
            *value = true;
        }
        else if (strcmp(keyword, "DAI_CONFIG_DYNAMIC_BASELINE") == 0)
        {
            *value = true;
        }
        else if (strcmp(keyword, "DAI_CONFIG_AUDIO_DECODER_BASELINE") == 0)
        {
            *value = true;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_MPL_SCD") == 0)
    {
        if (strcmp(keyword, "IRIS_USE_DEFAULT_SCD_PID") == 0)
        {
            *value = false;
        }
        else if (strcmp(keyword, "IRIS_USE_DEFAULT_TMS_PID") == 0)
        {
            *value = false;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IRIS_MPL_LIVE") == 0)
    {
        if (strcmp(keyword, "IRIS_SERVICE_DISABLE_AS_DEFAULT") == 0)
        {
            *value = f_def_disable_iris_service;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }

    else if (strcmp(section, "SCD_XCON_MGR") == 0)
    {
        if (strcmp(keyword, "ENABLE_NULLCONS_BASED_SCD") == 0)
        {
            *value = true;
        }
        else if (strcmp(keyword, "ENABLE_RECORD_BASED_SCD") == 0)
        {
            *value = true;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "SCD_XCON_MGR_FIXED_SERVICE") == 0)
    {
        if (strcmp(keyword, "USE_SERVICE_INFO_FROM_CFG") == 0)
        {
            *value = false;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else if (strcmp(section, "IP") == 0)
    {
        if (strcmp(keyword, "USE_DEFAULT_TENANTID") == 0)
        {
            *value = f_def_tenantid;
        }
        else
        {
            TEST_LOG_FATAL("KEYWORD '%s' not MOCKED !!!", keyword);
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    }
    else
    {
        TEST_LOG_FATAL("SECTION '%s' not MOCKED !!!", section);
        return SYSTEMCONFIG_STATUS_NOT_OK;
    }

    return SYSTEMCONFIG_STATUS_OK;
}
/* ========================================================================= */
/*                         MOCK CONTROL FUNCTIONS                            */
/* ========================================================================= */

void IRIS_IMPL_TEST_SYSCFG_MOCK_SetLiveOpMode(const char* p_op_mode_str)
{
    if (p_op_mode_str)
    {
        f_p_op_mode_str = p_op_mode_str;
    }
    else
    {
        f_p_op_mode_str = LIVE_OP_MODE_DEFAULT;
    }
}

void IRIS_IMPL_TEST_SYSCFG_MOCK_SteadyStateTimerValue (uint32_t steady_state_timer_val)
{
    f_steady_state_timer_val = steady_state_timer_val;
}

void IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultTenantId(bool value,char *tenantid)
{
    f_def_tenantid = value;
    f_tenantid = tenantid;
}

void IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultDisableIrisService(bool value)
{
    f_def_disable_iris_service = value;
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

