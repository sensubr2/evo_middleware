#ifndef HTTP_SESSION_EXPORT_H__
#define HTTP_SESSION_EXPORT_H__

#if defined(__cplusplus)
extern "C"
{
#endif

/*! \brief  HTTP close socket function pointer, based on the session state */
typedef void (*HTTP_CLOSE_SOCKET_FNPTR)(HTTP_SESSION *HttpSession);
typedef struct tag_persitent_conn_payload
{
   /*Input argument for iterative function*/
   ADDR_OBJECT *addresses_to_match;
   UBYTE number_of_address;
   /*output arguments from iterative function*/
   UBYTE match_index;
   ADDR_OBJECT peer_address;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
   NW_DEV_TYPE nw_pref_setting;
#endif
}PERSITENT_CONN_STRATEGY_PLOAD;
typedef enum strategy_ret_status
{
   CONTINUE,
   BREAK_WITH_SUCCESS,
   BREAK_WITH_FAILURE
}STRATEGY_RET_STATUS;
typedef struct oldest_idle_connection_strategy_pl
{
   HTTP_SESSION *oldest_idle_session;
   ULONG older_idle_timer_val;
}OLDEST_IDLE_CONNECTION_STRATEGY_PLOAD;

#define INVALID_MATCHING_INDEX 0xFF

typedef STRATEGY_RET_STATUS (*PSESSIONSTRATEGY)(HTTP_SESSION *current_session, void *strategy_args);

/*Function Prototypes*/


HTTP_SESSION * IterateThroughSocketSessionsTo(PSESSIONSTRATEGY strategy, void * strategy_args);

STRATEGY_RET_STATUS MatchAbortObjectIdFromOfsPayload(HTTP_SESSION * current_session, void *strategy_args);
STRATEGY_RET_STATUS IsPsessionObjectIdMatchWithPayloadObjectId(HTTP_SESSION *HttpSession, HTTP_PL_READ_OBJECT *payload);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
STATUS ConnectSocketSession(HTTP_SESSION **HttpSession,
                                           ADDR_OBJECT *addr,
                                           UBYTE addr_count,
                                           BOOLEAN security_used,
                                           BOOLEAN http_is_streamingdata,
                                           NW_DEV_TYPE *http_int_pref);
#else

STATUS ConnectSocketSession(HTTP_SESSION **HttpSession,
                                    ADDR_OBJECT *addr,
                                    UBYTE addr_count,
                                    BOOLEAN security_used,
                                    BOOLEAN http_is_streamingdata);
#endif

STATUS PrepareSocketSessionForReuse(HTTP_SESSION *socket_session_to_reuse, 
                                              BOOLEAN security_used, 
                                              SOCKET_TYPE socket_type, 
                                                ADDR_OBJECT *local_addr, UBYTE addr_count);
                                                

void CloseCurrentSessionAndDispatchNext(HTTP_SESSION *HttpSession);
void ActionAbortObject(HTTP_PL_ABORT_OBJECT *payload);
void CopyRemainingDataAndMoveState(HTTP_SESSION *HttpSession,  HTTP_PL_READ_OBJECT *payload);
void ActionHttpReadObj(HTTP_PL_READ_OBJECT *payload);
void CloseSessionAndNotifyClient(HTTP_SESSION *HttpSession, HTTP_PL_CLOSE_COMM_LINK *payload);
void CloseAllSocketsOfClient(HTTP_PL_CLOSE_COMM_LINK *payload);
void HandleCompleteDataDownloadedWithHeader(HTTP_SESSION *HttpSession, ULONG object_file_total_size);
void InitialiseHttpSocketObjectForReuse(HTTP_SOCKET_OBJECT *current_session_socket_object, 
                                                SOCKET_TYPE socket_type, 
                                                ADDR_OBJECT *local_addr, UBYTE addr_count);


#if defined(__cplusplus)
}
#endif

#endif
