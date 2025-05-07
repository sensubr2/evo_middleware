/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * vcdbusclient.cpp
 * ============================
 *
 * @Author - Abhay,Rajesh
 * @Created date - 24-07-2022
 *
 * @brief This file contains the vc task interfaces
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "ucos.h"
#include "memman.h"
#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "vcapi.h"
#include "vclog.h"
#ifdef ENABLE_MQTT_CLIENT_SUPPORT
#include "rnc_mqtt_interface.h"
#endif /*ENABLE_MQTT_CLIENT_SUPPORT */

/* Core specefic */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apidev.h"
#include "apidld.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Intermodule includes */
#include "svmdiags.h"

#include "vctask.h"
#include "vcvsk.h"
#include "vccommon.h"

/* NVRAM includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "appbase.h"
#include "dvbsim.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "dvbsim.h"
#include "blocked.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "parental.h"
#include "videoguard.h"
#include "data2ird.h"
#include "mgwclient.h"
#include "system.h"
#include "storage.h"

typedef struct
{
    SYSTEMITC_API_QUEUE vc_msgq_hndl;
    SYSTEMUTIL_THR_Thread_t vc_thread;
    SYSTEMUTIL_CTX_Context vc_context;
    MEMMAN_API_MemoryPoolHandle * vc_memoryPool;
}VCTASK_CONTEXT;

#define VCTASK_POOL_NAME_MAX_STR_LEN 32
/*Default memory pool/thread configuration if cfg missing */
#define VCTASK_DEFAULT_MEM_POOL_SIZE 204800 // 200KB
#define VCTASK_DEFAULT_MEM_POOL_FLAGS 0
#define VCTASK_DEFAULT_MEM_POOL_NAME "VCTASK"
#define VCTASK_DEFAULT_ERROR_DISPLAY_TIMEOUT 3000
#define VCTASK_DEFAULT_VOICE_LED_INDICATOR INDICATOR_USER_11
#define VCTASK_DEFAULT_AVS_AUDIO_SYNC_TIMEOUT 0
#define VCTASK_DEFAULT_MIC_ON_OFF_TONE_SYNC_TIMEOUT 0

static VC_STATUS VCCreateMemoryPoolAndContext(void);
static VC_STATUS VCTASKInitStateHandler(uint32_t event, void *payload);
static VC_STATUS VCTASKRunningStateHandler(uint32_t event, void *payload);
static void *VCTASKThread(void *pdata);
static SYSTEM_STATUS VCTASKGetConfigVal(uint32_t *pool_size, uint32_t *pool_flags, uint32_t *pool_name_len, char *pool_name);
static void VCTASKDbusServerThread(void);
static void VCTASKDbusClientThread(void);
static void VCTASKSDKDbusServerThread(void);
extern void *VcBusServerThreadRoutine(void *param);
extern void *VcDbusClientThread(void *param);
extern void *VcSdkDbusServerThread(void *param);
static void VC_CAStatusCallback(USHORT context_id, ULONG msgnumber);
static void VC_ProcessCAMsgNumber(ULONG msgnumber);
static DIAG_HANDLER_STATUS VC_DiagnosticHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER *diagnostic_parameter);

static VCTASK_STATE f_vctask_state = VCTASK_STATE_UNDEF;
static VCTASK_CONTEXT f_vctask_hndl = { 0, };
static uint32_t f_actionKey = 0;
static uint32_t f_mic_key = 0;
static uint32_t f_errorDisplayTimeout = 0;
static uint32_t f_voiceLedIndicator = 0;
static uint32_t f_avs_audio_sync_timeout = VCTASK_DEFAULT_AVS_AUDIO_SYNC_TIMEOUT;
static uint32_t f_mic_on_off_tone_sync_timeout = VCTASK_DEFAULT_MIC_ON_OFF_TONE_SYNC_TIMEOUT;
static uint8_t f_avsDBPath[MAX_AVS_DB_PATH_LEN] = {0};
static char f_mqttDBPath[MAX_AVS_DB_PATH_LEN] = {0};

static OS_EVENT *f_deleteDB_sync_sem = NULL;

VC_STATUS VC_Init(void)
{
    SYSTEM_STATUS sys_status;
    VC_STATUS vc_status = VC_STATUS_FAILED;
    VCTASK_MESSAGE vc_message = { 0 };

    VC_LOG_FN_ENTRY();

    if (f_vctask_state == VCTASK_STATE_UNDEF)
    {
        vc_status = VCCreateMemoryPoolAndContext();
        if (vc_status != VC_STATUS_SUCCESS)
        {
            VC_LOG_ERROR(("VCCreateMemoryPoolAndContext API Failed with status : %d", vc_status));
            sys_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            f_vctask_state = VCTASK_STATE_INITALIZE;
            sys_status = SYSTEMITC_API_PostEvent(&f_vctask_hndl.vc_msgq_hndl,
                (uintptr_t)(VCTASK_EVENT_INIT), &vc_message,
                sizeof(VCTASK_MESSAGE));

            if (sys_status != SYSTEMITC_OK)
            {
                VC_LOG_ERROR(("SYSTEMITC_API_PostEvent Failed : %d", sys_status));
            }

            f_deleteDB_sync_sem = OSSemCreate(0);
            if ( NULL == f_deleteDB_sync_sem)
            {
                VC_LOG_ERROR(("Failed to create sync semaphore for deleting the DB"));
                sys_status = SYSTEM_STATUS_NOT_OK;
            }
        }
    }

    VC_LOG_FN_EXIT();
    return sys_status;
}

/**@brief This function allocates static locations within memory pool.This is a NON-BLOCKING method. */
void *VC_AllocStaticP(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(f_vctask_hndl.vc_memoryPool, size);
}


/**@brief This function removes static locations within memory pool. This is a NON-BLOCKING method.
 *@return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE */
uint32_t VC_CHK_MEMPOOL_PRINT()
{
    uint32_t i_mem_free_lvl = 0U;
    i_mem_free_lvl = MEMMAN_API_GetMemorySizeP(f_vctask_hndl.vc_memoryPool, MEMMAN_API_MemInfoPoolFreeSize);     \
    return i_mem_free_lvl;
}

/**@brief This function removes static locations within memory pool. This is a NON-BLOCKING method.
 *@return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE */
SYSTEM_STATUS VC_FreeStaticP(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_vctask_hndl.vc_memoryPool, ptr);
}

static SYSTEM_STATUS VCTASKGetConfigVal(uint32_t *pool_size, uint32_t *pool_flags, uint32_t *pool_name_len, char *pool_name)
{
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t maxDBPathLen = MAX_AVS_DB_PATH_LEN-1;
    VC_LOG_FN_ENTRY();

    sys_status = SYSTEMCONFIG_OpenFile(VC_CFG_FILE_NAME, &cfg_file_handle);
    if (sys_status == SYSTEMCONFIG_STATUS_OK)
    {
        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "VCTASK_MEMMAN_SECTION", "VCTASK_MEM_POOL_SIZE", pool_size);
        /*if not in configuration, load default value */
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get VCTASK_MEM_POOL_SIZE : Errno %d ", sys_status));
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed..... set Default value"));
            *pool_size = VCTASK_DEFAULT_MEM_POOL_SIZE;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "VCTASK_MEMMAN_SECTION", "VCTASK_MEM_POOL_FLAGS", pool_flags);

        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get VCTASK_MEM_POOL_FLAGS : Errno %d ", sys_status));
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed..... set Default value"));
            *pool_flags = VCTASK_DEFAULT_MEM_POOL_FLAGS;
        }

        sys_status = SYSTEMCONFIG_GetStringValue(cfg_file_handle, "VCTASK_MEMMAN_SECTION", "VCTASK_MEM_POOL_NAME", pool_name_len, pool_name);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed to get VCTASK_MEM_POOL_NAME : Errno %d ", sys_status));
            VC_LOG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed..... set Default value"));
            sprintf(pool_name, "%s", VCTASK_DEFAULT_MEM_POOL_NAME);
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "CLIENT_VC_COMMON_CONFIG", "ACTION_KEY", &f_actionKey);

        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get ACTION_KEY : Errno %d ", sys_status));
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "CLIENT_VC_COMMON_CONFIG", "MIC_KEY", &f_mic_key);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            f_mic_key = 0;
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get MIC_KEY : Errno %d ", sys_status));
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "CLIENT_VC_COMMON_CONFIG", "ERROR_DISPLAY_TIMEOUT", &f_errorDisplayTimeout);

        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get ACTION_KEY : Errno %d ", sys_status));
            f_errorDisplayTimeout = VCTASK_DEFAULT_ERROR_DISPLAY_TIMEOUT;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "CLIENT_VC_COMMON_CONFIG", "VOICE_LED_INDICATOR", &f_voiceLedIndicator);

        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get VOICE_LED_INDICATOR : Errno %d ", sys_status));
            f_voiceLedIndicator = VCTASK_DEFAULT_VOICE_LED_INDICATOR;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "CLIENT_VC_COMMON_CONFIG", "AVS_AUDIO_SYNC_TIMEOUT", &f_avs_audio_sync_timeout);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get AVS_AUDIO_SYNC_TIMEOUT : Errno %d ", sys_status));
            f_avs_audio_sync_timeout = VCTASK_DEFAULT_AVS_AUDIO_SYNC_TIMEOUT;
        }

        sys_status = SYSTEMCONFIG_GetStringValue(cfg_file_handle, "CLIENT_VC_COMMON_CONFIG", "AVS_DB_PATH", &maxDBPathLen, &f_avsDBPath);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            snprintf(f_avsDBPath, MAX_AVS_DB_PATH_LEN-1, "%s", DEFAULT_AVS_DB_PATH);
            VC_LOG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed to get AVS_DB_PATH : Errno %d ", sys_status));
            VC_LOG_ERROR(("SYSTEMCONFIG_GetStringValue() AVS DB PATH %s", f_avsDBPath));
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle, "CLIENT_VC_COMMON_CONFIG", "MIC_ON_OFF_TONE_SYNC_TIMEOUT", &f_mic_on_off_tone_sync_timeout);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get MIC_ON_OFF_TONE_SYNC_TIMEOUT : Errno %d ", sys_status));
            f_mic_on_off_tone_sync_timeout = VCTASK_DEFAULT_MIC_ON_OFF_TONE_SYNC_TIMEOUT;
        }

        (void) SYSTEMCONFIG_CloseFile(cfg_file_handle);
    }
    else
    {
        *pool_size = VCTASK_DEFAULT_MEM_POOL_SIZE;
        *pool_flags = VCTASK_DEFAULT_MEM_POOL_FLAGS;
        sprintf(pool_name, "%s", VCTASK_DEFAULT_MEM_POOL_NAME);
        f_errorDisplayTimeout = VCTASK_DEFAULT_ERROR_DISPLAY_TIMEOUT;
        f_avs_audio_sync_timeout = VCTASK_DEFAULT_AVS_AUDIO_SYNC_TIMEOUT;
        f_mic_on_off_tone_sync_timeout = VCTASK_DEFAULT_MIC_ON_OFF_TONE_SYNC_TIMEOUT;
        VC_LOG_ERROR(("SYSTEMCONFIG_OpenFile() Failed to open configuration file : Errno 0x%x ", sys_status));
    }

    sys_status = SYSTEMCONFIG_OpenFile(RNC_CFG_FILE_NAME, &cfg_file_handle);
    if (sys_status == SYSTEMCONFIG_STATUS_OK)
    {

        sys_status = SYSTEMCONFIG_GetStringValue(cfg_file_handle, "MQTT_CONFIGURATION", "MQTT_CERT_PATH", &maxDBPathLen, &f_mqttDBPath);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            snprintf(f_mqttDBPath, MAX_AVS_DB_PATH_LEN-1, "%s", DEFAULT_MQTT_DB_PATH);
            VC_LOG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed to get MQTT_DB_PATH : Errno %d ", sys_status));
            VC_LOG_ERROR(("SYSTEMCONFIG_GetStringValue() MQTT DB PATH %s", f_mqttDBPath));
        }

        (void) SYSTEMCONFIG_CloseFile(cfg_file_handle);
    }

    VC_LOG_FN_EXIT();

    return sys_status;

}

uint32_t VCGetErrorDisplayTimeout(void)
{
    return f_errorDisplayTimeout;
}

uint32_t VCGetAudioSyncTimeout(void)
{
    return f_avs_audio_sync_timeout;
}

uint32_t VCGetMicOnOffToneSyncTimeout(void)
{
    return f_mic_on_off_tone_sync_timeout;
}

/**
 * @brief  VCGetAVSDBPath - provides the AVS Database path
 * @param  dbPath - pointer to database path
 * @return None
 */
void VCGetAVSDBPath(uint8_t** dbPathPtr)
{
    if (dbPathPtr != NULL)
    {
        *dbPathPtr  = &f_avsDBPath[0];
    }
}

/**
 * @brief  VCGetMqttDBPath - provides the MQTT Database path
 * @param  dbPath - pointer to database path
 * @return None
 */
void VCGetMqttDBPath(char ** dbPathPtr)
{
    if (dbPathPtr != NULL)
    {
        *dbPathPtr  = &f_mqttDBPath[0];
    }
}

static VC_STATUS VCCreateMemoryPoolAndContext()
{
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;
    VC_STATUS vc_status = VC_STATUS_SUCCESS;
    uint32_t pool_size = 0;
    uint32_t pool_flags = 0;
    uint32_t pool_name_len = VCTASK_POOL_NAME_MAX_STR_LEN;
    char pool_name[VCTASK_POOL_NAME_MAX_STR_LEN] = { 0 };

    VC_LOG_FN_ENTRY();
    sys_status = MEMMAN_API_Init();

    if (sys_status == MEMMAN_API_STATUS_OK)
    {
        sys_status = VCTASKGetConfigVal(&pool_size, &pool_flags, &pool_name_len, (char*) pool_name);

        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            VC_LOG_ERROR(("VCTASKGetConfigVal Failed with[%d]. Initialized with with default values", sys_status));
        }

        VC_LOG_INFO1(("VCTASK_DEFAULT_MEM_POOL_SIZE : %d ", pool_size));
        VC_LOG_INFO1(("VCTASK_DEFAULT_MEM_POOL_FLAGS : %d ", pool_flags));
        VC_LOG_INFO1(("VCTASK_DEFAULT_MEM_POOL_NAME : %s ", pool_name));
        /*Create the context */
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolCreateP(&f_vctask_hndl.vc_memoryPool,
                pool_name,
                pool_flags,
                NULL,
                (size_t) pool_size,
                (uint32_t) MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                0 U)))
        {
            VC_LOG_ERROR(("MEMMAN_API_MemoryPoolCreateP API Failed"));
            vc_status = VC_STATUS_FAILED;
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&f_vctask_hndl.vc_context,
                VC_AllocStaticP,
                VC_FreeStaticP,
                NULL,
                NULL))
        {
            VC_LOG_ERROR(("Error in SYSTEMUTIL_CTX_ContextCreate"));
            vc_status = VC_STATUS_FAILED;
        }
        else
        {
            sys_status = SYSTEMITC_API_Init();
            if (sys_status != SYSTEMITC_OK)
            {
                VC_LOG_ERROR(("SYSTEMITC_API_Init Failed : %d", sys_status));
                vc_status = VC_STATUS_FAILED;
            }
            else
            {
                /*Create message queue and thread context */
                sys_status = SYSTEMITC_API_CreateEventQueue(&f_vctask_hndl.vc_msgq_hndl);
                if (sys_status != SYSTEMITC_OK)
                {
                    VC_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue: Failed : %d", sys_status));
                    vc_status = VC_STATUS_FAILED;
                }
                else
                {
                    sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_vctask_hndl.vc_thread,
                        VC_CFG_FILE_NAME,
                        VC_TASK_CONTEXT_THREAD_NAME);

                    if (SYSTEMUTIL_STATUS_OK != sys_status)
                    {
                        VC_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile Failed : %d", sys_status));

                        /*set default value */
                        f_vctask_hndl.vc_thread.stacksize = VC_CONTEXT_STACK_SIZE;
                        f_vctask_hndl.vc_thread.prio = VC_CONTEXT_PRIORITY;
                    }

                    VC_LOG_INFO1(("SYSTEMUTIL_THR_SetStack: stacksize[%d] priority[%d]", f_vctask_hndl.vc_thread.stacksize, f_vctask_hndl.vc_thread.prio));
                    sys_status = SYSTEMUTIL_THR_Create(&f_vctask_hndl.vc_thread,
                        VC_TASK_CONTEXT_THREAD_NAME,
                        VCTASKThread,
                        NULL,
                        NULL);
                    if (SYSTEMUTIL_STATUS_OK != sys_status)
                    {
                        VC_LOG_ERROR(("SYSTEMUTIL_THR_Create Failed : %d", sys_status));
                        vc_status = VC_STATUS_FAILED;
                    }
                    else
                    {
                        vc_status = VC_STATUS_SUCCESS;
                    }
                }
            }
        }
    }
    else
    {
        VC_LOG_ERROR(("MEMMAN_API_Init Failed : %d ", sys_status));
        vc_status = VC_STATUS_FAILED;
    }
    VC_LOG_FN_EXIT();
    return vc_status;
}

static void VC_CAStatusCallback( USHORT context_id, ULONG msgnumber)
{
    char ca_txt_message[APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE] = {0};

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("msgnumber :%d", msgnumber));
    VC_ProcessCAMsgNumber(msgnumber);
    VC_LOG_FN_EXIT();
    return;
}
static void VC_ProcessCAMsgNumber(ULONG msgnumber)
{
    VC_LOG_FN_ENTRY();

    if ((msgnumber == APP_CA_MSG_INSERT_CARD) ||
        (msgnumber == APP_CA_MSG_CARD_INVALID) ||
        (msgnumber == APP_CA_MSG_CARD_NOT_AUTHORISED) ||
        (msgnumber == APP_CA_MSG_SECURITY_PROBLEM)  ||
        (msgnumber == APP_CA_MSG_WRONG_VIEWING_CARD) ||
        (msgnumber == APP_CA_MSG_SPECIAL)||
        (msgnumber == APP_CA_MSG_WRONG_CARD_TYPE))
    {
        VC_HandleCAStatus(CA_ERROR_OCCURED);
    }
    else if (msgnumber == APP_CA_MSG_CLEAR)
    {
        VC_HandleCAStatus(CA_ERROR_CLEARED);
    }
    else
    {
        VC_LOG_ERROR((" Ignore CA OSD notification for msgnumber %d", msgnumber));
    }

    VC_LOG_FN_EXIT();
    return;
}

static VC_STATUS VCTASKInitStateHandler(uint32_t event, void *payload)
{
    VC_STATUS vc_status = VC_STATUS_SUCCESS;
    ULONG ca_msg_num = APP_CA_MSG_UNKNOWN;

    VC_LOG_FN_ENTRY();
    payload = payload;

    switch (event)
    {
        case VCTASK_STATE_INITALIZE:
            VCTASKDbusServerThread();
            VC_LOG_INFO1(("VCTASKInitStateHandler: VCTASKDbusServerThread Done!!!"));

            VCTASKDbusClientThread();
            VC_LOG_INFO1(("VCTASKInitStateHandler: VCTASKDbusClientThread Done!!!"));

            VCTASKSDKDbusServerThread();
            VC_LOG_INFO1(("VCTASKInitStateHandler: VCTASKSDKDbusServerThread Done!!!"));
            #ifdef ENABLE_MQTT_CLIENT_SUPPORT
            /*TODO: Once VSK enablement is implemented in VC, this registration will be
            called only after enabling the VSK.
            Register for MQTT notification callback */
            VCVSKRegisterWithRNC();
            VC_LOG_INFO1(("VCTASKInitStateHandler: VCVSKRegisterWithRNC Done!!!"));
            #endif /*ENABLE_MQTT_CLIENT_SUPPORT */

            /*On VC init, first time fetch the current CA status and then register callback to get the CA status whenever there is any update.
            During init, incase AppEngine::videoguard part is up and running before VC call back registration is completed, VC will miss
            CA status notification from AppEngine which will result in card status not getting CLEARED in VC part.*/
            if(ENGAPIGetCardProblemCAMsgNumber(&ca_msg_num) == OK)
            {
                if(ca_msg_num != APP_CA_MSG_UNKNOWN)
                {
                    VC_LOG_INFO1(("VCTASKInitStateHandler: ca_msg_num = %d",ca_msg_num));
                    VC_ProcessCAMsgNumber(ca_msg_num);
                }
            }
            /****Register callback to Videoguard for CA notifications ****/
            ENGAPIVideoguardRegisterVCCAStatusHandler(VC_CAStatusCallback);
            VC_LOG_INFO1(("VCTASKInitStateHandler: ENGAPIVideoguardRegisterVCCAStatusHandler Done!!!"));

            /****Register callback to get diagnostics ****/
            SVM_RegisterDiagnosticHandler(VC_DiagnosticHandler);

            f_vctask_state = VCTASK_STATE_RUNNING;
            break;

        default:
            VC_LOG_ERROR(("VCTASKInitStateHandler: Unhandled Event[%d] in this state", event));
            break;
    }

    VC_LOG_FN_EXIT();

    return vc_status;
}

static VC_STATUS VCTASKRunningStateHandler(uint32_t event, void *payload)
{
    VC_STATUS vc_status = VC_STATUS_SUCCESS;
    VCTASK_MESSAGE * vc_message;
    char respString[VC_MAX_CMD_RESPONSE_STRING];

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("VCTASKRunningStateHandler: Got event %d!!!",event));
    switch(event)
    {
        case VCTASK_EVENT_VSK_NOTIFICATION:
            VC_LOG_INFO1(("VCTASKRunningStateHandler: Got VCTASK_EVENT_VSK_NOTIFICATION!!!"));
            VCVSKHandleMQTTNotification(payload);
            break;
        case VCTASK_EVENT_AVS_NOTIFICATION:
            vc_message = (VCTASK_MESSAGE*) payload;
            VC_LOG_INFO1(("VCTASKRunningStateHandler: Got VCTASK_EVENT_AVS_NOTIFICATION!!!"));
            if (vc_message)
            {
                if (vc_message->payload != NULL)
                {
                    VC_LOG_INFO1(("VCTASKRunningStateHandler:   Payload %s", vc_message->payload));
                    VC_HandleAVSNotification((char*)vc_message->payload);
                    VC_FreeStaticP(vc_message->payload);
                }
                else
                {
                    VC_LOG_ERROR(("VCTASKRunningStateHandler:   vc_message payload is NULL"));
                }
            }
            else
            {
                VC_LOG_ERROR(("VCTASKRunningStateHandler:   vc_message is NULL"));
            }
            break;
        case VCTASK_EVENT_CLIENT_REQUEST:
            vc_message = (VCTASK_MESSAGE*) payload;
            VC_LOG_INFO1(("VCTASKRunningStateHandler: Got VCTASK_EVENT_CLIENT_REQUEST!!!"));
            if (vc_message)
            {
                if (vc_message->payload != NULL)
                {
                    VC_LOG_INFO1(("VCTASKRunningStateHandler:   Payload %s", vc_message->payload));
                    VC_HandleClientRequest((char *)vc_message->payload,respString);
                    VC_FreeStaticP(vc_message->payload);
                }
            }
            break;
        case VCTASK_EVENT_VSK_ENABLE_HTTP_RESPONSE:
            VCVSKHandleHTTPResponse(payload);
            break;

        case VCTASK_EVENT_KEY_NOTIFICATION:
            vc_message = (VCTASK_MESSAGE*) payload;
            VC_LOG_INFO1(("VCTASKRunningStateHandler: Got VCTASK_EVENT_KEY_NOTIFICATION!!!"));

            if (vc_message)
            {
                if (vc_message->payload != NULL)
                {
                    VC_HandleKeyEvent((PL_KEY_HCI*)vc_message->payload);
                    VC_FreeStaticP(vc_message->payload);
                }
            }
            break;
        case VCTASK_EVENT_VSK_ENABLE_HANDLE_TIMER:
            VCVSKHandleTimerCallback(payload);
            break;

        case VCTASK_EVENT_MESSAGE_DISPLAY_TIMER:
            VC_HandleMsgDisplayTimerExpiry(payload);
            break;

        case VCTASK_EVENT_REQUEST_AUDIO_SYNC_TIMER:
            VC_HandleRequestAudioSyncTimerExpiry(payload);
            break;

        case VCTASK_EVENT_DELAYED_NOTIFICATION_TIMER:
            VC_HandleDelayedNotificationTimerExpiry(payload);
            break;

        case VCTASK_EVENT_SHIM_NOTIFICATION:
            vc_message = (VCTASK_MESSAGE *) payload;
            VC_LOG_INFO1(("VCTASKRunningStateHandler: Got VCTASK_EVENT_SHIM_NOTIFICATION!!!"));
            if ((NULL != vc_message) && (NULL != vc_message->payload))
            {
                VC_HandleSHIMNotification(vc_message->payload);
            }
            break;

        default:
            VC_LOG_ERROR(("VCTASKRunningStateHandler: Unhandled Event[%d] in this state", event));
            break;
    }

    VC_LOG_FN_EXIT();

    return vc_status;
}

static void *VCTASKThread(void *pdata)
{
    bool isRunning = true;
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uintptr_t event = 0;
    size_t pl_size = 0;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = { 0 };
    uint32_t ret_val = 0;

    VC_LOG_FN_ENTRY();

    while (isRunning)
    {
        VC_LOG_INFO1(("VCTASKThread: Waiting for message"));

        status = SYSTEMITC_API_PendEvent(&f_vctask_hndl.vc_msgq_hndl, SYSTEMITC_API_PEND_FOREVER);

        if (status != SYSTEMITC_OK)
        {
            VC_LOG_ERROR(("SYSTEMITC_API_PendEvent return error : %d ", status));
            continue;
        }

        VC_LOG_INFO1(("VCTASKThread: Got message"));
        pl_size = (uint32_t) SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        status = SYSTEMITC_API_ReadEvent(&f_vctask_hndl.vc_msgq_hndl, &event,
            (uint8_t*) pl, &pl_size);
        if (status != SYSTEMITC_OK)
        {
            VC_LOG_ERROR(("VCTASKThread ReadEvent Failed : %d", status));
            continue;
        }

        switch (f_vctask_state)
        {
            case VCTASK_STATE_INITALIZE:
                VCTASKInitStateHandler((uint32_t) event, (uint8_t*) pl);
                break;

            case VCTASK_STATE_RUNNING:
                VCTASKRunningStateHandler((uint32_t) event, (uint8_t*) pl);
                break;
            default:
                VC_LOG_ERROR(("VCTASKThread Wrong State : %d", f_vctask_state));
                break;
        }
    }

    SYSTEMUTIL_THR_Exit((void*) &ret_val);
    VC_LOG_FN_EXIT();
    return 0;
}

static void VCTASKDbusServerThread()
{
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;
    static VCTASK_CONTEXT vc_dbus_server_hndl;

    VC_LOG_FN_ENTRY();

    sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&vc_dbus_server_hndl.vc_thread,
        VC_CFG_FILE_NAME,
        VC_SER_CONTEXT_THREAD_NAME);

    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        VC_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile Failed[%d]", sys_status));

        /*set default value */
        vc_dbus_server_hndl.vc_thread.stacksize = VC_CONTEXT_STACK_SIZE;
        vc_dbus_server_hndl.vc_thread.prio = VC_CONTEXT_PRIORITY;
    }

    VC_LOG_INFO1(("SYSTEMUTIL_THR_SetStack: stacksize[%d] priority[%d]", vc_dbus_server_hndl.vc_thread.stacksize, vc_dbus_server_hndl.vc_thread.prio));

    sys_status = SYSTEMUTIL_THR_Create(&vc_dbus_server_hndl.vc_thread,
        VC_SER_CONTEXT_THREAD_NAME,
        VcBusServerThreadRoutine,
        NULL,
        NULL);
    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        VC_LOG_ERROR(("VCTASKDbusServerThread: SYSTEMUTIL_THR_Create Failed[%d]", sys_status));
    }
    else
    {
        VC_LOG_INFO1(("VCTASKDbusServerThread: SYSTEMUTIL_THR_Create: Success"));
    }

    VC_LOG_FN_EXIT();
}

static void VCTASKDbusClientThread()
{
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;
    static VCTASK_CONTEXT vc_dbus_client_hndl;

    VC_LOG_FN_ENTRY();

    sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&vc_dbus_client_hndl.vc_thread,
        VC_CFG_FILE_NAME,
        VC_CLI_CONTEXT_THREAD_NAME);

    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        VC_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile Failed[%d]", sys_status));

        /*set default value */
        vc_dbus_client_hndl.vc_thread.stacksize = VC_CONTEXT_STACK_SIZE;
        vc_dbus_client_hndl.vc_thread.prio = VC_CONTEXT_PRIORITY;
    }

    VC_LOG_INFO1(("SYSTEMUTIL_THR_SetStack: stacksize[%d] priority[%d]", vc_dbus_client_hndl.vc_thread.stacksize, vc_dbus_client_hndl.vc_thread.prio));

    sys_status = SYSTEMUTIL_THR_Create(&vc_dbus_client_hndl.vc_thread,
        VC_CLI_CONTEXT_THREAD_NAME,
        VcDbusClientThread,
        NULL,
        NULL);
    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        VC_LOG_ERROR(("VCTASKDbusClientThread: SYSTEMUTIL_THR_Create Failed[%d]", sys_status));
    }
    else
    {
        VC_LOG_INFO1(("VCTASKDbusClientThread: SYSTEMUTIL_THR_Create: Success"));
    }

    VC_LOG_FN_EXIT();
}

static void VCTASKSDKDbusServerThread()
{
    SYSTEM_STATUS sys_status = SYSTEMCONFIG_STATUS_OK;
    static VCTASK_CONTEXT vc_sdk_dbus_server_hndl;

    VC_LOG_FN_ENTRY();

    sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&vc_sdk_dbus_server_hndl.vc_thread,
        VC_CFG_FILE_NAME,
        VC_SDK_SER_CONTEXT_THREAD_NAME);

    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        VC_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile Failed[%d]", sys_status));

        /*set default value */
        vc_sdk_dbus_server_hndl.vc_thread.stacksize = VC_CONTEXT_STACK_SIZE;
        vc_sdk_dbus_server_hndl.vc_thread.prio = VC_CONTEXT_PRIORITY;
    }

    VC_LOG_INFO1(("SYSTEMUTIL_THR_SetStack: stacksize[%d] priority[%d]", vc_sdk_dbus_server_hndl.vc_thread.stacksize, vc_sdk_dbus_server_hndl.vc_thread.prio));

    sys_status = SYSTEMUTIL_THR_Create(&vc_sdk_dbus_server_hndl.vc_thread,
        VC_SDK_SER_CONTEXT_THREAD_NAME,
        VcSdkDbusServerThread,
        NULL,
        NULL);
    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        VC_LOG_ERROR(("VCTASKSDKDbusServerThread: SYSTEMUTIL_THR_Create Failed[%d]", sys_status));
    }
    else
    {
        VC_LOG_INFO1(("VCTASKSDKDbusServerThread: SYSTEMUTIL_THR_Create: Success"));
    }

    VC_LOG_FN_EXIT();
}


VC_STATUS VC_PostMsgToVCTask(uintptr_t vc_event, VCTASK_MESSAGE *vctask_msg)
{
    SYSTEM_STATUS sys_status;
    VC_STATUS vc_status = VC_STATUS_FAILED;

    VC_LOG_FN_ENTRY();

    if ((vc_event != VCTASK_EVENT_UNDEF) && (vctask_msg != NULL))
    {
        sys_status = SYSTEMITC_API_PostEvent(&f_vctask_hndl.vc_msgq_hndl,
            vc_event,
            vctask_msg,
            sizeof(VCTASK_MESSAGE));

        if (sys_status != SYSTEMITC_OK)
        {
            VC_LOG_ERROR(("SYSTEMITC_API_PostEvent Failed : %d", sys_status));
        }
        else
        {
            VC_LOG_INFO1(("SYSTEMITC_API_PostEvent Success"));
            vc_status = VC_STATUS_SUCCESS;
        }
    }

    VC_LOG_FN_EXIT();
    return vc_status;
}

VC_STATUS VC_GetActionKeyVal(uint32_t* actionKey)
{
    VC_STATUS status = VC_STATUS_FAILED;

    if (f_actionKey != 0)
    {
        *actionKey = f_actionKey;
        status = VC_STATUS_SUCCESS;
    }
    return status;
}

VC_STATUS VC_GetMicKeyVal(uint32_t *mic_key)
{
    VC_STATUS status = VC_STATUS_FAILED;

    if (f_mic_key != 0)
    {
        *mic_key = f_mic_key;
        status = VC_STATUS_SUCCESS;
    }
    return status;
}

VC_STATUS VC_GetVoiceLedIndicatorVal(uint32_t* ledIndicator)
{
    VC_STATUS status = VC_STATUS_FAILED;

    if (f_voiceLedIndicator != 0)
    {
        *ledIndicator = f_voiceLedIndicator;
        status = VC_STATUS_SUCCESS;
    }
    return status;
}


/**
 *@brief  Callback to notify databse deleted status
 *@param -None
 *@return None
 */
void VC_DBDeletedCb(void)
{
    VC_LOG_FN_ENTRY();

    if (NULL != f_deleteDB_sync_sem)
    {

        /************************************************
            Allow the Factory reset process to continue
            since the Database deletion is completed
        ************************************************/
        if(OS_NO_ERR == OSSemPost(f_deleteDB_sync_sem))
        {
            VC_LOG_INFO1(("OSSemPost() Sucess "));
        }
        else
        {
            VC_LOG_ERROR(("OSSemPost() Failed "));
        }
    }

    VC_LOG_FN_EXIT();
}

/**
 *@brief  Wrapper for the handling required in VC for factory reset
 *@param -None
 *@return None
 */
void VC_HandleFactoryResetEventWrapper(void)
{
    UBYTE sem_err = OS_NO_ERR;

    VC_LOG_FN_ENTRY();

    VC_HandleFactoryReset();

    if (NULL != f_deleteDB_sync_sem)
    {
        /************************************************
            Wait for the DB files to be deleted
        ************************************************/
        OSSemPend(f_deleteDB_sync_sem, VC_DELETEDB_RESPONSE_TIMEOUT, &sem_err);

        if (OS_NO_ERR == sem_err)
        {
            VC_LOG_INFO1(("OSSemPend() Sucess "));
        }
        else
        {
            VC_LOG_ERROR(("OSSemPend() Failed"));
        }
    }

    VC_LOG_FN_EXIT();
}

void VC_HandleKeyEventWrapper(PL_KEY_HCI* pl_key_hci)
{
    VCTASK_MESSAGE vc_message = { 0 };
    uintptr_t vc_event = VCTASK_EVENT_KEY_NOTIFICATION;
    uint32_t len = sizeof(PL_KEY_HCI);
    VC_STATUS vc_status = VC_STATUS_FAILED;

    VC_LOG_FN_ENTRY();

    vc_message.payload = (uint32_t*) VC_AllocStaticP(len);

    if (vc_message.payload != NULL)
    {

#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memset_s(vc_message.payload, (size_t)len, 0, (size_t) len);
            memcpy_s((void*)vc_message.payload, (size_t)len, (const void *)pl_key_hci, (size_t)len);
#else
            memset(vc_message.payload, 0, (size_t) len);
            memcpy((void*) vc_message.payload, (const void *)pl_key_hci, (size_t) len);
#endif
        if((pl_key_hci->key_state == KEY_UP) || (pl_key_hci->key_state == KEY_DOWN))
        {
            vc_status = VC_PostMsgToVCTask(vc_event, &vc_message);
        }

        if (vc_status != VC_STATUS_SUCCESS)
        {
            VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
            VC_FreeStaticP(vc_message.payload);
        }

    }
    VC_LOG_FN_EXIT();
}

static DIAG_HANDLER_STATUS VC_DiagnosticHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER *diagnostic_parameter)
{
    DIAG_HANDLER_STATUS diag_ret_status = NOT_HANDLED;

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("diagnostic_type: %d", diagnostic_type));

    switch (diagnostic_type)
    {
        case VOICE_ASSISTANT_DIAGNOSTICS:
        {
            VC_FillDiagnosticsInfo(diagnostic_parameter);
            diag_ret_status = HANDLED_OK;
        }
        break;

        default:
        break;
    }

    VC_LOG_INFO1(("diag_ret_status: %d", diag_ret_status));
    VC_LOG_FN_EXIT(diag_ret_status);
    return diag_ret_status;
}


