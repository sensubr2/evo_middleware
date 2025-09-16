/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Pull Net Src header file

  ===========================================================================
  VSS file:    $Workfile: pull_netsrc.h $    $Revision: 1 $
  VSS last change:    $Author: akatz $    $Date: 7/7/2010 9:39a $    $Modtime:  $

\*****************************************************************************/

#ifndef PULL_NETSRC_HPP
#define PULL_NETSRC_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


#ifdef __cplusplus 
/* net_layer.hpp has enum and struct in cpp format, so it can't be included from non cpp files,
 any how pull_netsrc.hpp use it only under __cplusplus flag */
#include "net_container.hpp"
#include "net_layer.hpp"
#endif

#include "timer.hpp"   /* for the TIMER object */
#include "ms_utils.hpp"
#include "destination.hpp"

#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "net_tag_header.hpp"

#ifdef SYSTEM_TYPE_FUSION
#if defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)

#include "mcm_mediaconn.h"
#include "ncm_types.h"

#endif /* (ENABLE_UDP_CLIENT) || (ENABLE_IPTV_LIVE) */
#endif /* SYSTEM_TYPE_FUSION */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef void (*MULTICAST_JOB_COMPLETE)(void *p_user_data,
					MS_STATUS result);

typedef void(*PULL_NETSRC_SOCKET_SET_CB)(
    MS_STATUS result,
    void * user_data );

/* states for the netsrc state-machine */

#ifdef __cplusplus 

namespace MSCPP
{

/* pull_netsrc object */
class PULL_NETSRC_FILTER : public MS_FILTER, public MS_SRC_PULL
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type,
			      _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type);
    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);
    virtual void Command(_in_ CMD          *p_cmd);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
			    _in_ MS_DEST_PULL *p_dest);
    virtual void DetachDest(_in_ ITEM        *p_item);
    virtual MS_FILTER *SrcPullCast2Filter();
    virtual void Command(_in_ MS_DEST_PULL   *p_caller,
			 _in_ const SRC_CMD        *p_command);
    virtual void QueryProp(
        _in_     MS_DEST_PULL       *p_caller,
        _in_out_ SRC_PULL_QUERY     *p_query);
    virtual void Read(_in_ MS_DEST_PULL             *p_caller,
		      _in_ const SRC_PULL_READ_INFO *p_info);
    virtual void CancelRead(
        _in_ MS_DEST_PULL *p_caller);
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    PULL_NETSRC_FILTER(_in_ ITEM             *p_item);
    ~PULL_NETSRC_FILTER();
    void ClearDestContentHeaderDataInfo();
    void ShouldIgnoreTimeout(bool should_ignore);
    void UpdateMulticastAddrs(_in_ void*                    p_user_data,
			      _in_ MULTICAST_JOB_COMPLETE  callback);
    
    /* notify the filter to retry after timeout  */
   void DoNotConsiderTimeoutAsError();
    void HandleQueryLocalInterface(void);
    void SetUDPTimeout(XULONG timeout);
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
    void SetSocketPriority(PULL_NETSRC_SOCKET_SET_CB       socket_set_cb,
			   NET_LAYER::SOCKET_PRIORITY   	socket_priority,
			   void  				*p_user_data);
protected:
    /* the object's state*/
    enum NET_SRC_STATE
    {
	E_NET_SRC_STATE_INVALID = 0,
        /* IDLE state, No work to do.. .. */
	E_NET_SRC_STATE_IDLE,              
        /* Waiting for the network object
	   to read the Data */
	E_NET_SRC_STATE_WAITING_READ_DONE, 
        /* Waiting for the network object
	   to read the TAG HEADER */
	E_NET_SRC_STATE_WAITING_TAG_HEADER, 
	
	/* Waiting for the network object 
	   to read the response for a bytes-range request */
	E_NET_SRC_STATE_WAITING_RANGE_RESPONSE,

	E_NET_SRC_STATE_TAG_HEADER_HELD,
	
	/* already got bytes-range response,
	   but the data-bytes were not yet read */
	E_NET_SRC_STATE_RANGE_HEADER_HELD,

	/* From states: E_NET_SRC_STATE_IDLE.
	   To states: E_NET_SRC_STATE_IDLE, E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ.
	   The filter is capable of sending proprietry keep-alive messages over HTTP.
	   In these state the filter sent the special requests and its waiting for the relevant response .
	   Once the reponse was recieved, the filter will change state to IDLE.
	   If a READ event occured, the READ header will be cached and it will be sent and the 
	   filter will change to the E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ */
	E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE,

	/*
	  From states: E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE.
	   To states: E_NET_SRC_STATE_IDLE
	*/
	E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ,
	
	/*
	  this state is needed if the consider_timeout_as_ok flag is on 
	  in this case after timeout we will enter this state 
	  and exit when enough data is read
	*/
	E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT,

	/* network-error was detected, but another async opersation should be done, before reporting the error */
	E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED,

	E_NET_SRC_STATE_LAST
    } ;

    MS_DEST_PULL            *m_p_attached_dest;

    ITEM                    *m_p_item;            /* A pointer to our item */

    NET_SRC_STATE            m_state;              /* The state of the filter */

    void (PULL_NETSRC_FILTER::*m_handle_net_read_complete_helper)(void);
    void (PULL_NETSRC_FILTER::*m_handle_read_event_helper)(void);

    TIMER                    m_keep_alive_timer;

    /* Buffer large enough to contain largest possible NETWORK_READER we will use */
    void		    *m_p_network_reader_inplace;

    /* Pointer to constructed NET_LAYER */
    NET_LAYER              *m_p_network_reader;
    NET_CONTAINER<NET_LAYER::NETWORK_HEADER>   m_network_headers;
    NET_CONTAINER<NET_LAYER::NETWORK_CHUNK>   m_network_chunks;

    SRC_PULL_READ_INFO  m_pending_read_info;	/* current read info */

    /* the dest content header converted by the tag header object */
    DEST_CONTENT_HEADER m_dest_content_header;	
    /* object to convert Tag Header to DestContentHeader */
    NET_TAG_HEADER      m_net_tag_header;	

    /* indicating how many bytes were read from
       the dest content header until now (useed in case prtial 
       tag header was received from the network) */
    XULONG              m_num_bytes_read_from_tag_header;

    XBOOL               m_use_tag_header;

    /* indicate whether a GET http-request should be sent on each Read call from dest.
       This option is used in Shared-Planner's client */
    XBOOL               m_send_http_get_per_read;

    /* size of packet, as received from Item */
    XI64                m_packet_size64;

    /* The offset at which the client thinks we are in. i.e,
       the offset of the data he asks from the server */
    XI64                m_client_offset64;    

    /* the offset of the AV-data within the NFF file (relevant for shared-planner-client. otherwise it is 0). 
       This offset should be added to any read-request's offset from the chain 
       (since the offset from the chain is relative to a start-pos=0) */
    XI64                m_base_offset;

    bool       m_should_ignore_timeout;

    MS_STATUS           m_last_net_error;

    MULTICAST_JOB_COMPLETE  m_update_multicast_cb;

    PULL_NETSRC_SOCKET_SET_CB 	m_socket_set_cb;
    void                       *m_p_set_socket_suer_data;
    NET_LAYER::SOCKET_PRIORITY  m_cashed_socket_priority;

    void*       m_update_multicast_user_data;

    /* should the filter consider timeouts as error or do retry after it  */
    bool 	m_consider_timeout_as_ok;
    /* the filter counts the amount of bytes it read after timeout in order to raise an evnt when 
     enough data was read after the timeout */
    uint32_t 	m_num_bytes_read_after_timeout;
    
    bool      m_cancel_next_retry;

    /* will hold the local interface we query from NCM */
    IP_ADDRESS_INFO     m_bind_address;

    uint32_t   m_read_quantom_size;

private:

    /* events for the netsrc state-machine */
    enum FSM_EVENT
    {
        E_FSM_EVENT_INVALID = 0,
        E_FSM_EVENT_READ,       /* received a src pull read request */
	E_FSM_EVENT_CANCEL_READ,
        E_FSM_EVENT_NETWORK_READ_COMPLETE,  /* network object finished reading data */
	E_FSM_EVENT_NETWORK_RECV_HEADERS_COMPLETE, /* network object finished reading headers */
	E_FSM_EVENT_NETWORK_ERROR, /* unsolicited error */
	E_FSM_EVENT_NETWORK_KEEP_ALIVE_TIMEOUT, /* the network keep-alive timeout value passed - it's time to send keep-alive */
        E_FSM_EVENT_LAST
    } ;

    union FSM_DATA
    {
        NET_LAYER::NET_NFY_INFO            	*p_reader_response;
        const SRC_PULL_READ_INFO        *p_read_info;
    } ;
    
    /*
          pull netsrc operations that are done on the thread pool context
    */
    enum PULL_NETSRC_OPERATION
    {
	E_PULL_NETSRC_OPERATION_INVALID,
	E_PULL_NETSRC_OPERATION_QUERY_LOCAL_INTERFACE,
	E_PULL_NETSRC_OPERATION_LAST
    };


    static XULONG HttpConfigTimeout;
    static XULONG AvDataConfigTimeout;
    static XBOOL  EnableHighSocketConfigPriority;

    /* FSM functions */
    void Fsm(_in_ FSM_EVENT      event,
	     _in_ FSM_DATA      *p_data);

    void SetState(_in_ NET_SRC_STATE state);

    void HandleReadEvent(_in_ const SRC_PULL_READ_INFO *p_params);

    void HandleCancelReadEvent(void);

    void HandleNetworkReadComplete(NET_LAYER::NET_NFY_INFO  *p_response);

    void HandleNetworkRecvHeadersComplete(NET_LAYER::NET_NFY_INFO  *p_response);

    void HandleNetworkError(NET_LAYER::NET_NFY_INFO *p_response);

    void HandleNetworkKeepAliveTimeout(void);

    void ReadDataFromNetwork(unsigned int i_bytes_read_so_far);
    
    void ReadTagHeaderFromNetwork();


    void HandleNetworkReadCompleteHelper();
    void HandleNetworkReadCompleteHelper_KeepAlive();

    void HandleReadEventHelper();
    void HandleReadEventHelper_KeepAlive();


    void HandleCreateNetworkReaderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    void HandleOpenNetworkConnectionJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);
  
    void HandleOpenExistingNetworkConnectionJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    void HandleSendSpeedCmdJob(
	uint32_t        job_id,
	JOB_OPERATION   operation);

    static void KeepAliveTimerCallback (_in_ TIMER_EVENT event,
					_in_ void *p_timer_owner);


    /** 
     * @brief 
     * @param status
     * @temporal synchronous , immediate 
     */
    void SendEmptyReadDone(_in_ MS_STATUS status) ; 
    
    void SendEmptyReadDoneWithWaitingMoreSpace(XULONG num_bytes_required);
    void SendAndRecvRangeRequestHeaders();

    static void NetworkReaderCallback(NET_LAYER::NET_NFY_INFO *p_info);

    /* jobs */
    static void CreateNetworkReaderJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_job_owner);

    static void OpenNetworkConnectionJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_job_owner);
  
    static void OpenExistingNetworkConnectionJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_job_owner);

    static void SendSpeedCmdJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);

    /* other private functions */
    
    static MS_STATUS LoadConfiguration(void);

    /* the timeout for the read request (from config file)*/
    static XLONG     ReadTimeout;

#ifdef SYSTEM_TYPE_FUSION

#if defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)
    static void thread_pool_ctx_QueryLocalInterface(THREAD_POOL_NFY_DATA data);

    static void event_mgr_ctx_QueryLocalInterfaceCallback(EVENTMGR_NFY_DATA nfy_data);

    static void NCMSessionListener(
	_in_ NCM_SESSION_Handle_t sHandle,
	_in_ NCM_SESSION_Event_t *sEvents,
	_in_ void *sUserContext);

    static MS_STATUS GetUDPMulticastBindAddressFromNCM(
	_in_ MCM_MEDIACONN_HANDLE h_media_connection,
	_out_ char                *interface_address);
#endif /* (ENABLE_UDP_CLIENT) || (ENABLE_IPTV_LIVE) */

#endif /* SYSTEM_TYPE_FUSION */

    const char* PullNetSrcOperationToString(PULL_NETSRC_OPERATION operation);

    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *NetReadStatusToString(MS_STATUS ms_status);

    static const char *NetSrcFsmEventToString(_in_ FSM_EVENT net_src_fsm_event);

    static const char *NetSrcFsmStateToString(_in_ NET_SRC_STATE net_src_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    /* construct net layer */
    MS_STATUS CreateNetLayer_Udp();
    MS_STATUS CreateNetLayer_Vqe();
    void ApplyNetLayerSettings_Udp();

    /* ask the net reader for RCC option - works only in VQE
     *  save the RCC setting in Item variable */
    MS_STATUS SaveRccSetting();

#ifdef ENABLE_IPTV_VQE

    /* Gets the VQE device name from ITEM and parses it
        to get the VQE tuner index */
    MS_STATUS GetVqeTunerID(XULONG *p_tuner_id);

#endif /* ENABLE_IPTV_VQE */


    /* Holds the current job that is exceuted by the filter (e.g. OpenNetworkConnection),
       or MS_JOB_ID_INVALID, if no job is currently exceuted (e.g. during streaming) */
    uint32_t        m_current_job_id;
    JOB_OPERATION   m_current_job_operation;
    XULONG          m_UDPTimeout;
};

};
#endif // __cplusplus

#endif  /* PULL_NETSRC_HPP */
