#ifndef _HTTP_SESSION_INTERNAL_
#define _HTTP_SESSION_INTERNAL_

#include <string.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apiofs.h"
#include "SocketClass.h"
#include "http_socket.h"
#include "httpcevt.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "httpctsk.h"
#include "api_cmm.h"
#include "cmi_cmm.h"

#include "mem_obj.h"
//#include "socket_mock.h"

#if defined(__cplusplus)
extern "C"
{
#endif



#include "http_session_export.h"



#define VALID_SOCKET_SESSION_STATE(session_state) ((session_state >= DISCONNECTED) && (session_state <= IDLE))



/*brief  Constant table mapping the close socket function pointer,based on the session state */
extern const HTTP_CLOSE_SOCKET_FNPTR closeSocketsSessionStateAction[];



/*Static Functions*/
HTTP_SESSION* GetDisconnectedSocketSession(void);
HTTP_SESSION * FindOldestIdleSocket(void);
HTTP_SESSION * CreateDisconnectedEntryFromOldestIdle(void);
HTTP_SESSION* GetDisconnectedSocketSession(void);
                                                   
STRATEGY_RET_STATUS FindDisconnectedSocketEntry_stragegy(HTTP_SESSION *current_session, void *strategy_pload);

STRATEGY_RET_STATUS FindFirstIdleNonSecureSocket_strategy(HTTP_SESSION *HttpSession, void *strategy_args);
STRATEGY_RET_STATUS FindFirstIdleSecureSocket_strategy(HTTP_SESSION *HttpSession, void *payload);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
STATUS InitializeAndConnectSocketSession(ADDR_OBJECT *addr, 
                                                BOOLEAN security_used, 
                                                BOOLEAN http_is_streamingdata, 
                                                SOCKET_TYPE socket_type, UBYTE copy_count, 
                                                HTTP_SESSION *temp_socket_session,
                                                NW_DEV_TYPE *http_int_pref);
HTTP_SESSION *FindMatchingSocketSession(ADDR_OBJECT *addr,
                                                   UBYTE addr_count,
                                                   BOOLEAN security_used,
                                                   NW_DEV_TYPE *http_int_pref);
HTTP_SESSION* FindSocketSessionWithExistingConnectionAndLoadAddress(ADDR_OBJECT *addresses_to_match, UBYTE number_of_address,  NW_DEV_TYPE *http_int_pref);

#else
STATUS InitializeAndConnectSocketSession(ADDR_OBJECT *addr, 
                                                BOOLEAN security_used, 
                                                BOOLEAN http_is_streamingdata, 
                                                SOCKET_TYPE socket_type, UBYTE copy_count, 
                                                HTTP_SESSION *temp_socket_session);
HTTP_SESSION *FindMatchingSocketSession(ADDR_OBJECT *addr,
                                                   UBYTE addr_count,
                                                   BOOLEAN security_used);
HTTP_SESSION* FindSocketSessionWithExistingConnectionAndLoadAddress(ADDR_OBJECT *addresses_to_match, UBYTE number_of_address);

#endif

STATUS DispatchNextHttpRequest(BOOLEAN decrement, BOOLEAN security_used);
ULONG GetObject_file_total_size(HTTP_SESSION *HttpSession, HTTP_PL_READ_OBJECT *payload);

BOOLEAN GetMatchingAddressIndex(PERSITENT_CONN_STRATEGY_PLOAD *addresses_to_match_pload, 
                                          ADDR_OBJECT *peer_addr,SOCKET_OBJECT *socket_obj);                                             




void InitialisePersistenConnectionStrategy(ADDR_OBJECT *addresses_to_match, 
                                                   UBYTE number_of_address, 
                                                   PERSITENT_CONN_STRATEGY_PLOAD *addresses_to_match_pload);
void CloseCurrentSession(HTTP_SESSION *HttpSession);
void HandleFewBytesReadWIthHeader(HTTP_SESSION *HttpSession,
                                 ULONG left_out_data_length, ULONG object_file_total_size);
void InitializeSocketSessionData(HTTP_SESSION *HttpSession,
                                        ADDR_OBJECT *addr,
                                        UBYTE copy_count,
                                        SOCKET_TYPE socket_type,
                                        BOOLEAN security_used,
                                        BOOLEAN http_is_streamingdata);
STRATEGY_RET_STATUS FindOldestIdleSocketEntry_stragegy(HTTP_SESSION *current_session,
        void *strategy_pload);
void CopyAddressToLocalAdressWithPeerAddressInFirstPlace(ADDR_OBJECT *addr, ADDR_OBJECT *local_addr, 
       ADDR_OBJECT *peer_addr, UBYTE copy_count, UBYTE first_address_index);
        
void CopyAddressFromSourceToDestination(ADDR_OBJECT *source_addr, ADDR_OBJECT* destination_addr, UBYTE number_of_address_to_copy);
void IfPossibleCopyToLocalAddressAndPort(ADDR_OBJECT *temp_address_object, ADDR_OBJECT *temp_local_address_object, UBYTE position_to_copy);
void ReadingObjectData(char *buff_ptr, HTTP_SESSION *HttpSession);
void TidySocketConnection(HTTP_SESSION *HttpSession);
void SendReadObjResponse(HTTP_SESSION *HttpSession,HTTP_READ_STATUS rpt_status);

/*INLINE Functions*/
INLINE void CloseSessionWithoutClosingSocketAndDispatchNextRequest(HTTP_SESSION *HttpSession);
INLINE HTTP_READ_STATUS GetReadStatusForCurrentSession(HTTP_SESSION *HttpSession);
INLINE BOOLEAN IsEntireFileDownloadedWithHeader(ULONG left_out_data_length, ULONG object_file_total_size);
INLINE BOOLEAN IsSocketIdleAndSecure(HTTP_SESSION *HttpSession);
INLINE void CopyFewLeftOutDataToOFSObjectArea(HEADER_BUFFER_OBJECT *headr_buff_obj, 
                                                            RESPONSE_BUFFER_OBJECT *resp_buff_obj, 
                                                            ULONG left_out_data_length);
INLINE void InitIalizeSocketSessionBufferWithPayloadBufferSize(RESPONSE_BUFFER_OBJECT *resp_buff_obj, HTTP_PL_READ_OBJECT *payload);
INLINE ULONG GetTotalBytesReadMinusHeaderLength(HEADER_BUFFER_OBJECT *headr_buff_obj);
INLINE void InitCurrentSessionHttpObjectWithRequiredParameter(SOCKET_TYPE socket_type, 
                                                             ADDR_OBJECT *local_addr,
                                                             UBYTE copy_count, 
                                                             BOOLEAN http_is_streamingdata,
                                                             HTTP_SOCKET_OBJECT *current_session_http_object);
INLINE void CopyPeerAddressToLocalAddress(ADDR_OBJECT *peer_addr, ADDR_OBJECT *temp_local_address_object);
INLINE HEADER_RESPONSE_HANDLER * GetResponseHandlerFromSocketSession(HTTP_SESSION *HttpSession);
INLINE HTTP_SOCKET_OBJECT* GetCurrentSessionHttpObject(HTTP_SESSION *HttpSession);
INLINE HTTP_SESSION * FindFirstDisconnectedEntry(void);
INLINE HTTP_SESSION *FindFirstIdleSecureSocket(void);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
INLINE BOOLEAN CanWeReUseSession(SOCKET_OBJECT *socket_obj, HTTP_SESSION *temp_session, NW_DEV_TYPE nw_pref_setting);
#else
INLINE BOOLEAN CanWeReUseSession(SOCKET_OBJECT *socket_obj, HTTP_SESSION *temp_session);
#endif
INLINE BOOLEAN SocketSessionIsIdleAndNotSecure(HTTP_SESSION *HttpSession);
INLINE BOOLEAN IsPeerAddressAlreadyNotCopied(ADDR_OBJECT *peer_addr, ADDR_OBJECT *temp_address_object);
INLINE HTTP_SOCKET_OBJECT* GetCurrent_session_socket_object(HTTP_SESSION *current_session);


#if defined(__cplusplus)

}
#endif
#endif
