#ifndef HTTP_SOCKET_H
#define HTTP_SOCKET_H
#if defined(__cplusplus)
extern "C"
{
#endif
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "httpcevt.h"
#include <string.h>
#include "apixdbg.h"
#include "coredbg.h"
#include "SocketClass.h"

#ifdef CORE_IP_SMALL_BUFF_RECV_SIZE
#define SMALL_RECV_SIZE (CORE_IP_SMALL_BUFF_RECV_SIZE)
#else
#define SMALL_RECV_SIZE ((20*1024)/8) /*20Kilo bits pers tick*/
#endif


typedef struct _http_socket_object
{
    USHORT                  socket_idle_timer;
    UBYTE                   max_number_of_addresses;
    UBYTE                   current_address_index;
    BOOLEAN                 close_sock_pending;
    BOOLEAN                 sock_connect_in_progress;
    BOOLEAN                 IsSecureSocket;  
    BOOLEAN                 read_small_chunks;       /* Set to false when need to read leass data for low priority session */
    HTTP_DOWNLOAD_PRIORITY  download_priority;       
    BOOLEAN                 persistent_conn_used;     /* indicates whether persistent connection used or not */
    ADDR_OBJECT             address[MAX_HTTP_DNS_ADDRESSES_SUPPORTED];    
    BOOLEAN                 http_is_streaming_data;
    SOCKET_OBJECT           socket_obj;    
}HTTP_SOCKET_OBJECT;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
SOCKET_STATUS CreateHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj, NW_DEV_TYPE *http_int_pref);
SOCKET_STATUS SetHttpSocketOption(HTTP_SOCKET_OBJECT *http_sock_obj, NW_DEV_TYPE *http_int_pref);
#else
SOCKET_STATUS CreateHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj);
SOCKET_STATUS SetHttpSocketOption(HTTP_SOCKET_OBJECT *http_sock_obj);
#endif
SOCKET_STATUS ConnectHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj);
SOCKET_STATUS RecvHttpData(HTTP_SOCKET_OBJECT *http_sock_obj,MEMORY_OBJECT *memory_obj);
//SOCKET_STATUS SendHttpData(HTTP_SOCKET_OBJECT *http_sock_obj,MEMORY_OBJECT *memory_obj);
SOCKET_STATUS DestroyHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj);
void SetRecvBufferSize(HTTP_SOCKET_OBJECT *http_sock_obj);
SOCKET_STATUS GetHttpSocketOption(HTTP_SOCKET_OBJECT *http_sock_obj);
SOCKET_STATUS DoHttpSocketIoctl(HTTP_SOCKET_OBJECT *http_sock_obj);
SOCKET_ERROR_VALUE ConvertLastErrorToSocketError(int last_err);
void ConvertSocketErrorToHttpError(SOCKET_ERROR_VALUE SocketError,HTT_RESULT *HttpError);
HTT_RESULT ProcessHttpSocketError(HTTP_SOCKET_OBJECT *http_sock_obj);

SOCKET_STATUS InitializeHttpSocket( HTTP_SOCKET_OBJECT *http_sock_obj);

#if defined(__cplusplus)
}
#endif
#endif
