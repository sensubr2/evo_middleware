#ifndef PROCESSDATA_H
#define PROCESSDATA_H

#if defined(__cplusplus)
extern "C"
{
#endif

/* ANSI includes */

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#include "apixdbg.h"


#include "SocketClass.h"
#include "http_socket.h"

/* Intermodule includes */
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "ofsevent.h"   /* HTTP/OFS events & payloads */
#include "httpcevt.h"   /* HTTPC events & payloads */
#include "coredbg.h"

/* Intramodule includes */
#include "httpctsk.h"   /* HTTPC Task data structure and externals */
#include "httpcint.h"   /* HTTPC intra task function prototypes */
#include "httpsm.h"
#include "http_session_export.h" 





#define HandleObjectLengthAcquiredState     DummyStateHandler
#define HandleIdleState                     DummyStateHandler
#define HandleDisconnectedState             DummyStateHandler
#define HandleObjectLengthKnownState        DummyStateHandler


typedef struct _Maxsockfd_payload_
{
    SOCKET_GROUP_OBJECT *sock_group_obj;
    HTTP_DOWNLOAD_PRIORITY current_priority;
    HANDLE_STATUS  *ret_status;
}MAX_SOCK_FD_PAYLOAD;


typedef void (*HTTP_SESSION_STATE_HANDLER)(SOCKET_GROUP_OBJECT *sock_group_obj,
                                                  HTTP_SESSION *HttpSession,
                                                  USHORT *num_socket_processed);


extern HTTP_SESSION f_session_list[MAX_HTTP_SESSIONS];

HANDLE_STATUS ProcessPriorityData(HTTP_DOWNLOAD_PRIORITY current_priority,
                                    BOOLEAN read_small_chunks);

void HandleDisconnectedState (SOCKET_GROUP_OBJECT *sock_group_obj, HTTP_SESSION * HttpSession,  USHORT * num_sockets_processed);
int CheckIsSocketConnected (SOCKET_OBJECT *socket_obj, HTT_RESULT *result);
void SendRequest (SOCKET_GROUP_OBJECT *sock_group_obj, HTTP_SESSION *HttpSession, USHORT *num_sockets_processed);
void ReadingErrorResponseData (SOCKET_GROUP_OBJECT *sock_group_obj, HTTP_SESSION *HttpSession, USHORT *num_sockets_processed);
void ReadResponseData (SOCKET_GROUP_OBJECT *sock_group_obj, HTTP_SESSION *HttpSession, USHORT *num_sockets_processed);
void HandleObjectLengthKnownState (SOCKET_GROUP_OBJECT *sock_group_obj, HTTP_SESSION *HttpSession, USHORT *num_sockets_processed);



void ReadResponseToMemory (SOCKET_GROUP_OBJECT *sock_group_obj, HTTP_SESSION *HttpSession, USHORT *num_sockets_processed);
void ReadFromSocketToClientMemory (HTTP_SESSION *HttpSession,USHORT *num_sockets_processed);

void ReadChunkDataToHttpInternalMemory (SOCKET_GROUP_OBJECT *sock_group_obj, HTTP_SESSION *HttpSession, USHORT *num_sockets_processed);


void ReadChunkDataToClientMemory (SOCKET_GROUP_OBJECT *sock_group_obj,
                                             HTTP_SESSION *HttpSession,
                                             USHORT *num_sockets_processed);


void HandleObjectLengthAcquiredState (SOCKET_GROUP_OBJECT *sock_group_obj,
                                               HTTP_SESSION *HttpSession,
                                               USHORT *num_sockets_processed);

void HandleIdleState (SOCKET_GROUP_OBJECT *sock_group_obj,
                         HTTP_SESSION *HttpSession,
                         USHORT *num_sockets_processed);                                       


STRATEGY_RET_STATUS GetMaxOfAllSocketFD_Stratergy(HTTP_SESSION *HttpSession, void* strategy_pload);
void GetMaxOfAllSocketFD_Handler(SOCKET_GROUP_OBJECT *sock_group_obj,                                 
                                            HTTP_DOWNLOAD_PRIORITY current_priority,
                                            HANDLE_STATUS  *status,HTTP_SESSION *HttpSession);                         
                                       
void GetMaxOfAllSocketFD (SOCKET_GROUP_OBJECT *sock_group_obj,
                                 HANDLE_STATUS *status,
                                 HTTP_DOWNLOAD_PRIORITY current_priority);

BOOLEAN IsAnySocketReadyForReadWrite (SOCKET_GROUP_OBJECT *sock_group_obj,
                                                HANDLE_STATUS *handle_status,
                                                HTTP_DOWNLOAD_PRIORITY current_priority);
                                                
void CreateSocketGroupObject(SOCKET_GROUP_OBJECT **sock_group_obj);
void DestroySocketGroupObject(SOCKET_GROUP_OBJECT *sock_group_obj);

INLINE BOOLEAN IsSocketIdleTimerValid(HTTP_SOCKET_OBJECT *http_socket_object);
BOOLEAN IsIdleTimerValid (HTTP_SESSION *HttpSession);
INLINE void ResetIdleTimer (HTTP_SESSION *HttpSession);
INLINE void ResetSocketIdleTimer(HTTP_SOCKET_OBJECT *http_socket_object);
INLINE void IncrementSocketIdleTimer(HTTP_SOCKET_OBJECT *http_socket_object);
void IncrementIdleTimer (HTTP_SESSION *HttpSession);


#if defined(__cplusplus)
}
#endif


#endif                                 

