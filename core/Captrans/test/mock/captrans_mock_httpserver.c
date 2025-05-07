#include <semaphore.h>
#include <fcntl.h>
#include <poll.h>
#include <stdarg.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <Automated.h>

#include "systemlocator.h"
#include "diag_log.h"
#include "httpserver_types.h"
#include "httpserver_api.h"
//#include "mock_httpserver.h"

#include "captrans_http.h"
#include "captrans_private_common.h"
#include "captrans_output.h"
#include "captrans_test.h"

HTTPSERVER_CRITERIA g_httpserver_mock_criteria;
HTTPSERVER_API_Uri_CB_t f_HTTPSERVER_MOCK_cb;
HTTPSERVER_MOCK_serverConnection g_HTTPSERVER_MOCK_server_connections[MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM];
const char *f_HTTPSERVER_MOCK_dest_ip = NULL;
const int g_HTTPSERVER_MOCK_conn_fd_base = 0x1000;
const uint32_t g_HTTPSERVER_MOCK_conn_request_hdl_base = 0xFF001000;
static uint32_t g_HTTPSERVER_MOCK_conn_handle_next = 0U;
extern sem_t  g_test_HTTP_sem;

 char *f_HTTPSERVER_MOCK_path = "/captrans/stream/ttml";

 void test_HTTPSERVER_createClientConn(uint32_t *conn_handle)
{
    HTTPSERVER_API_CB_STATUS_t http_status;
    HTTPSERVER_MOCK_serverConnection* connection;

    DIAG_DECLARE_FUNCTION("test_HTTPSERVER_createClientConn");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    if (true == g_httpserver_mock_criteria.evt_response_sent)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Send out HTTPSERVER event (RESPONSE_SENT) for branch coverage."));
        http_status = HTTPSERVER_API_CB_STATUS_RESPONSE_SENT;
    }
    else if (true == g_httpserver_mock_criteria.evt_status_error)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Send out HTTPSERVER event (STATUS_ERROR) for branch coverage."));
        http_status = HTTPSERVER_API_CB_STATUS_ERROR;
    }
    else
    {
        http_status = HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED;
    }

    if(g_HTTPSERVER_MOCK_conn_handle_next < MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM)
    {
        connection = &g_HTTPSERVER_MOCK_server_connections[g_HTTPSERVER_MOCK_conn_handle_next];
        connection->fd = g_HTTPSERVER_MOCK_conn_fd_base + (int)g_HTTPSERVER_MOCK_conn_handle_next;
        connection->request_handle = g_HTTPSERVER_MOCK_conn_request_hdl_base + g_HTTPSERVER_MOCK_conn_handle_next;
        *conn_handle = connection->request_handle;
        g_HTTPSERVER_MOCK_conn_handle_next++;

        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Http connection handle made: %#x.", *conn_handle));

        printf("the func pointer f_HTTPSERVER_MOCK_cb is 0x%x ",f_HTTPSERVER_MOCK_cb);
        f_HTTPSERVER_MOCK_cb((HTTPSERVER_API_Connection_t)connection, http_status, NULL);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

 void test_HTTPSERVER_reset(void)
{
    g_HTTPSERVER_MOCK_conn_handle_next = 0U;
    g_HTTPSERVER_MOCK_server_connections->fd = 0;
    g_HTTPSERVER_MOCK_server_connections->request_handle = 0xFFFF;
    g_HTTPSERVER_MOCK_server_connections->cache = NULL;
}

 void test_HTTPSERVER_setDestIP(const char *dest_ip)
{
    f_HTTPSERVER_MOCK_dest_ip = dest_ip;
}

ssize_t test_HTTPSERVER_write(int fd, const void *buf, size_t nbyte)
 {
     uint32_t response_index;
     HTTPSERVER_MOCK_serverCache **current = NULL;
     HTTPSERVER_MOCK_serverCache *prev = NULL;
     ssize_t rv = -1;

     DIAG_DECLARE_FUNCTION("test_HTTPSERVER_write");

     for(response_index = 0U; response_index < MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM; response_index++)
     {
         if(g_HTTPSERVER_MOCK_server_connections[response_index].fd == fd)
         {
             current = &g_HTTPSERVER_MOCK_server_connections[response_index].cache;
             break;
         }
     }
     CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_UINT(response_index, MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM);

     if((response_index < MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM) && (NULL != current))
     {
         if (true == g_httpserver_mock_criteria.client_disconn)
         {
             DIAG_LOG_INFO(CAPTRANS_LogID, ("Client disconnect http connection! Let write return -1."));
             rv = -1;
         }
         else if(g_httpserver_mock_criteria.dump == true)
         {
             rv = write(STDOUT_FILENO, buf, nbyte);
             CAPTRANS_TEST_CU_ASSERT_EQUAL_INT((int)rv,(int)nbyte);
         }
         else
         {
             while(NULL != *current)
             {
                 prev = *current;
                 current = &(*current)->next;
             }

             *current = (HTTPSERVER_MOCK_serverCache *)CAPTRANS_TEST_MALLOC(sizeof(HTTPSERVER_MOCK_serverCache));
             (*current)->next = NULL;
             (*current)->data = (uint8_t*)CAPTRANS_TEST_MALLOC(nbyte);
             memcpy((*current)->data, buf, nbyte);

             if (NULL != prev)
             {
                 prev->next = *current;
             }

             if (0 == strncmp(buf, "0\r\n\r\n", 9U))
             {
                 CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, sem_post(&g_test_HTTP_sem));
             }

             rv = (ssize_t)nbyte;
         }
     }
     return rv;
 }

 void test_HTTPSERVER_ResponseVerify(uint32_t request_handle, const char * const *expected_data, uint32_t num_requests)
{
    uint32_t response_index;
    HTTPSERVER_MOCK_serverCache *current = NULL;
    uint32_t l_index = 0U;
    char * data_chunk_header =
        "HTTP/1.1 200 OK\r\n"; /* Next bit is variable so we cannot check */

    char * data_chunk_end = "0\r\n\r\n";
    uint32_t chunk_len;
    char* chunk_pos;

    DIAG_DECLARE_FUNCTION("test_HTTPSERVER_ResponseVerify");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    for(response_index = 0U; response_index < MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM; response_index++)
    {
        if(g_HTTPSERVER_MOCK_server_connections[response_index].request_handle == request_handle)
        {
            current = g_HTTPSERVER_MOCK_server_connections[response_index].cache;
            break;
        }
    }
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_UINT(response_index, MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM);

    if((response_index < MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM) && (NULL != current))
    {
        CAPTRANS_TEST_CU_ASSERT_STATUS(0, memcmp(current->data, data_chunk_header, strlen(data_chunk_header)));
        current = current->next;

        while ((NULL != current) && (l_index < num_requests))
        {
            chunk_len = (uint32_t)strtoul((char*)current->data, &chunk_pos, 16);
            CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(chunk_len, (uint32_t)strlen(expected_data[l_index]));

            CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, memcmp(chunk_pos, "\r\n", 2U));

            current = current->next;
            if(current != NULL)
            {
                CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, memcmp(current->data, expected_data[l_index], strlen(expected_data[l_index])));
                l_index++;
                current = current->next;
                if(current != NULL)
                {
                    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, memcmp(current->data, "\r\n", 2U));
                    current = current->next;
                }
            }
        }

        if (false == g_httpserver_mock_criteria.client_disconn)
        {
            if(NULL != current)
            {
                CAPTRANS_TEST_CU_ASSERT_STATUS(0, memcmp(current->data, data_chunk_end, strlen(data_chunk_end)));
            }
            CAPTRANS_TEST_CU_ASSERT_STATUS(l_index, num_requests);
        }
        else
        {
            /* See test CAPTRANS_HTTP_TEST_ClientDisconnected() */
            CAPTRANS_TEST_CU_ASSERT_STATUS(l_index, num_requests - 1U);
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

SYSTEM_STATUS HTTPSERVER_API_Init(void)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_Term(void)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}


SYSTEM_STATUS HTTPSERVER_API_PBAG_Create(HTTPSERVER_API_PBag_t * pbag)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_PBAG_Create");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);

    if (true == g_httpserver_mock_criteria.pbag_create_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBag_t pbag, char * uri)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_PBAG_SetParam_Uri");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);
    CAPTRANS_ARG_COULD_BE_CONST(uri);

    if (true == g_httpserver_mock_criteria.pbag_seturi_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBag_t pbag, char * ipaddr)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_PBAG_SetParam_IpAddr");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);
    CAPTRANS_ARG_COULD_BE_CONST(ipaddr);

    if (true == g_httpserver_mock_criteria.pbag_setip_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBag_t pbag, uint16_t port)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_PBAG_SetParam_Port");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);

    if (true == g_httpserver_mock_criteria.pbag_setport_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBag_t pbag, HTTPSERVER_API_Uri_CB_t uri_callback)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_PBAG_SetParam_UriCb");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);

    if (true == g_httpserver_mock_criteria.pbag_seturicb_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    printf("\n RSH: HTTPSERVER_API_PBAG_SetParam_UriCb MOCK: Setting the callback \n");

    f_HTTPSERVER_MOCK_cb = uri_callback;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_Register_Uri_CB");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);

    if (true == g_httpserver_mock_criteria.register_uricb_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBag_t pbag)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_PBAG_Destroy");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);

    if (true == g_httpserver_mock_criteria.pbag_destroy_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_Get_Socket(HTTPSERVER_API_Connection_t conn, int *socket_fd)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_MOCK_serverConnection *connection = (HTTPSERVER_MOCK_serverConnection *)conn;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_Get_Socket");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(conn);

    if (true == g_httpserver_mock_criteria.get_socket_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        *socket_fd = connection->fd;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_GetPath(HTTPSERVER_API_Connection_t conn,
                                          char ** path,
                                          size_t * path_len)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_GetPath");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(conn);

    if (true == g_httpserver_mock_criteria.get_path_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        *path = f_HTTPSERVER_MOCK_path;
        *path_len = strlen(f_HTTPSERVER_MOCK_path);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_Connection_t conn,
                                                char * dst_ipaddr,
                                                size_t dst_ipaddr_len)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_GetDestIpAddr");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(conn);

    if (true == g_httpserver_mock_criteria.get_destip_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        strncpy(dst_ipaddr, f_HTTPSERVER_MOCK_dest_ip, (strlen(f_HTTPSERVER_MOCK_dest_ip)+1U));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_MOCK_serverCache *current = NULL;
    HTTPSERVER_MOCK_serverCache *prev = NULL;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("MOCK_HTTPSERVER_API_Unregister_Uri_CB");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(pbag);

    if (true == g_httpserver_mock_criteria.unreg_uricb_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        for (i = 0U; i < MAX_CURRENT_HTTP_CONCURRENT_REQUESTS_NUM; i++)
        {
            current = g_HTTPSERVER_MOCK_server_connections[i].cache;
            while (NULL != current)
            {
                if (NULL != current->data)
                {
                    (void)CAPTRANS_TEST_FREE(current->data);
                    current->data = NULL;
                }

                prev = current;
                current = current->next;
                (void)CAPTRANS_TEST_FREE(prev);
            }

            g_HTTPSERVER_MOCK_server_connections[i].cache = NULL;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

SYSTEM_STATUS HTTPSERVER_API_Close_Socket(HTTPSERVER_API_Connection_t conn)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("HTTPSERVER_API_Close_Socket");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(conn);

    if (true == g_httpserver_mock_criteria.close_socket_fail)
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Negative test."));
        status = HTTPSERVER_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}


SYSTEM_STATUS HTTPSERVER_API_GetQuery(HTTPSERVER_API_Connection_t conn,
                                      char ** query,
                                      size_t * query_len)
{

    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("HTTPSERVER_API_GetQuery");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == query) ||
            (NULL == query_len))
    {
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID,("Invalid parameters "));
        status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        printf("\n RSH: HTTPSERVER_API_GetQuery hardcoding \n");
        *query = "playSessionID=1";
        *query_len = strlen(*query);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
    return status;
}

