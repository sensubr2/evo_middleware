/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*  Description         : Middleware wrapper interface implementation for HTTP Server functionality.
*
******************************************************************************
*
*  Task/Module Name    : http server agent
*  File Name		   : hsa_httpserver_util.h
*  Description		   : Generic Platform interfaces
*
******************************************************************************/
/* Number of bits in a file offset, on hosts where this is settable. */
#define _FILE_OFFSET_BITS 64

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <errno.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <stropts.h>
#include <poll.h>

/* General Includes */
#include "type.h"

/* API Includes */
#include "apitype.h"

#include "system_common.h"
#include "httpserver_types.h"
#include "httpserver_api.h"

#include "hsa_api.h"
#include "hsa_int.h"
#include "hsa_httpserver_util.h"
#include "hsa_os_util.h"
#include "hsa_mem_util.h"
#include "hsa_config_util.h"

#define HSA_HTTPSERVER_MAX_REG_URI                 (1)
#define HSA_HTTPSERVER_MAX_URI_LEN                 (1024)
#define HSA_MAX_RESP_CHUNK_SIZE_IN_BYTES           (4*1024) /* size alligned to linux socket buffer size*/
#define HSA_HTTPSERVER_DEFAULT_IP_ADDR             "0.0.0.0"
#define HSA_HTTPSERVER_DEFAULT_PORT                (80U)
#define HSA_HTTPSERVER_MAX_POLL_TIMEOUT            (-1) /* in milli seconds */


typedef struct _HSA_HTTPSERVER_REG_URI_
{
    uint8_t uri[HSA_HTTPSERVER_MAX_URI_LEN];
    uint16_t uri_len;
    HTTPSERVER_API_PBag_t pbag;
    HSA_HTTPSERVER_UTIL_RequestNotificationCB cb_fn;
    bool is_used;
}HSA_HTTPSERVER_REG_URI;

static HSA_HTTPSERVER_REG_URI f_hsa_httpserver_reg_uri_arr[HSA_HTTPSERVER_MAX_REG_URI];

static bool f_hsa_httpserver_is_initialized = false;

static HSA_MUTEX f_httpServer_mutex = HSA_INVALID_MUTEX;

/* static function declarations */

static void RegisterUriCB (HTTPSERVER_API_Connection_t conn,
                                 HTTPSERVER_API_CB_STATUS_t cb_status,
                                 HTTPSERVER_API_UserData_t user_data);

static bool IsSocketReadyForWrite(_in_ short revents,
                          _in_ short expected_event);


static HSA_INT_STATUS SendBuffer(_in_ int socket_fd,
                     _in_ const char* buffer,
                     _in_  int num_bytes_to_send,
                     _out_ int* p_send_bytes);

static bool IsSocketReadyForWrite(_in_ short revents,
                          _in_ short expected_event)
{
    HSA_DECLARE_FUNCTION("IsSocketReadyForWrite");
    HSA_ENTRY();

    bool res;
    if (revents & (POLLERR | POLLHUP | POLLNVAL))
    {
        res = false;
    }
    else if (revents & expected_event)
    {
        res = true;
    }
    else
    {
    /* shouldn't happen */
        res = false;
    }
    HSA_DBG_LOW(("retVal:%d",res));
    return res;
}

static HSA_INT_STATUS SendBuffer(_in_ int socket_fd,
                     _in_ const char* buffer,
                     _in_  int num_bytes_to_send,
                     _out_ int* p_send_bytes)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_OK;
    struct pollfd      fds[1];
    int         res =0;
    int         poll_res  = 0;
    int         num_fds   = 0;
    int         m_send_timeout = HSA_HTTPSERVER_MAX_POLL_TIMEOUT;

    *p_send_bytes = 0;

    fds[num_fds].fd = socket_fd;
    fds[num_fds].events = (unsigned)POLLOUT;
    fds[num_fds].revents = 0;
    num_fds++;

    while (*p_send_bytes < num_bytes_to_send)
    {
        res =0;

        HSA_DBG_LOW(("going to poll, num_bytes_to_send = %d, p_send_bytes = %d, timeout = %d" ,
                        num_bytes_to_send,
                        *p_send_bytes,
                        m_send_timeout));

        poll_res = poll(fds, num_fds, m_send_timeout);  /*if we didn't get data during the timeout than
                                       this is EOF and we should return */
        HSA_DBG_LOW(("poll returned with poll_res = %d while timeout =%d", poll_res, m_send_timeout));

        if(poll_res > 0)
        {
            if ((fds[0].fd == socket_fd) && fds[0].revents)
            {
                if (IsSocketReadyForWrite(fds[0].revents, POLLOUT))
                {
                    HSA_DBG_LOW(("can send to socket"));
                    res = send(socket_fd, buffer + *p_send_bytes, num_bytes_to_send - *p_send_bytes, 0);
                    if(res == -1)
                    {
                        if ((errno == EINTR) || (errno == EAGAIN) || (errno == EWOULDBLOCK))
                        {
                            HSA_DBG_LOW(("interrupt in the network send request occurred,trying to"
                                                       "send again. errno = %d",errno));
                            status = HSA_INT_STATUS_OK;
                        }
                        else
                        {
                            HSA_DBG_LOW(("Failed to send. errno = %d", errno));
                            status = HSA_INT_STATUS_ERROR;
                            break;
                        }
                    }
                    else
                    {
                        status = HSA_INT_STATUS_OK;
                    }
                }
                else if (fds[0].revents & POLLHUP)
                {
                    /* poll returned client hangup, POLLOUT and POLLHUP are mutually exclusive */
                    HSA_DBG_LOW(("PEER CLOSED THE CONNECTION !!!!!!"));
                    status = HSA_INT_STATUS_ERROR;
                    break;
                }
                else
                {
                    /* poll returned error event */
                    HSA_ERROR(("Poll on socket-fd returned error event    - poll's revevnts = %p", fds[0].revents));
                    status = HSA_INT_STATUS_ERROR;
                    break;
                }
            }
        }
        else if(poll_res == 0)
        {
            HSA_ERROR(("poll returns with ZERO. timeout"));
            /* cannot send all data on the socket fd, poll call was timed out,
                   we have to return back to the client with error*/
            status = HSA_INT_STATUS_ERROR;
            break;
        }
        else
        {
            /* error occurred in the poll machanisim */
            HSA_ERROR(("FATAL ERROR poll returned err. errno = %d",errno));
            status = HSA_INT_STATUS_ERROR;
        }

        HSA_DBG_LOW(("p_send_bytes = %d, res = %d, after addtion will be %d",
                *p_send_bytes,
                res,
                *p_send_bytes + res));

        *p_send_bytes += res;
    }
    return status;
}



/*******************************************************************************
 *
 *  Function Name : RegisterUriCB
 *  Description   : This function is registered with http for uri callback.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void RegisterUriCB(HTTPSERVER_API_Connection_t conn,
                                 HTTPSERVER_API_CB_STATUS_t cb_status,
                                 HTTPSERVER_API_UserData_t user_data)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    HSA_HTTPSERVER_REG_URI *p_reg_uri = NULL;
    HSA_HTTPSERVER_CONN_HANDLE handle = 0;

    HSA_DECLARE_FUNCTION("RegisterUriCB");
    HSA_ENTRY();

    if (cb_status == HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED)
    {
        p_reg_uri = (HSA_HTTPSERVER_REG_URI*)user_data;

        status = HSA_OS_UTIL_MutexLock(f_httpServer_mutex);

        if(status == HSA_INT_STATUS_OK)
        {
            if(p_reg_uri != NULL)
            {
                if(p_reg_uri->is_used == true)
                {
                    handle = (HSA_HTTPSERVER_CONN_HANDLE)conn;
                    (void)p_reg_uri->cb_fn(handle);
                }
            }
            else
            {
                 HSA_ERROR(("invalid input , p_reg_uri is NULL "));
                 status = HSA_INT_STATUS_INVALID_PARAM;
            }

            (void)HSA_OS_UTIL_MutexUnlock(f_httpServer_mutex);
        }
        else
        {
            HSA_ERROR(("HSA_OS_UTIL_CreateMutex failed"));
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_PORT_Init
 *  Description   : initializes http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_Init (void)
{
    SYSTEM_STATUS sys_status = HTTPSERVER_API_STATUS_OK;
    HSA_INT_STATUS status = HSA_INT_STATUS_OK;

    HSA_DECLARE_FUNCTION("HSA_HTTPSERVER_UTIL_Init");
    HSA_ENTRY();

    if((f_httpServer_mutex == HSA_INVALID_MUTEX) && (f_hsa_httpserver_is_initialized == false))
    {
        status = HSA_OS_UTIL_CreateMutex(&f_httpServer_mutex);

        if(status == HSA_INT_STATUS_OK)
        {
            sys_status = HTTPSERVER_API_Init();

            if (sys_status == HTTPSERVER_API_STATUS_OK)
            {
                f_hsa_httpserver_is_initialized = true;
            }
            else
            {
                HSA_ERROR(("HTTPSERVER_API_Init failed with status = %d",sys_status));
                (void) HSA_OS_UTIL_DestroyMutex(f_httpServer_mutex);
                status = HSA_INT_STATUS_ERROR;
            }
        }

    }

    HSA_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_Term
 *  Description   : terminates http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_Term (void)
{
    SYSTEM_STATUS sys_status = HTTPSERVER_API_STATUS_OK;
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;

    HSA_DECLARE_FUNCTION("HSA_HTTPSERVER_UTIL_Term");
    HSA_ENTRY();

    if(f_hsa_httpserver_is_initialized == true)
    {
        sys_status = HTTPSERVER_API_Term();

        if(sys_status == HTTPSERVER_API_STATUS_OK)
        {
            if(f_httpServer_mutex != HSA_INVALID_MUTEX)
            {
                status = HSA_OS_UTIL_DestroyMutex(f_httpServer_mutex);
                f_httpServer_mutex = HSA_INVALID_MUTEX;
                f_hsa_httpserver_is_initialized = false;
            }
        }
        else
        {
            status = HSA_INT_STATUS_ERROR;
            HSA_ERROR(("HTTPSERVER_API_Term failed with sys_status = %d",sys_status));
        }
    }

    HSA_EXIT(status);
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_RegisterUri
 *  Description   : registers given Uri with http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_RegisterUri(_in_ uint8_t *p_uri,
                                                 _in_ uint16_t uri_len,
                                                  _in_ HSA_HTTPSERVER_UTIL_RequestNotificationCB p_cb_func)
{
    HSA_HTTPSERVER_REG_URI *p_reg_uri = NULL;
    SYSTEM_STATUS sys_status = HTTPSERVER_API_STATUS_OK;
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    uint16_t loop_index = 0;

    HSA_DECLARE_FUNCTION("HSA_HTTPSERVER_PORT_RegisterUri");
    HSA_ENTRY();

    status = HSA_OS_UTIL_MutexLock(f_httpServer_mutex);

    if(status == HSA_INT_STATUS_OK)
    {
        do
        {
            if ((p_uri == NULL) || (p_cb_func == NULL) || (uri_len == 0))
            {
                status = HSA_INT_STATUS_INVALID_PARAM;
                HSA_ERROR(("Invalid input params.(p_uri == NULL) || (p_cb_func == NULL)"));
                break;
            }

            if (f_hsa_httpserver_is_initialized == false)
            {
                status = HSA_INT_STATUS_ILLEGAL_OPERATION;
                HSA_ERROR(("f_hsa_httpserver_is_initialized is false , it should be true by now"));
                break;
            }

            /* Get free registered URI array element*/
            for (loop_index = 0; loop_index < HSA_HTTPSERVER_MAX_REG_URI; loop_index++)
            {
                if (f_hsa_httpserver_reg_uri_arr[loop_index].is_used == false)
                {
                    p_reg_uri = &(f_hsa_httpserver_reg_uri_arr[loop_index]);
                    break;
                }
            }

            if (p_reg_uri == NULL)
            {
                status = HSA_INT_STATUS_ERROR;
                HSA_ERROR(("array element not free for registering uri or max value reached"));
                break;
            }

            sys_status = HTTPSERVER_API_PBAG_Create(&p_reg_uri->pbag);

            if (sys_status != HTTPSERVER_API_STATUS_OK)
            {
                HSA_ERROR(("HTTPSERVER_API_PBAG_Create is failed with status [%d]",sys_status));
                status = HSA_INT_STATUS_ERROR;
                break;
            }

            sys_status = HTTPSERVER_API_PBAG_SetParam_Uri(p_reg_uri->pbag, (char*)p_uri);

            if (sys_status != HTTPSERVER_API_STATUS_OK)
            {
                HSA_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri is failed with status [%d]",sys_status));
                status = HSA_INT_STATUS_ERROR;
                (void)HTTPSERVER_API_PBAG_Destroy(p_reg_uri->pbag);
                break;
            }

            sys_status = HTTPSERVER_API_PBAG_SetParam_UriCb(p_reg_uri->pbag, RegisterUriCB);

            if (sys_status != HTTPSERVER_API_STATUS_OK)
            {
                HSA_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb is failed with status [%d]",sys_status));
                status = HSA_INT_STATUS_ERROR;
                (void)HTTPSERVER_API_PBAG_Destroy(p_reg_uri->pbag);
                break;
            }

            sys_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(p_reg_uri->pbag, (HTTPSERVER_API_UserData_t)p_reg_uri);

            if (sys_status != HTTPSERVER_API_STATUS_OK)
            {
                HSA_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data is failed with status [%d]",sys_status));
                status = HSA_INT_STATUS_ERROR;
                (void)HTTPSERVER_API_PBAG_Destroy(p_reg_uri->pbag);
                break;
            }

            sys_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(p_reg_uri->pbag, (char*)HSA_HTTPSERVER_DEFAULT_IP_ADDR);

            if (HTTPSERVER_API_STATUS_OK != sys_status)
            {
                HSA_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr is failed with status [%d]",sys_status));
                status = HSA_INT_STATUS_ERROR;
                (void)HTTPSERVER_API_PBAG_Destroy(p_reg_uri->pbag);
                break;
            }

            sys_status = HTTPSERVER_API_PBAG_SetParam_Port(p_reg_uri->pbag, HSA_HTTPSERVER_DEFAULT_PORT);

            if (HTTPSERVER_API_STATUS_OK != sys_status)
            {
                HSA_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port is failed with status [%d]",sys_status));
                status = HSA_INT_STATUS_ERROR;
                (void)HTTPSERVER_API_PBAG_Destroy(p_reg_uri->pbag);
                break;
            }

            sys_status = HTTPSERVER_API_Register_Uri_CB(p_reg_uri->pbag);

            if (sys_status != HTTPSERVER_API_STATUS_OK)
            {
                HSA_ERROR(("HTTPSERVER_API_Register_Uri_CB is failed with status [%d]",sys_status));
                status = HSA_INT_STATUS_ERROR;
                (void)HTTPSERVER_API_PBAG_Destroy(p_reg_uri->pbag);
                break;
            }

            strncpy((char*)p_reg_uri->uri,(char*)p_uri,uri_len);
            p_reg_uri->uri[uri_len] = '\0';
            p_reg_uri->uri_len = uri_len;
            p_reg_uri->cb_fn = p_cb_func;
            p_reg_uri->is_used = true;

            status = HSA_INT_STATUS_OK;

        }while(0);

        (void)HSA_OS_UTIL_MutexUnlock(f_httpServer_mutex);
    }
    else
    {
        HSA_ERROR(("HSA_OS_PORT_MutexLock failed"));
    }


    HSA_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_DeRegisterUri
 *  Description   : Deregisters given Uri with http server.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_DeRegisterUri (_in_ uint8_t *p_uri)
{
    HSA_HTTPSERVER_REG_URI *p_reg_uri = NULL;
    HSA_INT_STATUS status = HSA_INT_STATUS_INVALID_PARAM;
    int16_t loop_index = 0;

    HSA_DECLARE_FUNCTION("HSA_HTTPSERVER_PORT_DeRegisterUri");
    HSA_ENTRY();

    if(f_hsa_httpserver_is_initialized == false)
    {
        status = HSA_INT_STATUS_ILLEGAL_OPERATION;
    }
    else if(p_uri == NULL)
    {
        HSA_ERROR(("invalid input param"));
    }
    else
    {
        status = HSA_OS_UTIL_MutexLock(f_httpServer_mutex);

        if(status == HSA_INT_STATUS_OK)
        {
            status = HSA_INT_STATUS_ERROR;

            for (loop_index = 0; loop_index < HSA_HTTPSERVER_MAX_REG_URI; loop_index++)
            {
                p_reg_uri = (HSA_HTTPSERVER_REG_URI*) &f_hsa_httpserver_reg_uri_arr[loop_index];

                if ((p_reg_uri->is_used == true) && (strcmp((char*)p_uri,(char*)p_reg_uri->uri) == 0))
                {
                    (void)HTTPSERVER_API_Unregister_Uri_CB(p_reg_uri->pbag);
                    (void)HTTPSERVER_API_PBAG_Destroy(p_reg_uri->pbag);
                    memset(p_reg_uri,0,sizeof(HSA_HTTPSERVER_REG_URI));
                    status = HSA_INT_STATUS_OK;
                    break;
                }
            }

            (void)HSA_OS_UTIL_MutexUnlock(f_httpServer_mutex);
        }
        else
        {
            HSA_ERROR(("HSA_OS_UTIL_MutexLock failed"));
        }
    }

    HSA_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_GetRequestParams
 *  Description   : Get the http request params
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_HTTPSERVER_UTIL_GetRequestParams (_in_ HSA_HTTPSERVER_CONN_HANDLE handle,
                                                       _out_ HSA_HTTPSERVER_REQ_PARAMS *p_params)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_INVALID_PARAM;
    SYSTEM_STATUS sys_status = HTTPSERVER_STATUS_OK;
    size_t path_len = 0;
    size_t method_len = HSA_HTTPSERVER_MAX_REQ_METHOD_LEN;
    uint8_t *path = NULL;

    HSA_DECLARE_FUNCTION("HSA_HTTPSERVER_UTIL_GetRequestParams");
    HSA_ENTRY();

    if(p_params != NULL)
    {
        sys_status = HTTPSERVER_API_GetPath((HTTPSERVER_API_Connection_t)handle,
                                          (char**)&path, &path_len);

        if((sys_status == HTTPSERVER_STATUS_OK) && (strlen((char*)path) > 0))
        {
            strcpy((char*)p_params->path,(char*)path);

            sys_status = HTTPSERVER_API_GetMethod((HTTPSERVER_API_Connection_t)handle,
                                                (char*)p_params->method, method_len);

            if(sys_status != HTTPSERVER_STATUS_OK)
            {
                status = HSA_INT_STATUS_ERROR;
                HSA_ERROR(("HTTPSERVER_API_GetMethod failed with status 0x%x",sys_status));
            }
        }
        else
        {
            status = HSA_INT_STATUS_ERROR;
            HSA_ERROR(("HTTPSERVER_API_GetPath failed with status 0x%x",sys_status));
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_HTTPSERVER_UTIL_SendResponse
 *  Description   : sends the response buffer with header.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
 HSA_INT_STATUS HSA_HTTPSERVER_UTIL_SendResponse (_in_ HSA_HTTPSERVER_CONN_HANDLE handle,
                                                   _in_ uint8_t *p_header,
                                                   _in_ uint16_t header_len,
                                                   _in_ bool req_valid,
                                                   _in_ HSA_RANGE_PARAM *range_val,
                                                   _in_ uint8_t *path)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_OK;
    int32_t send_bytes = 0;
    int32_t socket_fd = 0;
    int32_t flags = 0;
    uint32_t pending_size = 0;
    unsigned long lSize = 0;
    unsigned long offset = 0;
    uint32_t result = 0;
    unsigned long number_of_bytes_sent = 0;
    char *buffer;
    SYSTEM_STATUS sys_status = HTTPSERVER_STATUS_OK;

    HSA_DECLARE_FUNCTION("HSA_HTTPSERVER_UTIL_SendResponse");
    HSA_ENTRY();

    if((header_len > 0) && (p_header != NULL))
    {
        sys_status = HTTPSERVER_API_Get_Socket((HTTPSERVER_API_Connection_t)handle, &socket_fd);

        if(HTTPSERVER_STATUS_OK == sys_status)
        {

            fcntl(socket_fd, F_GETFL, 0);
            HSA_DBG_LOW(("socket flags equal to %d set NONBLOCKING ", flags));
            fcntl(socket_fd, F_SETFL, flags | (O_NONBLOCK));

            /* Send Response Header */
            status = SendBuffer(socket_fd,(const char*)p_header,header_len,&send_bytes);

            if((status == HSA_INT_STATUS_OK) && (send_bytes > 0)&& (req_valid == true))
            {
                int32_t ifd;
                lSize = range_val->endOffset - range_val->startOffset +1;

                if (-1 == (ifd = open((const char *)path, O_RDONLY))) {
                    HSA_ERROR(("open error %s:%d",NDS_HTTPSERVER_strerror(errno),errno));
                }
                else
                {
                    offset = lseek(ifd, range_val->startOffset, SEEK_SET);
                    HSA_DBG_LOW(("startOffset: %lu lseek offset: %lu  ", range_val->startOffset, offset));

                    // allocate memory to contain the whole file:
                    buffer = (char *) HSA_MEM_UTIL_Malloc (sizeof(uint8_t)*HSA_MAX_RESP_CHUNK_SIZE_IN_BYTES);
                    if (buffer == NULL) {HSA_ERROR (("Memory error"));}

                    pending_size = lSize % HSA_MAX_RESP_CHUNK_SIZE_IN_BYTES;

                    do{
                        memset((char *)buffer,'\0',HSA_MAX_RESP_CHUNK_SIZE_IN_BYTES);
                        if (-1 == (result = read(ifd, (char *)buffer, HSA_MAX_RESP_CHUNK_SIZE_IN_BYTES))) {
                            HSA_ERROR(("read error %s:%d",NDS_HTTPSERVER_strerror(errno),errno));
                            break;
                        }
                        else
                        {
                            /* Send Response Body */
                            if((status = SendBuffer(socket_fd,(const char*)buffer,result,&send_bytes))==HSA_INT_STATUS_OK)
                            {
                                number_of_bytes_sent += send_bytes;
                                HSA_DBG_LOW(("socket_fd[%d], offset + number_of_bytes_sent : %lu", socket_fd, (unsigned long)(offset + number_of_bytes_sent)));
                            }
                            else
                            {
                                break;
                            }
                        }
                    }while(number_of_bytes_sent < (lSize - pending_size));

                    if(pending_size && (number_of_bytes_sent>lSize - HSA_MAX_RESP_CHUNK_SIZE_IN_BYTES))
                    {
                        memset((char *)buffer,'\0',HSA_MAX_RESP_CHUNK_SIZE_IN_BYTES);

                        // obtain file size:
                        if (-1 == (result = read(ifd, (char *)buffer, pending_size))) {
                            HSA_ERROR(("read error %s:%d",NDS_HTTPSERVER_strerror(errno),errno));
                        }
                        else
                        {
                            SendBuffer(socket_fd,(const char*)buffer,result,&send_bytes);
                        }
                    }
                    // terminate
                    close(ifd);
                    if(buffer)HSA_MEM_UTIL_Free((char *)buffer);
                }
            }
            (void)HTTPSERVER_API_Close_Socket((HTTPSERVER_API_Connection_t)handle);
        }
        else
        {
            HSA_ERROR(("HTTPSERVER_API_Get_Socket , sys_status %d",sys_status));
            status = HSA_INT_STATUS_ERROR;
        }
    }
    else
    {
        HSA_ERROR(("Invalid input params ,http header is either null ot header length is zero"));
        /* status is set here ,to avoid compiler warning in non debug mode*/
        status = HSA_INT_STATUS_INVALID_PARAM;
    }
    return status;
}
