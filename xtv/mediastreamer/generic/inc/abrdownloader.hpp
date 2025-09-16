/*
  Copyright (c) 2015: Cisco Limited
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#ifndef ABRDOWNLOADER_H
#define ABRDOWNLOADER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#ifdef __cplusplus
extern "C"{
#endif
#include "ABR.h"
#include "HttpAsyncContentDownload.h"
#include "ms_port.h"
#include "ms_system_defs.h"
#include "ms_utils.hpp"
#ifdef __cplusplus
}
#endif

#include "abrsrc_async.hpp"
#include "buffer_mgr.hpp"
#include "trace_association.hpp"
#include "drm_client.hpp"

#ifdef __cplusplus
namespace MSCPP
{
#endif

#define ABR_MS_MAX_CONTENT_LEN 11 /*10+1 bytes should be good enough to store unsigned long in Decimal*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* prototype of the callback notification function of this object */
    typedef void (*ABR_DOWNLOADER_NFY_INFO_FUNC)(ABR_DOWNLOADER_NFY_INFO *p_info);
/* callback prototype used to raised event from this object to its client */
    typedef void (*ABR_DOWNLOADER_RAISE_EVENT_FUNC)(ABR_DOWNLOADER_EVENT_INFO *p_info);

    class ABR_DOWNLOADER  : public TRACE_ASSOCIATION
    {
    public:
    ABR_DOWNLOADER(_in_ void *p_user_data,
               _in_ unsigned long maximum_memory_pool_size,
               _in_ ABR_DOWNLOAD_SESSION_TYPE  session_type,
               _in_ char  *media_buffer,
               _in_ ABR_DOWNLOADER_NFY_INFO_FUNC    callback_func,
               _in_ ABR_DOWNLOADER_RAISE_EVENT_FUNC  event_function,
               _in_ char * p_aligned_manifest_buffer,
               _in_ XULONG required_destination_alignment,
               _in_ unsigned int  decryption_restrictions_alignment,
               _in_ unsigned int decryption_restrictions_quantum,
               _in_ XBOOL is_ts_quantum_required,
               _in_ char * p_url,
               _in_ TRACE_ASSOCIATION *p_parent);

    ~ABR_DOWNLOADER();

    /**
     * @brief declare the amount of memory needed by this object.
     *
     * @param num_instances input parameter on the number of
     *                      instances of this type in the system
     *
     * @return actuall memory to be declared.
     *
     * @temporal synchronous, immediate
     */
    static MS_STATUS DeclareMemory(int num_instances , XULONG num_async_network_reader_object);
    void CloseNetworkConnection(void);
    void GetDownloaderSource(ABRSRC_ASYNC_FILTER  **p_abrsrc);
    void IssueHttpRequest(ABR_ISSUE_HTTP_REQUEST_INFO *p_issue_http_request);
    void CancelHttpRequest();
    void UpdateDataReceived();
    void StartDataDownload(unsigned int target_amount);
    void FreeObjectData(ABR_FREE_OBJECT_DATA_INFO  *p_free_object_data_info);
    /* Pointer to constructed NETWORK_READER */
    NET_LAYER       *m_p_network_reader;
    NET_CONTAINER<NET_LAYER::NETWORK_HEADER>  m_network_headers;
    NET_CONTAINER<NET_LAYER::NETWORK_CHUNK>   m_network_chunks;
    char         m_current_downloaded_content_length[ABR_MS_MAX_CONTENT_LEN];
    XULONG       m_current_downloaded_chunk_size;
    bool m_is_chunked_encoding;	

    protected :
    void        *m_p_user_data; /*pointer to the owning object*/
    void        *m_http_context;
    uint64_t    m_start_position;     /* the byte offset to use for a ranged HTTP request */
    uint64_t    m_request_size;       /* the number of bytes from that offset to request */
    uint32_t    m_initial_padding;
    ABR_HTTP_HANDLE m_downloadHandle;
    char        m_url[ABR_MS_MAX_HTTP_URL_LEN + 1];
    
    /* BUFFER FSM states */
    enum BUFFER_FSM_STATE
    {
        E_BUFFER_FSM_STATE_INVALID,
        E_BUFFER_FSM_STATE_WAIT_READ,
        E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE,
        E_BUFFER_FSM_STATE_WAIT_READ_DONE,
        E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD,
        E_BUFFER_FSM_STATE_WAITING_FOR_SPACE,
        E_BUFFER_FSM_STATE_LAST
    };
    BUFFER_FSM_STATE    m_buffer_fsm_state;

    /* flag indicates if the current downloaded object is a pointer file or a data */
    XBOOL   m_is_downloading_pointer_file;
    XBOOL   m_is_iframe_trickplay;
    XULONG  m_total_downloaded_chunk_bytes;

    BUFFER_MGR   m_buffer;
    /* for the pointer file we don't want to use the chunk input buffe as it's not alligned to 188 */
    char     *m_p_pointer_file_buffer;
    /* required alignment when writing to the disk */
    XULONG    m_required_destination_alignment;
    /* Buffer large enough to contain largest possible NETWORK_READER we will use */
    void               *m_p_network_reader_inplace;

    NET_LAYER::NET_LAYER_STREAMING_TYPE       m_net_streaming_type; /* nedeed for setting HTTP priority in FLM */

    /* indicate if ts required checks are neededd (188 packet size) */
    XBOOL       m_is_ts_quantum_required;
    unsigned int m_decryption_restrictions_alignment;
    unsigned int m_decryption_restrictions_quantum;
    XBOOL       m_is_subtitle_download;

    /* the cyclic buffer used to read data from the net */
    ABR_CIRCULAR_BUFFER_ENTRY    m_abr_cyclic_buff_to_read;

    ABR_DOWNLOAD_SESSION_TYPE    m_session_type;

    private:
    TRACE_ASSOCIATION       *m_p_association_parent;
    ABR_DOWNLOADER_NFY_INFO_FUNC    m_callback_func;
    ABR_DOWNLOADER_RAISE_EVENT_FUNC       m_event_func;
    typedef enum _BUFFER_FSM_EVENT
    {
        E_BUFFER_FSM_EVENT_INVALID,
        E_BUFFER_FSM_EVENT_ISSUE_READ_REQUEST,/* request from the ABR to retrieve chunk form the network */
        E_BUFFER_FSM_EVENT_READ_DONE,
        E_BUFFER_FSM_EVENT_OPEN_DONE,
        E_BUFFER_FSM_EVENT_CLOSE_DONE,
        E_BUFFER_FSM_EVENT_UPDATE_DATA,
        E_BUFFER_FSM_EVENT_FREE_OBJECT_DATA,/* request from the ABR to free a memory of a chunk in the buffer*/
        E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED,
        E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT,
        E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE,
        E_BUFFER_FSM_EVENT_CANCEL_CHUNK,
        E_BUFFER_FSM_EVENT_CANCEL_CHUNK_DONE,
        E_BUFFER_FSM_EVENT_LAST
    }BUFFER_FSM_EVENT;

    typedef struct _BUFFER_FSM_DATA
    {
        MS_STATUS   ms_status;
        XBOOL       is_eof;
        union
        {
        ABR_ISSUE_HTTP_REQUEST_INFO *p_issue_http_request;
        HTTP_RESPONSE_RECEIVED_INFO response_received;/* length of the next chunk (parsed from the HTTP GET response */
        unsigned int         num_downloded_bytes;   /* actual bytes number rtetrieved from the network */
        ABR_FREE_OBJECT_DATA_INFO *p_free_object_data;
        } u;
    } BUFFER_FSM_DATA;

    /* Buffering FSM functions */      /*  private functions */
    void BufferingFsmSetState(_in_ BUFFER_FSM_STATE    new_state);

    void BufferingFsm(_in_ BUFFER_FSM_EVENT      event,
              _in_ BUFFER_FSM_DATA      *p_data);

    void HandleBufferEventReadRequest(_in_ const  ABR_ISSUE_HTTP_REQUEST_INFO *p_issue_http_request);
    void HandleBufferEventSetOptDone(MS_STATUS status);
    void HandleBufferEventSendHttpHeadersDone(MS_STATUS status);
    void HandleBufferEventRecvHttpHeadersDone(MS_STATUS ms_status,
                          HTTP_RESPONSE_RECEIVED_INFO response_received);
    void HandleBufferEventNetworkConnectionOpened (MS_STATUS status);
    void HandleBufferEventNetworkConnectionClosed (MS_STATUS status);
    void HandleBufferEventUpdateData(MS_STATUS status);
    void HandleBufferEventCancelChunk(void);
    void HandleBufferEventCancelChunkDone(MS_STATUS status);
    void HandleBufferEventReadDone(MS_STATUS  download_status,
                       unsigned int     num_downloded_bytes,
                       XBOOL       is_eof);
    void HandleBufferEventFreeChunk(ABR_FREE_OBJECT_DATA_INFO  *p_free_object_data_info);
    void SendNfyToClient(ABR_DOWNLOADER_NFY_INFO *p_downloader_nfy_info);
    void RaiseEventToClient(ABR_DOWNLOADER_EVENT_TYPE   event_type, MS_STATUS ms_status);
    void ContinueReadingChunkData();
    void StartManifestObjectDownload();
    void StartCyclicObjectDownload(unsigned int target_amount);
    static void NetworkReaderCallback(NET_LAYER::NET_NFY_INFO *p_info);
    static XBOOL IsLocalPlayback(char *p_url);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *BufferStateToString(_in_ BUFFER_FSM_STATE buffer_fsm_state);
    static const char *BufferFsmEventToString(_in_ BUFFER_FSM_EVENT buffer_fsm_event);
    static const char *GetSessionTypeString(_in_     ABR_DOWNLOAD_SESSION_TYPE    session_type);

#endif
    };
}
#endif
