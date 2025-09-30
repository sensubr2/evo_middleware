/*
*    Copyright (c) NDS Limited 2012
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <semaphore.h>
#include <time.h>
#include "diag_log.h"
#include "time.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include <nds/xnet.h>

#include "CUnit.h"
#include "Automated.h"
#include "cmdc_api.h"
#include "Basic.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

#include "cmdc_hep_test.h"
#include "cmdc_hep_internal.h"

#define TEST_CMDC_HEP_CONFIG_FILENAME       "test_cmdc_hep.cfg"
#define CMDC_HEP_SERVER_SECTION_NAME        "CMDC_HEP_SERVER"
#define CMDC_HEP_SERVER_NAME_LEN            100
#define SEM_TIMEOUT                    105

#define CMDC_HEP_API_GET_MEM_POOL_HNDL()            (g_hepContext.memPoolHandle)
extern  CMDC_HEP_API_Context_t g_hepContext;

DIAG_LOG_uiSegmentId_t      g_cmdc_hep_diag_test_id;
CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
SYSTEM_STATUS               cmdc_hep_response_status_flag;
CMDC_HEP_API_ErrorResponse_t    cmdc_hep_error_response;
SYSTEMLANG_ISO639           cmdc_hep_default_lang = SYSTEMLANG_NONE;
sem_t                       cmdc_hep_sync_semaphore;
SYSTEMLOCATOR_Handle        g_sysloc_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;


uint32_t                       g_free_cmdc_hep_mem_start = 0;
uint32_t                       g_free_cmdc_hep_mem_end = 0;
uint32_t                       g_free_sysloc_mem_start = 0;
uint32_t                       g_free_sysloc_mem_end = 0;
uint32_t                       g_free_sysstr_mem_start = 0;
uint32_t                       g_free_sysstr_mem_end = 0;

uint8_t     cmdc_hep_server_loc[256] = "";

SYSTEM_STATUS TEST_WaitForHEPResponse(int timeout)
{
    struct timespec ts;
    SYSTEM_STATUS   ret_val = TEST_CMDC_HEP_STATUS_FAILED;

    CMDC_HEP_TEST_DECLARE_FUNC(("TEST_WaitForResponse"));

    if(clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        CMDC_HEP_TEST_ERROR(("TEST_WaitForResponse : clock_gettime() FAILED"));
    }
    else
    {
        ts.tv_sec += timeout;
        if (sem_timedwait(&cmdc_hep_sync_semaphore, &ts) == 0)
        {
            ret_val = TEST_CMDC_HEP_STATUS_OK;
        }
        else
        {
            if(errno != ETIMEDOUT)
            {
                CMDC_HEP_TEST_ERROR(("TEST_WaitForResponse : sem_timedwait() FAILED"));
            }
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT((ret_val));
    return ret_val;
}

/* The suite initialization function.
 * Returns zero on success, non-zero otherwise.
 */
int cmdc_hep_init_suite (void)
{
    int retVal = 0;

    return retVal;
}

/* The suite cleanup function.
 * Returns zero on success, non-zero otherwise.
 */
int cmdc_hep_clean_suite(void)
{
    int retVal = 0;

    return retVal;
}
void test_cmdc_hep_sem_init(void)
{
    int status;

    CMDC_HEP_TEST_DECLARE_FUNC(("test_cmdc_hep_sem_init"));

    status = sem_init(&cmdc_hep_sync_semaphore, 0, 0);
    CU_ASSERT_EQUAL(status, 0);
    if(0 == status)
    {
        CMDC_HEP_TEST_ERROR(("sem_init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("sem_init failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void test_cmdc_hep_sem_destroy(void)
{
    int status;

    CMDC_HEP_TEST_DECLARE_FUNC(("test_cmdc_hep_sem_destroy"));

    status = sem_destroy(&cmdc_hep_sync_semaphore);
    CU_ASSERT_EQUAL(status, 0);
    if(0 == status)
    {
        CMDC_HEP_TEST_ERROR(("sem_destroy success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("sem_destroy failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void test_cmdc_hep_sem_lock(int expectedStatus)
{
    int                 status;
    struct timespec     timeout;

    CMDC_HEP_TEST_DECLARE_FUNC(("test_cmdc_hep_sem_lock"));

    status = clock_gettime(CLOCK_REALTIME, &timeout);
    CU_ASSERT_EQUAL(status, 0);

    timeout.tv_sec += SEM_TIMEOUT;
    status = sem_timedwait(&cmdc_hep_sync_semaphore, &timeout);
    sleep(1);
    CU_ASSERT_EQUAL(status, expectedStatus);
    if(expectedStatus == status)
    {
        CMDC_HEP_TEST_ERROR(("sem_timedwait success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("sem_timedwait failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void test_cmdc_hep_sem_unlock(void)
{
    int status;

    CMDC_HEP_TEST_DECLARE_FUNC(("test_cmdc_hep_sem_unlock"));

    status = sem_post(&cmdc_hep_sync_semaphore);
    CU_ASSERT_EQUAL(status, 0);
    if(0 == status)
    {
        CMDC_HEP_TEST_ERROR(("sem_post success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("sem_post failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

SYSTEM_STATUS test_cmdc_hep_GetStringFromHandle(TEST_CMDC_HEP_STRING_TYPE hdl, uint8_t **string)
{
    SYSTEM_STATUS   status = TEST_CMDC_HEP_STATUS_FAILED;
    uint32_t        byte_length = 0, actual_length = 0;
    uint8_t         *str = NULL;

    CMDC_HEP_TEST_DECLARE_FUNC(("test_cmdc_hep_GetStringFromHandle\n"));
    do
    {
        status = SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &byte_length);
        CU_ASSERT_EQUAL(status,SYSTEMSTRING_STATUS_OK);

        if(SYSTEMSTRING_STATUS_OK != status)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_GetByteLength failed\n"));
            break;
        }
        else if (byte_length == 0)
        {
            CMDC_HEP_TEST_ERROR(("String is NULL\n"));
            status = TEST_CMDC_HEP_STATUS_OK;
            break;
        }
        if ((str = (uint8_t*)malloc((byte_length + 1))) == NULL)
        {
            CMDC_HEP_TEST_ERROR(("malloc failed; size = %d\n", (byte_length + 1)));
            break;
        }
        status = SYSTEMSTRING_GetBytes(hdl, SYSTEMSTRING_ENCODING_UTF8, byte_length, &actual_length, str);
        CU_ASSERT_EQUAL(status,SYSTEMSTRING_STATUS_OK);
        if(SYSTEMSTRING_STATUS_OK != status)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_GetBytes failed\n"));
            break;
        }
        if(*(str + actual_length) != '\0')
        {
            *(str + actual_length) = '\0';
        }
        *string = (uint8_t*)malloc((strlen((char *)str)+1)*sizeof(uint8_t));
        if(NULL != *string)
            strcpy((char *)*string, (char *)str);
        status = TEST_CMDC_HEP_STATUS_OK;
    }while(0);
    if(NULL != str)
        free(str);

    CMDC_HEP_TEST_FUNC_EXIT (status);
    return status;
}

SYSTEM_STATUS cmdc_hep_set_device_info(uint8_t *deviceIdStr, uint8_t *householdIdStr, uint32_t deviceIdType)
{
    SYSTEM_STATUS           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_DeviceInfo_t    *device_info = NULL;
    uint32_t                num_dev_prop;
    uint32_t                i;

    CMDC_HEP_TEST_DECLARE_FUNC("cmdc_hep_set_device_info");

    num_dev_prop = 3;

    device_info = malloc(num_dev_prop * sizeof(CMDC_HEP_API_DeviceInfo_t));

    device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
    device_info[0].num_of_device_values = 1;
    device_info[0].device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((const uint8_t *)householdIdStr, (uint16_t)strlen((char *)householdIdStr), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, device_info[0].device_property_value.str_handles) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        device_info[1].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
        device_info[1].num_of_device_values = 1;
        device_info[1].device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));

        if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceIdStr, (uint16_t)strlen((char *)deviceIdStr), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, device_info[1].device_property_value.str_handles) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
        }
        else
        {
            device_info[2].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_I_DEVICE_ID_TYPE;
            device_info[2].num_of_device_values = 1;
            device_info[2].device_property_value.int_values = malloc(sizeof(uint32_t));
            device_info[2].device_property_value.int_values[0] = deviceIdType;

            status = CMDC_HEP_API_SetDeviceInfo(num_dev_prop, device_info);
            CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
            if(CMDC_HEP_API_STATUS_OK == status)
            {
                CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
            }
            else
            {
                CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
            }
            SYSTEMSTRING_Destroy(device_info[0].device_property_value.str_handles[0]);
            SYSTEMSTRING_Destroy(device_info[1].device_property_value.str_handles[0]);
            for(i =0;i < num_dev_prop;i++)
            {
                free(device_info[i].device_property_value.str_handles);
            }
            free(device_info);
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(status);
    return status;
}

static SYSTEM_STATUS test_get_cmdc_hep_server(void)
{
    SYSTEMCONFIG_HANDLE configHandle;
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    uint8_t cmdc_hepServerName[CMDC_HEP_SERVER_NAME_LEN];
    uint32_t cmdc_hepServerNameLen = CMDC_HEP_SERVER_NAME_LEN;

    CMDC_HEP_TEST_DECLARE_FUNC("test_get_cmdc_hep_server");

    if (SYSTEMCONFIG_OpenFile(TEST_CMDC_HEP_CONFIG_FILENAME, &configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot open config file"));
    }
    else if (SYSTEMCONFIG_GetStringValue(configHandle, CMDC_HEP_SERVER_SECTION_NAME,
            "SERVER_NAME", &cmdc_hepServerNameLen, (char *)cmdc_hepServerName) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot read CMDC_HEP server name"));
    }
    else if (SYSTEMCONFIG_CloseFile(configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot close config file"));
    }
    else
    {
        strcpy((char *)cmdc_hep_server_loc, (char *)cmdc_hepServerName);
        CMDC_HEP_TEST_ERROR(("CMDC_HEP server info successfully got: server = %s", cmdc_hep_server_loc));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return status;
}

void test_get_cmdc_hep_server_with_drm(uint8_t* out_str)
{
    uint8_t             serv_str[] = "?securityscheme=DRM_SCHEME";
    strcpy((char*)out_str,(char*)cmdc_hep_server_loc);
    strcat((char*)out_str,(char*)serv_str);
}

void test_cmdc_hep_server_set(void)
{
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEM_STATUS           status;

    CMDC_HEP_TEST_DECLARE_FUNC("test_cmdc_hep_server_set");

    if(cmdc_hep_default_lang == SYSTEMLANG_NONE)
    {
        if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
        }
    }
    if (SYSTEMSTRING_CreateLong(cmdc_hep_server_loc, strlen((char *)cmdc_hep_server_loc), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }
    else
    {
        status = CMDC_HEP_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
        }
        SYSTEMSTRING_Destroy(handle);
    }
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void cmdc_hep_test_mem_check_start(void)
{
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_mem_check_start"));

    /* Creating a dummy system locator before the test starts, as System locator allocs huge memory(around 4k), which is deleted only in terminate */
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC,  SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &g_sysloc_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }

    g_free_cmdc_hep_mem_start = MEMMAN_API_GetMemorySizeP(CMDC_HEP_API_GET_MEM_POOL_HNDL(),MEMMAN_API_MemInfoPoolFreeSize);
    g_free_sysloc_mem_start = MEMMAN_API_GetMemorySizeP(SYSTEMLOCATOR_memoryPool,MEMMAN_API_MemInfoPoolFreeSize);
    g_free_sysstr_mem_start = MEMMAN_API_GetMemorySizeP(SYSTEMSTRING_PoolHandle,MEMMAN_API_MemInfoPoolFreeSize);
/*
    CMDC_HEP_TEST_ERROR(("CMDC_HEP_FREE_MEM at Start = %d\n",g_free_cmdc_hep_mem_start));
    CMDC_HEP_TEST_ERROR(("SYSLOC_FREE_MEM at Start = %d\n",g_free_sysloc_mem_start));
    CMDC_HEP_TEST_ERROR(("SYSSTR_FREE_MEM at Start = %d\n",g_free_sysstr_mem_start));
*/
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void cmdc_hep_test_mem_check_end(void)
{
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_mem_check_end"));

    sleep(1);

    g_free_cmdc_hep_mem_end = MEMMAN_API_GetMemorySizeP(CMDC_HEP_API_GET_MEM_POOL_HNDL(),MEMMAN_API_MemInfoPoolFreeSize);
    g_free_sysloc_mem_end = MEMMAN_API_GetMemorySizeP(SYSTEMLOCATOR_memoryPool,MEMMAN_API_MemInfoPoolFreeSize);
    g_free_sysstr_mem_end = MEMMAN_API_GetMemorySizeP(SYSTEMSTRING_PoolHandle,MEMMAN_API_MemInfoPoolFreeSize);

    if(g_free_cmdc_hep_mem_start != g_free_cmdc_hep_mem_end)
    {
        CMDC_HEP_TEST_ERROR(("MEMORY LEAK in CMDC_HEP"));
        CMDC_HEP_TEST_ERROR(("g_free_cmdc_hep_mem_start = %d  g_free_cmdc_hep_mem_end = %d", g_free_cmdc_hep_mem_start, g_free_cmdc_hep_mem_end));
    }

    if(g_free_sysloc_mem_start != g_free_sysloc_mem_end)
    {
        CMDC_HEP_TEST_ERROR(("MEMORY LEAK in SYSLOC"));
        CMDC_HEP_TEST_ERROR(("g_free_sysloc_mem_start = %d  g_free_sysloc_mem_end = %d", g_free_sysloc_mem_start, g_free_sysloc_mem_end));
    }

    if(g_free_sysstr_mem_start != g_free_sysstr_mem_end)
    {
        CMDC_HEP_TEST_ERROR(("MEMORY LEAK in SYSTEMSTRING"));
        CMDC_HEP_TEST_ERROR(("g_free_sysstr_mem_start = %d  g_free_sysstr_mem_end = %d", g_free_sysstr_mem_start, g_free_sysstr_mem_end));
    }

    CU_ASSERT_EQUAL(g_free_cmdc_hep_mem_start, g_free_cmdc_hep_mem_end);
    CU_ASSERT_EQUAL(g_free_sysloc_mem_start, g_free_sysloc_mem_end);
    CU_ASSERT_EQUAL(g_free_sysstr_mem_start, g_free_sysstr_mem_end);

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void cmdc_hep_test_init_all(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_init_all"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    test_cmdc_hep_server_set();

    status = cmdc_hep_set_device_info((uint8_t *)"6789",(uint8_t *)"12345", (uint32_t)CMDC_HEP_API_DEVICE_ID_TYPE_DRM_DEVICE_ID);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("cmdc_hep_set_device_info success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("cmdc_hep_set_device_info failed"));
    }

    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &g_cmdc_hep_client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    test_cmdc_hep_sem_init();

    cmdc_hep_test_mem_check_start();

    g_cmdc_hep_response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_TEST_FUNC_EXIT (0);
}

void cmdc_hep_test_init_withInvalidServerInfo(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_init_withInvalidServerInfo"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    status = CMDC_HEP_API_SetServerLocation(SYSTEMSTRING_NULL_HANDLE);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    status = cmdc_hep_set_device_info((uint8_t *)"6789",(uint8_t *)"12345", (uint32_t)CMDC_HEP_API_DEVICE_ID_TYPE_DRM_DEVICE_ID);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("cmdc_hep_set_device_info success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("cmdc_hep_set_device_info failed"));
    }

    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &g_cmdc_hep_client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    test_cmdc_hep_sem_init();

    cmdc_hep_test_mem_check_start();

    g_cmdc_hep_response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_TEST_FUNC_EXIT (0);
}

void cmdc_hep_test_init_withInvalidDeviceInfo(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_init_withInvalidDeviceInfo"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }

    test_cmdc_hep_server_set();

    status = CMDC_HEP_API_SetDeviceInfo(0, NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &g_cmdc_hep_client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    test_cmdc_hep_sem_init();

    cmdc_hep_test_mem_check_start();

    g_cmdc_hep_response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_TEST_FUNC_EXIT (0);
}

void cmdc_hep_response_listener_Cb(CMDC_HEP_API_NotifyResponse_t *response)
{
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_response_listener_Cb"));

    switch(response->status)
    {
        case CMDC_HEP_API_STATUS_OK :
            CMDC_HEP_TEST_ERROR(("CMDC_HEP Response successfully retrieved"));
            g_cmdc_hep_response_handle = response->response_handle;
            cmdc_hep_response_status_flag = response->status;
            break;

        case CMDC_HEP_API_STATUS_PARTIAL:
            cmdc_hep_response_status_flag = CMDC_HEP_API_STATUS_PARTIAL;
            CMDC_HEP_TEST_ERROR(("CMDC_HEP Response partially retrieved"));
            break;

        case CMDC_HEP_API_STATUS_TIMEOUT:
            cmdc_hep_response_status_flag = CMDC_HEP_API_STATUS_TIMEOUT;
            CMDC_HEP_TEST_ERROR(("CMDC_HEP Response timedout"));
            break;

        case CMDC_HEP_API_STATUS_FAILED:
            if(response->error_response != NULL)
            {
                cmdc_hep_test_retrieve_error_response(response);
            }
            cmdc_hep_response_status_flag = response->status;
            CMDC_HEP_TEST_ERROR(("CMDC_HEP Response retrieval failed"));
            break;

        case CMDC_HEP_API_STATUS_INVALID_PARAMETER:
            cmdc_hep_response_status_flag = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
            CMDC_HEP_TEST_ERROR(("CMDC_HEP Response retrieval failed due to bad requests"));
            break;

        case CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE:
            cmdc_hep_response_status_flag = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            CMDC_HEP_TEST_ERROR(("CMDC_HEP Response retrieval failed due to memory unavailability"));
            break;

        default :
            break;
    }

    (void)sem_post(&cmdc_hep_sync_semaphore);
    CMDC_HEP_TEST_FUNC_EXIT((0U));
}

void cmdc_hep_test_retrieve_error_response(CMDC_HEP_API_NotifyResponse_t *response)
{
    uint32_t count;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_retrieve_error_response"));

    (void)memcpy(&cmdc_hep_error_response, response->error_response, sizeof(CMDC_HEP_API_ErrorResponse_t));

    SYSTEMSTRING_Clone(response->error_response->error_message, &cmdc_hep_error_response.error_message);

    cmdc_hep_error_response.error_data= malloc(response->error_response->num_of_error_data*sizeof(CMDC_HEP_ErrorData_t));

    for(count = 0U; count < response->error_response->num_of_error_data; count++)
    {
        SYSTEMSTRING_Clone(response->error_response->error_data[count].error_name, &cmdc_hep_error_response.error_data[count].error_name);
        SYSTEMSTRING_Clone(response->error_response->error_data[count].error_value, &cmdc_hep_error_response.error_data[count].error_value);
    }

    CMDC_HEP_TEST_FUNC_EXIT (0);
}

void cmdc_hep_test_destroy_error_response(void)
{
    uint32_t count;
    
    if(NULL != cmdc_hep_error_response.error_data)
    {
        for(count = 0U; count < cmdc_hep_error_response.num_of_error_data; count++)
        {
            SYSTEMSTRING_Destroy(cmdc_hep_error_response.error_data[count].error_name);
            SYSTEMSTRING_Destroy(cmdc_hep_error_response.error_data[count].error_value);
        }
    }
    if(NULL != cmdc_hep_error_response.error_message)
    {
        SYSTEMSTRING_Destroy(cmdc_hep_error_response.error_message);
    }
    
}

void cmdc_hep_test_print_error_response(void)
{
    SYSTEM_STATUS                         lStatus = CMDC_HEP_API_STATUS_FAILED;
    /*Test response*/
    uint8_t                               *errorMessage = NULL;
    uint8_t                               *error_name = NULL;
    uint8_t                               *error_value = NULL;
    uint32_t                              i;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_print_error_response"));

    CMDC_HEP_TEST_ERROR(("ERROR ID = %d\n",cmdc_hep_error_response.error_id));

    lStatus = test_cmdc_hep_GetStringFromHandle(cmdc_hep_error_response.error_message, &errorMessage);
    CU_ASSERT_EQUAL(lStatus,TEST_CMDC_HEP_STATUS_OK);
    if(TEST_CMDC_HEP_STATUS_OK != lStatus)
    {
        CMDC_HEP_TEST_ERROR(("test_cmdc_hep_GetStringFromHandle Failed"));
    }
    if(NULL == errorMessage)
    {
        CMDC_HEP_TEST_ERROR(("Error Message is NULL"));
    }
    CMDC_HEP_TEST_ERROR(("*************************************************************************************\n"));
    CMDC_HEP_TEST_ERROR(("Error Message : %s\n",errorMessage));
    CMDC_HEP_TEST_ERROR(("*************************************************************************************\n"));

    for(i = 0;i < cmdc_hep_error_response.num_of_error_data;i++)
    {
        lStatus = test_cmdc_hep_GetStringFromHandle(cmdc_hep_error_response.error_data[i].error_name, &error_name);
        CU_ASSERT_EQUAL(lStatus,TEST_CMDC_HEP_STATUS_OK);
        if(TEST_CMDC_HEP_STATUS_OK != lStatus)
        {
            CMDC_HEP_TEST_ERROR(("test_cmdc_hep_GetStringFromHandle Failed"));
            break;
        }
        if(NULL == error_name)
        {
            CMDC_HEP_TEST_ERROR(("Error Name is NULL"));
            break;
        }
        CMDC_HEP_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_HEP_TEST_ERROR(("Error Name : %s\n",error_name));
        CMDC_HEP_TEST_ERROR(("*************************************************************************************\n"));

        lStatus = test_cmdc_hep_GetStringFromHandle(cmdc_hep_error_response.error_data[i].error_value, &error_value);
        CU_ASSERT_EQUAL(lStatus,TEST_CMDC_HEP_STATUS_OK);
        if(TEST_CMDC_HEP_STATUS_OK != lStatus)
        {
            CMDC_HEP_TEST_ERROR(("test_cmdc_hep_GetStringFromHandle Failed"));
            break;
        }
        if(NULL == error_value)
        {
            CMDC_HEP_TEST_ERROR(("Error Value is NULL"));
            break;
        }
        CMDC_HEP_TEST_ERROR(("*************************************************************************************\n"));
        CMDC_HEP_TEST_ERROR(("Error Value : %s\n",error_value));
        CMDC_HEP_TEST_ERROR(("*************************************************************************************\n"));
    }
    if(NULL != error_name)
        free(error_name);
    if(NULL != error_value)
        free(error_value);
    if(NULL != errorMessage)
        free(errorMessage);

    SYSTEMSTRING_Destroy(cmdc_hep_error_response.error_message);
    for(i = 0;i < cmdc_hep_error_response.num_of_error_data;i++)
    {
      SYSTEMSTRING_Destroy(cmdc_hep_error_response.error_data[i].error_name);
      SYSTEMSTRING_Destroy(cmdc_hep_error_response.error_data[i].error_value);
    }
    free(cmdc_hep_error_response.error_data);
    cmdc_hep_error_response.error_id = 0;
    cmdc_hep_error_response.num_of_error_data = 0;

    CMDC_HEP_TEST_FUNC_EXIT (0);
}

void cmdc_hep_test_destroy_request_response(CMDC_HEP_API_ClientHandle_t client_handle, CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_destroy_request_response"));

    lStatus =  CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_HEP_API_STATUS_OK);
    if(lStatus != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_DestroyRequest Success"));
    }

    if(g_cmdc_hep_response_handle != (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE)
    {
        lStatus = CMDC_HEP_API_DestroyResponse(g_cmdc_hep_response_handle);
        CU_ASSERT_EQUAL (lStatus, CMDC_HEP_API_STATUS_OK);
        if(lStatus != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyResponse Failed"));
        }
        else
        {
            CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_DestroyResponse Success"));
        }
    }
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void cmdc_hep_test_destroy_all(void)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_destroy_all"));

    sleep(1);

    lStatus =  CMDC_HEP_API_UnRegisterClient(g_cmdc_hep_client_handle);
    CU_ASSERT_EQUAL(lStatus, CMDC_HEP_API_STATUS_OK);
    if(lStatus != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_UnRegisterClient Success"));
    }

    lStatus = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_HEP_API_STATUS_OK);
    if(lStatus != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_Terminate Success"));
    }

    test_cmdc_hep_sem_destroy();
    SYSTEMLOCATOR_Delete(g_sysloc_handle);
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

void    assert_systemString(SYSTEMSTRING_Handle strHandle, char *charString)
{

    SYSTEM_STATUS               lStatus     = TEST_CMDC_HEP_STATUS_OK;
    uint8_t                     *str = NULL;
    uint32_t                    dif = 0U;

    lStatus = test_cmdc_hep_GetStringFromHandle(strHandle,
                                               &str);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, lStatus);

    dif = strcmp((char*)str,(char*)charString);
    CU_ASSERT_EQUAL(0, dif);

    free(str);
    (void)SYSTEMSTRING_Destroy(strHandle);

}

void cmdc_hep_test_main(CU_pSuite pSuite)
{

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_main"));

    if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP DIAG_LOG_Init failed"));
    }

    if (DIAG_LOG_RegisterTraceSegment("CMDC_HEP_TEST", (uint32_t)strlen((const char *)"CMDC_HEP_TEST"), NULL, &g_cmdc_hep_diag_test_id) != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_HEP_TEST_ERROR(("DIAG_LOG_RegisterTraceSegment failed"));
    }

    test_get_cmdc_hep_server();

    pSuite = CU_add_suite("1. CMDC_HEP INTIALISATION AND TERMINATION", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_init_term(pSuite);

    pSuite = CU_add_suite("2. CMDC_HEP REGISTER AND UNREGISTER", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_reg_unreg(pSuite);

    pSuite = CU_add_suite("3. CMDC_HEP SET SERVER LOCATION", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_set_server_location(pSuite);

    pSuite = CU_add_suite("4. CMDC_HEP SET DEVICE INFO", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_set_device_info(pSuite);

    pSuite = CU_add_suite("5. CMDC_HEP PURCHASE REQUEST", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if
        (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_purchase_request(pSuite);

    pSuite = CU_add_suite("6. CMDC_HEP GET PURCHASE RESPONSE", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_get_purchase_response(pSuite);

    pSuite = CU_add_suite("7. CMDC_HEP CREATE VIEWED EVENT REQUEST", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_create_viewed_event(pSuite);

    pSuite = CU_add_suite("8. CMDC_HEP PERFORM REQUEST", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_perform_request(pSuite);

    pSuite = CU_add_suite("9. CMDC_HEP DESTROY REQUEST", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_destroy_request(pSuite);

    pSuite = CU_add_suite("10. CMDC_HEP DESTROY REPONSE", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_destroy_response(pSuite);

    pSuite = CU_add_suite("11. CMDC_HEP SERVER ERROR HANDLING", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_server_error_handling(pSuite);

    pSuite = CU_add_suite("12. CMDC_HEP JSON REQUEST CREATE APIS", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_json_request_create(pSuite);

    /********************/
    pSuite = CU_add_suite("13. Authorization Checks Request", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_authorization_check_request(pSuite);
    
    /******************/


    /********************/
    pSuite = CU_add_suite("14. Setting and Clearing Filter Params", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_setting_filter_configuration(pSuite);
    
    /******************/



    /********************/
    pSuite = CU_add_suite("15. Purchase Options request", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_purchaseoptions_request(pSuite);
    
    /******************/

    /********************/
    pSuite = CU_add_suite("16. Purchase Transaction request", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_purchasetransaction_request(pSuite);

    pSuite = CU_add_suite("17. Invalid parameters to APIs", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_invalidParametersToAPIs(pSuite);


    pSuite = CU_add_suite("18. Purchase history request", cmdc_hep_init_suite, cmdc_hep_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        CU_get_error();
    }
    cmdc_hep_test_add_test_suite_purchasehistory_request(pSuite);


    if (DIAG_LOG_UnregisterTraceSegment(g_cmdc_hep_diag_test_id) != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP DIAG_LOG_UnregisterTraceSegment failed"));
    }
    else if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP DIAG_LOG_Term failed"));
    }
    else
    {
        /*MISRA*/
        CMDC_HEP_TEST_ERROR(("CMDC_HEP DIAG_LOG_Term Passed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);

}

