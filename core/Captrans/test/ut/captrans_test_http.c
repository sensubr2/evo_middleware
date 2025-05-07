/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
#include "captrans_test_internal.h"


#define TEST_HTTP_URI_MAX_LEN 50U
#define TEST_HTTP_IP_MAX_LEN 50U
#define TEST_HTTP_DATA_CHUNK_NUM 4U

sem_t  g_test_HTTP_sem;
static CAPTRANS_HTTP_Handle f_test_HTTP_job_handle = CAPTRANS_HANDLE_INVALID;
extern HTTPSERVER_CRITERIA g_httpserver_mock_criteria;

//static void CAPTRANS_HTTP_TEST_singleConnection(void);
//static void CAPTRANS_HTTP_TEST_ClientDisconnected(void);
//static void CAPTRANS_HTTP_TEST_negative(void);

/*****************************************************************************/
/**                                                                         **/
/**                                Test Data                                **/
/**                                                                         **/
/*****************************************************************************/

const char * f_test_http_data_chunk[TEST_HTTP_DATA_CHUNK_NUM] =
{
    "How\r\n",
    "many lines\r\n",
    "there are in\r\n",
    "this borning subtitle\r\n",
};

/*****************************************************************************/
/**                                                                         **/
/**                          Function Prototypes                            **/
/**                                                                         **/
/*****************************************************************************/

static SYSTEM_STATUS test_HTTP_requestStart(CAPTRANS_HTTP_Handle conn_handle, CAPTRANS_CONNECTION_TYPE connection_type);
static SYSTEM_STATUS test_HTTP_requestEnd(CAPTRANS_HTTP_Handle conn_handle);

/*****************************************************************************/
/**                                                                         **/
/**                         Test Helper Functions                           **/
/**                                                                         **/
/*****************************************************************************/

static SYSTEM_STATUS test_HTTP_requestStart(CAPTRANS_HTTP_Handle conn_handle, CAPTRANS_CONNECTION_TYPE connection_type)
{
    DIAG_DECLARE_FUNCTION("test_HTTP_requestStart");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(conn_handle, CAPTRANS_HANDLE_INVALID);
    f_test_HTTP_job_handle = conn_handle;
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, sem_post(&g_test_HTTP_sem));
printf("\nRSH: test_HTTP_requestStart called \n");
    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}

static SYSTEM_STATUS test_HTTP_requestEnd(CAPTRANS_HTTP_Handle conn_handle)
{
    DIAG_DECLARE_FUNCTION("test_HTTP_requestEnd");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(conn_handle, CAPTRANS_HANDLE_INVALID);
    f_test_HTTP_job_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, sem_post(&g_test_HTTP_sem));
printf("\nRSH: test_HTTP_requestEnd called \n");
    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}


/*****************************************************************************/
/**                                                                         **/
/**                             Test Harness                                **/
/**                                                                         **/
/*****************************************************************************/

/**
 * @brief CAPTRANS_HTTP_TEST_singleConnSucceed
 */
void CAPTRANS_HTTP_TEST_singleConnection(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_HTTP_Handle job_handle = CAPTRANS_HANDLE_INVALID;
    char *expected_ip = "192.168.0.111";
    char *expected_mime = "application/ttml+xml";
    uint32_t i;
    uint32_t request_handle;
    CAPTRANS_ConnPset preperty_set;
    CAPTRANS_UTILS_ChunkList chunk_list;

    printf("CAPTRANS_HTTP_TEST_singleConnection Start \n");

    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_TEST_singleConnection");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, sem_init(&g_test_HTTP_sem, 0, 0U));
    test_HTTPSERVER_reset();
    test_HTTPSERVER_setDestIP(expected_ip);

    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    test_HTTPSERVER_createClientConn(&request_handle);

    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, CAPTRANS_TEST_waitOnsem(&g_test_HTTP_sem, (time_t)3U));
    job_handle = f_test_HTTP_job_handle;

    status = CAPTRANS_CONTROL_RetrieveConnPset(job_handle, &preperty_set, CAPTRANS_CONNECTION_TYPE_TEST);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_STATUS(0U, strcmp(expected_ip, preperty_set.destination));
    CAPTRANS_TEST_CU_ASSERT_STATUS(0U, strcmp(expected_mime, (char *)preperty_set.mime_type));

    for (i = 0U; i < TEST_HTTP_DATA_CHUNK_NUM; i++)
    {
        CAPTRANS_UTILS_ChunkListInit(&chunk_list,1U,p_captrans_test_mem_pool_handle);
        chunk_list.chunk_data = (uint8_t*)f_test_http_data_chunk[i];
        chunk_list.chunk_length = (uint32_t)strlen(f_test_http_data_chunk[i]);
        status = CAPTRANS_HTTP_SendData(f_test_HTTP_job_handle, &chunk_list);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    }

    (void)CAPTRANS_HTTP_Close(job_handle);

    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, CAPTRANS_TEST_waitOnsem(&g_test_HTTP_sem, (time_t)3U));

    test_HTTPSERVER_ResponseVerify(request_handle, f_test_http_data_chunk, TEST_HTTP_DATA_CHUNK_NUM);


    printf("CAPTRANS_HTTP_TEST_singleConnection End \n");

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
}

/**
 * @brief CAPTRANS_HTTP_TEST_singleConnFail
 */
void CAPTRANS_HTTP_TEST_negative(void)
{
    SYSTEM_STATUS status;
    uint32_t request_handle;


    printf("CAPTRANS_HTTP_TEST_negative Start \n");

    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_TEST_negative");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Fail CAPTRANS_HTTP_Init() */
    g_httpserver_mock_criteria.pbag_create_fail = true;
    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);
    g_httpserver_mock_criteria.pbag_create_fail = false;

    g_httpserver_mock_criteria.pbag_seturi_fail= true;
    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);
    g_httpserver_mock_criteria.pbag_seturi_fail= false;

    g_httpserver_mock_criteria.pbag_setport_fail= true;
    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);
    g_httpserver_mock_criteria.pbag_setport_fail= false;

    g_httpserver_mock_criteria.pbag_setip_fail = true;
    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);
    g_httpserver_mock_criteria.pbag_setip_fail = false;

    g_httpserver_mock_criteria.pbag_seturicb_fail = true;
    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);
    g_httpserver_mock_criteria.pbag_seturicb_fail = false;

    g_httpserver_mock_criteria.register_uricb_fail = true;
    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);
    g_httpserver_mock_criteria.register_uricb_fail = false;

    /* Now make it work. */
    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, sem_init(&g_test_HTTP_sem, 0, 0U));

    /* Fail HTTP_RequestReceivedHandler() */
    g_httpserver_mock_criteria.get_socket_fail = true;
    test_HTTPSERVER_reset();
    test_HTTPSERVER_createClientConn(&request_handle);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(-1, CAPTRANS_TEST_waitOnsem(&g_test_HTTP_sem, (time_t)2U));
    g_httpserver_mock_criteria.get_socket_fail = false;

    g_httpserver_mock_criteria.get_path_fail = true;
    test_HTTPSERVER_reset();
    test_HTTPSERVER_createClientConn(&request_handle);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(-1, CAPTRANS_TEST_waitOnsem(&g_test_HTTP_sem, (time_t)2U));
    g_httpserver_mock_criteria.get_path_fail = false;

    g_httpserver_mock_criteria.get_destip_fail = true;
    test_HTTPSERVER_reset();
    test_HTTPSERVER_createClientConn(&request_handle);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(-1, CAPTRANS_TEST_waitOnsem(&g_test_HTTP_sem, (time_t)2U));
    g_httpserver_mock_criteria.get_destip_fail = false;

    printf("CAPTRANS_HTTP_TEST_negative End \n");

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
}

/**
 * @brief CAPTRANS_HTTP_TEST_singleConnSucceed
 */
void CAPTRANS_HTTP_TEST_ClientDisconnected(void)
{
    SYSTEM_STATUS status;
    uint32_t i;
    uint32_t request_handle;
    CAPTRANS_UTILS_ChunkList chunk_list;

    DIAG_DECLARE_FUNCTION("CAPTRANS_HTTP_TEST_ClientDisconnected");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    printf("CAPTRANS_HTTP_TEST_ClientDisconnected Start \n");


    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, sem_init(&g_test_HTTP_sem, 0, 0U));

    test_HTTPSERVER_reset();

    status = CAPTRANS_HTTP_Init(test_HTTP_requestStart, test_HTTP_requestEnd);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    test_HTTPSERVER_createClientConn(&request_handle);
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, CAPTRANS_TEST_waitOnsem(&g_test_HTTP_sem, (time_t)3U));

    for (i = 0U; i < TEST_HTTP_DATA_CHUNK_NUM; i++)
    {
        if (i == (TEST_HTTP_DATA_CHUNK_NUM - 1U))
        {
            g_httpserver_mock_criteria.client_disconn = true;
        }

        CAPTRANS_UTILS_ChunkListInit(&chunk_list,1U,p_captrans_test_mem_pool_handle);
        chunk_list.chunk_data = (uint8_t*)f_test_http_data_chunk[i];
        chunk_list.chunk_length = (uint32_t)strlen(f_test_http_data_chunk[i]);
        status = CAPTRANS_HTTP_SendData(f_test_HTTP_job_handle, &chunk_list);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    }

    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, CAPTRANS_TEST_waitOnsem(&g_test_HTTP_sem, (time_t)3U));

    test_HTTPSERVER_ResponseVerify(request_handle, f_test_http_data_chunk, TEST_HTTP_DATA_CHUNK_NUM);

    g_httpserver_mock_criteria.client_disconn = false;

    printf("CAPTRANS_HTTP_TEST_ClientDisconnected End \n");

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
}


