#ifndef HTTP_SM_H
#define HTTP_SM_H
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
#include <string.h>

/* Intermodule includes */
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "ofsevent.h"   /* HTTP/OFS events & payloads */

#include "http_session_internal.h"
#include "http_session_export.h"
#include "httpcevt.h"   /* HTTPC events & payloads */
#include "coredbg.h"

#include "httphdr_stream.h"
#include "httphdr_cache.h"
#include "http_url.h"
#include "http_header.h"

/* Intramodule includes */
#include "httpctsk.h"   /* HTTPC Task data structure and externals */
#include "httpcint.h"   /* HTTPC intra task function prototypes */

#include "httpresponseprocessor_export.h"


#define CONVERT_TIMERTICKS_TO_TIMEOUT(timer_ticks)  (timer_ticks * RTC_TIMER_TICKS * RTC_TIMER_UNITS_MS)

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
#define VALID_SOCKET_SESSION_STATE(session_state) ((session_state >= DISCONNECTED) && (session_state <= IDLE))

#define MAX_ADDR_LEN 40
#define INVALID_STATUS_CODE 999 /*To Terminate the Response Handler*/

#ifdef CORE_IP_SMALL_BUFF_RECV_SIZE
#define SMALL_RECV_SIZE (CORE_IP_SMALL_BUFF_RECV_SIZE)
#else
#define SMALL_RECV_SIZE ((20*1024)/8) /*20Kilo bits pers tick*/
#endif


/***********************************
  Local variables
************************************/

extern HTTP_SESSION f_session_list[MAX_HTTP_SESSIONS];


/***********************************
FUNCTION Prototypes
************************************/
extern STATUS RemoveDNSSessionRequest(OBJ_TAG obj_tag);
MEMORY_TAG CopySessionDetailsForRetry(HTTP_SESSION *HttpSession);
HANDLE_STATUS ProcessPriorityData(HTTP_DOWNLOAD_PRIORITY current_priority,
                                   BOOLEAN max_session_buffer);
int GetPeerNameIPV4(int socket_number, ADDR_OBJECT *peer_addr);
int RecvSocket(HTTP_SESSION *HttpSession,char *bufferPtr,int bufferLength,int flags);
int SendSocket(SOCKET_OBJECT *socket_obj,MEMORY_OBJECT *mem_object);
void InitMemoryObjectToDefault (MEMORY_OBJECT *mem_obj);
void InitResponseHeaderToDefault (HTTP_RESPONSE_HEADER *resp_hdr);

void HandleTimerSettingFailure(void);
void UpdateHttpObject( HTTP_SESSION *HttpSession,HTT_RESULT HttpError);
void HandleServerAbortError_RetryPersistentConnectionSocket(HTTP_SESSION *HttpSession);
void HandleServerAbortError(HTTP_SESSION *HttpSession);
void CloseSessionAndDispatchNext(HTTP_SESSION *HttpSession, BOOLEAN decrement, BOOLEAN security_used);
void HandelRecieveError(HTTP_SESSION *HttpSession, int rx_bytes);
void UpdateNumberOfBytesReadToClientBuffer (RESPONSE_BUFFER_OBJECT *resp_buff, int rx_bytes);
void HandleValidResponseReceived(HTTP_SESSION *HttpSession, int rx_bytes);
void TidySocketConnection(HTTP_SESSION *HttpSession);
void SendReadObjResponse(HTTP_SESSION *HttpSession,HTTP_READ_STATUS rpt_status);
void SessionFailed(HTTP_SESSION *HttpSession, STATUS status);
void MoveSessionData(HTTP_SESSION *HttpSession, ULONG byte_count);
void AcquiringObjectLength(HTTP_SESSION *HttpSession);
void AwaitingResponse(HTTP_SESSION *HttpSession);
void SendHttpData(HTTP_SESSION *HttpSession);
void AcquireDataToOFSMemory(HTTP_SESSION *HttpSession);
void ReadingObjectData(char *buff_ptr, HTTP_SESSION *HttpSession);
void IsNetworkDownOrAquisitionTimedOut(HTTP_SESSION *HttpSession);
void PrintAddressEntries(HTTP_SESSION *HttpSession);
void CopyNonChunkedEncodedDataToClientBuffer(HTTP_SESSION *HttpSession);
void AcquiringChunkedObject(HTTP_SESSION *HttpSession);
void ProcessSocketsOnTimerExpiry(void);
void AcquireDataToClientMemory(HTTP_SESSION *HttpSession);
void PrintHTTPResponseHeader (HTTP_SESSION *HttpSession);
void HandleFileReceptionComplete(HTTP_SESSION *HttpSession);
void HandleBufferReceptionComplete(HTTP_SESSION *current_session);
                         
STATUS GetMemoryForResponseHeader(HEADER_BUFFER_OBJECT *buff_obj);
STATUS CE_GetMemoryForResponseHeader (HEADER_BUFFER_OBJECT *buff_obj);
STATUS CE_ReadResponseHeader (HEADER_BUFFER_OBJECT *hdr_buff_obj, SOCKET_OBJECT *socket_obj);


STATUS ConnectSocket(HTTP_SESSION *HttpSession,ADDR_OBJECT addr);
STATUS LoadSessionBuffer(HTTP_SESSION *HttpSession);
STATUS ReadResponseFromSocket(HTTP_SESSION *HttpSession);
STATUS GetBufferChainResidue(HTTP_SESSION *HttpSession,
                                 char **buffer_ptr,
                                 USHORT *buffer_residue);
STATUS MoveToBufferChain(HTTP_SESSION *HttpSession, ULONG length);
STATUS ReadChunkDataCrlf(HTTP_SESSION *HttpSession);
STATUS ReadTrailerHeaders(HTTP_SESSION *HttpSession);
STATUS ReadChunkSizeData(HTTP_SESSION *HttpSession);
STATUS AcquireChunkSizeData(HTTP_SESSION *HttpSession);
STATUS AcquireChunkData(HTTP_SESSION *HttpSession);
STATUS AcquireChunkDataCrlf(HTTP_SESSION *HttpSession);
STATUS AcquireTrailerHeaders(HTTP_SESSION *HttpSession);
STATUS AcquireNonChunkedData(HTTP_SESSION *HttpSession);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
STATUS ConnectAddressesFromCurrentIndx(HTTP_SESSION *HttpSession, NW_DEV_TYPE *http_int_pref);
#else
STATUS ConnectAddressesFromCurrentIndx(HTTP_SESSION *HttpSession);
#endif
STATUS CopyChunkedDataToClientBuffer(HTTP_SESSION *HttpSession);
STATUS CloseSockAndTryRemainingAddresses(HTTP_SESSION *HttpSession);
STATUS GetSessionHeaderMemory (HEADER_BUFFER_OBJECT *buffer);
STATUS ReadResponseHeader (HEADER_BUFFER_OBJECT *hdr_buff_obj, SOCKET_OBJECT *socket_obj);
STATUS ValidateAddressPortForIPV4 (ADDR_OBJECT *peer_addr,ADDR_OBJECT *address);
BOOLEAN IsSocketConnected(SOCKET_OBJECT *sock_obj);
BOOLEAN IsPollTimerRequired(void);
BOOLEAN IsActiveSocketSession(HTTP_SESSION *current_session);
HTTP_TIME_STAMP CalculateCacheLifeTime(CACHE_CONTROL_VALUE *cache_control_info);

STRATEGY_RET_STATUS IsPolltimerExpiredStrategy(HTTP_SESSION * current_session, void *strategy_args);
STRATEGY_RET_STATUS InitHttpSessionToDefault(HTTP_SESSION * current_session, void *strategy_args);

STATUS GetHttpSecurityScheme(OBJ_TAG obj_tag, BOOLEAN *security_scheme);
    
/*INLINE Functions*/
INLINE void CopyCurrentAddressToSocketObject(SOCKET_OBJECT   *socket_obj, HTTP_SOCKET_OBJECT *http_socket_object);
INLINE void ConnectAddressesFromCurrentIndx_DestroySocketObjectAndMoveAhead(HTTP_SOCKET_OBJECT *http_socket_object);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
INLINE STATUS CopyAddressAndConnectSocketFromCurrentIndex(HTTP_SOCKET_OBJECT *http_socket_object, SOCKET_OBJECT *socket_obj, NW_DEV_TYPE *http_int_pref);
#else
INLINE STATUS CopyAddressAndConnectSocketFromCurrentIndex(HTTP_SOCKET_OBJECT *http_socket_object, SOCKET_OBJECT *socket_obj);
#endif
INLINE HTT_RESULT SessionFailed_GetResult(STATUS status);
INLINE void HandleServerAbortError_closeCurrentSessionSocket(HTTP_SESSION *HttpSession);
INLINE void closeCurrentSessionAndRequestRetry(HTTP_SESSION *HttpSession, MEMORY_TAG memory_tag);
INLINE HEADER_RESPONSE_HANDLER* GetCurrentSessionResponseHandler(HTTP_SESSION *HttpSession);
INLINE void InitCacheControlInfo(CACHE_CONTROL_VALUE *cache_control_info);
INLINE void InitAuthDetails(HTTP_AUTHENTICATION *auth_details);
INLINE void InitContentDetails(HTTP_CONTENT *content);
INLINE void InitKeepAliveDetails(HTTP_KEEP_ALIVE *keep_alive);
INLINE void InitVersionInfo(HTTP_VERSION *version);
INLINE void InitCookie(COOKIE_OBJECT *cookie);
INLINE void InitNewLocationURL(HTTP_REDIRECTED_URL *new_url);
INLINE void InitContentType(HTTP_CONTENT_TYPE *content_type);
INLINE void InitResponseBufferObj(RESPONSE_BUFFER_OBJECT *resp_buff_obj);
INLINE void InitHeaderBufferObj(HEADER_BUFFER_OBJECT *header_buff_obj);
STRATEGY_RET_STATUS IsPolltimerRequiredStrategy(HTTP_SESSION * HttpSession, void *strategy_args);
INLINE BOOLEAN IsSocketClosurePending(HTTP_SOCKET_OBJECT * http_socket_object);
void ResetHttpSocketObject(HTTP_SOCKET_OBJECT * http_socket_object);
STATUS RecvHeader (HEADER_BUFFER_OBJECT *hdr_buff_obj, SOCKET_OBJECT *socket_obj);
void CopySocketDetailsForRetry(HTTP_REQUEST *http_req,HTTP_SOCKET_OBJECT *http_socket_object);
void CopyAcquisitionParamForRetry(HTTP_EXTRA_PARAMS *xtra_params,HTTP_ACQUISITION_PARAMS *acq_params);
void CopySessionToNewRequest(HTTP_REQUEST *http_req,HTTP_SESSION *HttpSession);
void InitializeContentContinueCount(HTTP_RESPONSE_HEADER *parsed_response);
BOOLEAN IsLastChunkRequired(HTTP_ACQUISITION_PARAMS *acq_params);

BOOLEAN IsLastChunkRequired(HTTP_ACQUISITION_PARAMS *acq_params);


#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
INLINE BOOLEAN IsNetworkInterfaceDown( IP_IF_TYPE   ifType);
#else
INLINE BOOLEAN IsNetworkInterfaceDown(void);
#endif

INLINE BOOLEAN IsSocketTimedOutAtProcessingState(HTTP_SESSION * HttpSession);
void GetDateAsTimeStamp(CACHE_CONTROL_VALUE *cache_control_info);
INLINE BOOLEAN IsMaxAgeFieldValid(CACHE_CONTROL_VALUE *cache_control_info);
INLINE BOOLEAN IsExpireFieldValid(CACHE_CONTROL_VALUE *cache_control_info);


INLINE BOOLEAN IsKeepAliveValid(HTTP_KEEP_ALIVE *keep_alive);
USHORT GetSocketTimeOutValueAtIdleState(HTTP_SESSION *HttpSession);
INLINE BOOLEAN IsNetworkInterfaceDown();
BOOLEAN IsSocketTimedOutAtIdleState(HTTP_SESSION *HttpSession);
INLINE BOOLEAN IsConnectInProgress(HTTP_SESSION *HttpSession);
BOOLEAN IsRedirectionPossible(HTTP_SESSION *HttpSession);

/**********************End of Prototypes***************************/


#if defined(__cplusplus)
}
#endif
#endif
