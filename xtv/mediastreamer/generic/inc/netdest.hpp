/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Network destination filter header file

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef NETDEST_HPP
#define NETDEST_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "timer.hpp"
#include "graph_engine.hpp"
#ifdef __cplusplus
extern "C" {
#endif
#include "ms_utils.hpp"

#ifdef __cplusplus
}
#endif

#include "net_tag_header.hpp"

#include "net_container.hpp"
#include "http_net_layer.hpp" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define GARBAGE_SIZE(garbage_info) \
    ((garbage_info).bytes_before + (garbage_info).bytes_after)

/* netdest states */
typedef enum _NETDEST_FSM_STATE
{
    E_NETDEST_FSM_STATE_INVALID = 0,
    E_NETDEST_FSM_STATE_IDLE,
    E_NETDEST_FSM_STATE_WAITING_FOR_OPEN,
    E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED,
    E_NETDEST_FSM_STATE_WAITING_READ_NEEDED,
    E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE,
    E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE,
    E_NETDEST_FSM_STATE_ERROR,
    E_NETDEST_FSM_STATE_CANCELING, /* canceling of socket operation */
    E_NETDEST_FSM_STATE_FINAL_CANCELING,
    E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE,
    E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION,
    E_NETDEST_FSM_STATE_SENDING_RESPONSE_BEFORE_CLOSING,
    E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE,
    E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING,
    E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE,
    E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE,
    E_NETDEST_FSM_STATE_CLIENT_REQUEST_COMPLETED,
    E_NETDEST_FSM_STATE_LAST
} NETDEST_FSM_STATE;


/*callback function for netdest openConnection*/
typedef void(*CONNECTION_OPENED_CB)(
    MS_STATUS result,
    void * user_data );

/*callback function for netdest closeConnection*/
typedef void(*CONNECTION_CLOSED_CB)(
    MS_STATUS result,
    void * user_data );

/* callback function for netdest SendOutOfBandResponse */ 
typedef void(*RESPONSE_SENT_CB)(
	void * user_data,
    MS_STATUS result);

typedef void(*NET_DEST_SOCKET_SET_CB)(
    MS_STATUS result,
    void * user_data );

#ifdef __cplusplus

namespace MSCPP
{

/* Netdest object */
class NETDEST_FILTER : public MS_FILTER, public MS_DEST_PUSH
{
/* netdest members */
public: 
    /*****************************************************************************\
      \Filter interface implementation
    \*****************************************************************************/

    virtual void AttachFilter(_in_ ITEM    *p_item,
    		      _in_ ATTACH_FILTER_TYPE  type,
    		      _in_ void        *p_filter);

    virtual void DetachFilter(_in_ ITEM    *p_item,
    		      _in_ ATTACH_FILTER_TYPE  type);

    virtual MS_FILTER *GetSource(_in_ ITEM  *p_item);

    virtual MS_FILTER *GetDest(_in_ ITEM    *p_item);

    virtual void       GetPosition(_in_ GET_POSITION_METHOD      	method,
				   _in_ FILTER_GET_POSITION_CALLBACK  	callback,
				   _in_ void                           *p_user_data);
    /*****************************************************************************\
      \Dest Push interface implementation
    \*****************************************************************************/

    virtual void AttachSource(_in_ ITEM  *p_item,
    			       _in_ MS_SRC_PUSH    *p_src);

    virtual void DetachSource(_in_ ITEM    *p_item);

    virtual MS_FILTER *DestPushCast2Filter();

    virtual void Command(_in_  MS_SRC_PUSH     *p_caller,
    			 _in_   const DEST_CMD *p_command);

    virtual void QueryProp(_in_ MS_SRC_PUSH    *p_caller,
    			   _in_ DEST_QUERY  *p_query);

    virtual void ReadNeeded(
        _in_ MS_SRC_PUSH                      *p_caller,
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);

    virtual void EmptyBuffers(
        _in_ MS_SRC_PUSH       *p_caller);



    /*****************************************************************************\
      \Other functions
    \*****************************************************************************/
    static MS_STATUS Init(void);
    static void Term(void);


    static MS_STATUS DeclareMemory(int num_instances);
    NETDEST_FILTER(_in_ ITEM               *p_item);
    ~NETDEST_FILTER();

    MS_STATUS OpenConnection(CONNECTION_OPENED_CB  open_done_cb);
    MS_STATUS CloseConnection(CONNECTION_CLOSED_CB  close_done_cb);
    XBOOL     IsConnectionOpened();
    MS_STATUS UpdateAppInfo(char *p_app_info_request_string, XBOOL is_update);

/** 
 * @brief set the socket priority
 * @pre 
 * 
 * @param socket_set_cb  CB spplied by the caller to notify when the operation is done
 * @param socket_priority the priority levek to set
 * @param p_user_data gigo to be passed back to the caller in the CB
 * 
 * @return 
 * 
 * @temporal asynchronous
 * @sa 
 */
    void SetSocketPriority(NET_DEST_SOCKET_SET_CB       socket_set_cb,
				NET_LAYER::SOCKET_PRIORITY   socket_priority,
				void  			    *p_user_data);

/** 
 * @brief set the socket priority
 * @pre 
 * 
 * @param socket_set_cb  CB spplied by the caller to notify when the operation is done
 * @param p_socket_params_to_set points to socket params to set
 * @param p_user_data gigo to be passed back to the caller in the CB
 * 
 * @return 
 * 
 * @temporal asynchronous
 * @sa 
 */
    void SetStreamingSocketParams(NET_DEST_SOCKET_SET_CB       socket_set_cb,
				MS_SOCKET_PARAMS *p_socket_params_to_set,
				void  			    *p_user_data);

/*===========================================================================*/
/** 
 * @brief Sends an HTTP response without the ReadNeeded-DataWasRead loop.
 * @pre The fillter should not be be within a ReadNeeded handling cycle.
 * 
 * @param[in] p_headers A list of hedears to send. If this is not the first response
 * that the filter sent to client, it will remove the E_NETWORK_HEADER_RESPONSE and 
 * E_NETWORK_HEADER_CHUNKED_ENCODING headers.
 * @param[in] p_chunks A list of chunks (buffer, length) to send.
 * @param[in] response_sent_cb the callback function to call once the operation
 * is completed. The filter will pass a pointer to item to the callback.
 * 
 * @return #MS_STATUS_OK upon success.
 * @return #MS_STATUS_ERROR In case of failure
 * 
 * @temporal asynchronous
 */
/*===========================================================================*/
    MS_STATUS SendOutOfBandResponse(_in_ NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_headers,
				    _in_ NET_CONTAINER<NET_LAYER::NETWORK_CHUNK> *p_chunks,
				    _in_ RESPONSE_SENT_CB response_sent_cb);

    /* Retrieve Item , this is not a const method as return uses is in non const methods. */
    ITEM * GetItem (); 

    void SetChunkSyncNumber(int sync_number); 
    void SetMaxChunkSize(XLONG client_buffer_size);

protected:
    /* private members */
    MS_SRC_PUSH         *m_p_attached_src;
    NETDEST_FSM_STATE    m_fsm_state;
    ITEM                *m_p_item;
    
    
    /* Buffer large enough to contain largest possible NETWORK_WRITER we will use */
    void		*m_p_network_writer_inplace;

    /* Pointer to constructed NETWORK_WRITER */
    NET_LAYER           *m_p_network_writer;

    /*need to get back to ITEM once open connection had completed*/

    CONNECTION_OPENED_CB  	m_open_connection_done_cb;
    CONNECTION_CLOSED_CB  	m_close_connection_done_cb;

    NET_DEST_SOCKET_SET_CB 	m_socket_set_cb;
    void                       *m_p_set_socket_suer_data;
    NET_LAYER::SOCKET_PRIORITY  m_cashed_socket_priority;
    bool m_enable_tcp_nodelay;
    bool m_is_set_opt_done_for_tcp_no_delay;
	int m_ip_tos_value_to_set;
	int m_tcp_send_buffer_size_to_set;

    XI64 	m_last_packet_sent;
    XI64        m_last_packet_going_to_be_sent;
private: 
    enum NETDEST_FSM_EVENT_TYPE
    {
        E_NETDEST_FSM_EVENT_TYPE_INVALID = 50,
        E_NETDEST_FSM_EVENT_TYPE_READ_NEEDED,
        E_NETDEST_FSM_EVENT_TYPE_CONTENT_SENT,
        E_NETDEST_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD,
	E_NETDEST_FSM_EVENT_TYPE_SEND_RESPONSE_OUT_OF_BAND,
	E_NETDEST_FSM_EVENT_TYPE_OUT_OF_BAND_RESPONSE_SENT,
	E_NETDEST_FSM_EVENT_TYPE_LAST
    };
    
    struct OUT_OF_BAND_DATA
    {
	RESPONSE_SENT_CB callback;
	NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_headers;
	NET_CONTAINER<NET_LAYER::NETWORK_CHUNK> *p_chunks;
    };

    struct NETDEST_FSM_EVENT
    {
        NETDEST_FSM_EVENT_TYPE type;
        MS_STATUS              ms_status;
        union
        {
	    const DEST_PUSH_READ_NEEDED_INFO         *p_read_needed_info;
	    unsigned int                             bytes_sent;
	    bool                                     eof;
	    OUT_OF_BAND_DATA                         out_of_band_data;
	}data;
    };
    
    struct DEST_CONTENT_DATA
    {
        char                *p_src;
        XULONG               num_bytes;
        char                *p_src_aux;
        XULONG               num_bytes_aux;
    };
    
    struct GARBAGE_INFO
    {
	XULONG               bytes_before;
	XULONG               bytes_after;
    };

    OUT_OF_BAND_DATA    m_cached_out_of_band_data;
    NET_CONTAINER<NET_LAYER::NETWORK_HEADER>      m_network_headers;
    NET_CONTAINER<NET_LAYER::NETWORK_CHUNK>       m_network_chunks;

    XI64                 m_last_sent_packet_number64;
    XI64                 m_last_sent_packet_time64;

    /* store the bytes that are being sent */
    XULONG      m_content_bytes;
    XULONG      m_garbage_bytes;
    /*in case we got cancel and didn't succeed to send all the data. on our next read needed, we'll send this as the first chunk */
    XULONG      m_remaining_bytes_to_send; 
  
    /* will be used to send headers over the net. */
    NET_TAG_HEADER 	m_net_tag_header; 

    int m_chunk_sync_number; 
    uint16_t m_chunk_number; /*chunk number value will wraparound after reaching to max range*/

    /*@hack afisher: for now holding buffer here in order to be sure the buffer is not allocated on the stack.
     in the future should move the sub_licens buffer in the dest conmtent header (destination.h) to be only pointer so any user will need to allocate it on heap */
    char  m_drm_sub_licens_header_buffer[64];
    /* max chunk size that the network dest should get */
    XULONG 	m_max_chunk_size;
    XULONG      m_chunk_quantum_size;
    /* The member shall be used in case of near live, 
       wnere we send eof withou getting ReadNeeded */
    struct{
	DEST_PUSH_READ_NEEDED_INFO cached_read_needed;
	bool                       is_valid;
    }           m_pending_read_info;

    /* This variable marks that an eof was raised before. 
       It will be cleared upon speed transition,sync 
       number transition and ReaNeeded event */
    bool        m_src_edge_of_file_raised;

    /* Network protocol's properties. depend on the client's type (vertical / horizontal / etc.) */
    bool        m_should_send_tag_header;
    bool        m_should_respond_on_first_chunk;
    bool        m_is_chunked_encoding_required;
    bool        m_is_playing_from_rb;
    bool        m_is_persistent_connection;
    /* keep iframe rate. will be used for horizontal client when sending response for speed request */
    int         m_key_frame_display_interval;
    /* save indition of the play speed - will use on persisrent connection */
    bool        is_playing_normal_speed;
    /* when streaming to horizontal client, we remove the garbage. 
       we need to keep the garbage size for DWR response */
    GARBAGE_INFO  m_read_needed_garbage_info;
    /* persistent connection flags */
    bool        m_was_end_of_chunk_raised; /* This variable marks that end of chunk (end of client request) was raised before,
					     and will trigger waiting for new request */
    bool        m_was_process_request_canceled;
    /* when working with horizontal client, recv operation is enabled (see WaitForClient()). 
       in this case we stall the issuing of DWR to be after getting response from client */
    SRC_PUSH_DATA_WAS_READ_INFO m_stalled_dwr_info;
    
    RESPONSE_SENT_CB m_out_of_band_response_callback;
    bool        m_app_info_has_to_be_sent;
    char m_app_info_request_string[MS_MAX_APP_INFO_BUFFER_LEN];

	/* to remember if we are sending EOF to the client by a cmd (true) or thru a readneeded. */
	bool m_is_sending_eof_to_horizontal_client_thru_cmd;
    XLONG m_app_info_count;
    static XLONG NetworkMaxSpeedSmoothForward;
    static XLONG NetworkMaxSpeedSmoothBackwards;
    static XLONG NetworkMaxIFramesPerSec;
    static XLONG DemuxOutputTimeoutForNet;
    /* the timeout for the send command (from config file)*/
    static XLONG SendTimeout;
    static XLONG WaitForDisconnectionTimeout;
    static XULONG DemuxOutputThresholdCrossedPercentageForNet;
    static XULONG DemuxOutputThresholdCrossedTimeFactorForNet;
    static XBOOL  EnableHighSocketConfigPriority;
    
    /****************************************************************************\
      \NETDEST private methods
    \*****************************************************************************/


    /* fsm functions */
    MS_STATUS Fsm(_in_ NETDEST_FSM_EVENT event);

    void FsmSetState(_in_ NETDEST_FSM_STATE new_state);

    MS_STATUS HandleFsmReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);
    
    MS_STATUS HandleFsmSendResponseOutOfBand(
	_in_ OUT_OF_BAND_DATA *p_out_of_band_info);

    void HandleFsmSendContentCompleteEvent(
	    _in_ MS_STATUS    		ms_status,
	    _in_ const unsigned int 	bytes_sent);

    void HandleFsmEdgeOfFileCMDEvent(bool is_eof);


    void HandleEofSentThroughTagHeader(bool is_eof); 
        
    /* other private functions */
    static MS_STATUS LoadConfiguration(void);


    static void ClearGarbage( _in_out_ DEST_CONTENT_HEADER *p_header,
			      _out_ GARBAGE_INFO            *p_garbage_info);

    static void HandleSetPushThresholdJob(uint32_t      job_id,
					  JOB_OPERATION operation,
					  void          *p_user_data);

    static void HandleSetDestRequirementInfoJob(uint32_t        job_id,
						JOB_OPERATION   operation,
						void           *p_user_data);

    static void HandleOpenHorizontalNetConnectionJob(uint32_t      job_id,
						     JOB_OPERATION operation,
						     void          *p_user_data);

    static void HandleConfigureNetPropertiesJob(uint32_t      job_id,
							 JOB_OPERATION operation,
							 void          *p_user_data);
    void WaitForClient();
    void HandleNewNetRequest();
    bool IsGetRequest(_in_ NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_request_header_list);
    static void ProcessGetRequestDoneCallback(_in_ MS_STATUS ms_status,_in_ void * p_user_data);
    void PersistentConnectionSendErrorResponse(MS_STATUS error_response);

    MS_STATUS ConvertDestContentheaderToNetHeaders(_in_ const DEST_CONTENT_HEADER 			*p_dest_content_header,
												   _in_ NET_CONTAINER<NET_LAYER::NETWORK_HEADER> 	*p_network_headers, 
												   _in_ NET_LAYER::NETWORK_HEADER::SEND_MODE send_mode);

    void SetIframeRateHeaderValueIfNeeded(
        _in_ NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_response_header_list);

    /* External callbacks */
    static void NetworkWriterCallback(NET_LAYER::NET_NFY_INFO *p_nfy_info);

    static void HorizontalConnectionOpenedCallback(
	_in_ MS_STATUS              ms_status,
	_in_ void                   *p_user_data);

    static void HorizontalConnectionClosedCallback(
	_in_ MS_STATUS              ms_status,
	_in_ void                   *p_user_data);

    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *NetDestFsmEventToString(_in_ NETDEST_FSM_EVENT_TYPE netdest_fsm_event);

    static const char *NetDestFsmStateToString(_in_ NETDEST_FSM_STATE netdest_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};
};

#endif

#endif  /* NETDEST_H */
