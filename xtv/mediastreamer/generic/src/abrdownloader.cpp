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

/*#undef  XDEBUG_CONFIG_COMPILE_LEVEL
  #define XDEBUG_CONFIG_COMPILE_LEVEL 7*/
/*****************************************************************************\

/* system include files */
#include <string.h>    /* for using the 'memset' function */

/* project include files */

extern "C"
{
#include "ms_port.h" /* for msync */
#include "ms_xdebug.h"
}
#include "abrdownloader.hpp"
#ifdef ENABLE_CURL_NET_LAYER
#include "fusion_http_net_layer.hpp"
#else
#include "flm_net_layer.hpp"
#endif

#ifdef MS_ENABLE_LOCAL_NET_LAYER
#include "local_net_layer.hpp"
#endif
#include "ms_common.hpp"
#include "item.hpp"
#include "memory_mgr.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ABR_DOWNLOADER_FILE_ID, "ABR_DOWNLOADER");
#ifdef MS_ENABLE_LOCAL_NET_LAYER
#define SIZE_OF_LOCAL_NET_LAYER sizeof(LOCAL_NET_LAYER)
#else
#define SIZE_OF_LOCAL_NET_LAYER 0
#endif

typedef struct {
#ifdef ENABLE_CURL_NET_LAYER
    unsigned char flm_network_reader[(sizeof(FUSION_HTTP_NET_LAYER) > SIZE_OF_LOCAL_NET_LAYER) ? sizeof(FUSION_HTTP_NET_LAYER) : SIZE_OF_LOCAL_NET_LAYER];
#else
    unsigned char flm_network_reader[(sizeof(FLM_NET_LAYER) > SIZE_OF_LOCAL_NET_LAYER) ? sizeof(FLM_NET_LAYER) : SIZE_OF_LOCAL_NET_LAYER];
#endif
}NETSRC_MAX_NETWORK_READER_SIZE;

/* FRAGMENT_SIZE defines the number of bytes to be downloaded from network in one iteration, this is 64 KBytes. 
   MS is required to notify ABR client about number of bytes downloaded 
   after 2 seconds of issuing http request and at least once every 500 milliseconds 
   for adaptive timeout. Otherwise ABR client takes a bit rate of 1b/s and  almost always 
   drops to the lowest bitrate */
#define FRAGMENT_SIZE 65536 
/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS ABR_DOWNLOADER::DeclareMemory(int num_instances,XULONG num_async_network_reader_object)
{
    MS_STATUS ms_status = MS_STATUS_OK;

    /* declaring the size of the bigest network reader object this filter uses */
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	sizeof(NETSRC_MAX_NETWORK_READER_SIZE), num_instances*num_async_network_reader_object);

    ms_status = MEMORY_MGR::DeclareNeededMemory(
	sizeof(ABR_DOWNLOADER),num_instances*num_async_network_reader_object);

    /* allocating a memory for the subtile chunk buffer (can be very big [~200KB]for to buffer 3 chunks)*/
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	SUBTITLE_CHUNK_BUFFER_SIZE, num_instances);

    return ms_status;
}
/*---------------------------------------------------------------------------*/
ABR_DOWNLOADER::ABR_DOWNLOADER(_in_ void *user_data,
                   _in_ unsigned long maximum_memory_pool_size,
                   _in_ ABR_DOWNLOAD_SESSION_TYPE session_type,
                   _in_ char                *media_buffer,
                   _in_ ABR_DOWNLOADER_NFY_INFO_FUNC	callback_func,
                   _in_ ABR_DOWNLOADER_RAISE_EVENT_FUNC  event_function,
                   _in_ char * aligned_manifest_buffer,
                   _in_ XULONG required_destination_alignment,
                   _in_ unsigned int  decryption_restrictions_alignment,
                   _in_ unsigned int decryption_restrictions_quantum,
                   _in_ XBOOL is_ts_quantum_required,
                   _in_ char * p_url,
                   _in_ TRACE_ASSOCIATION *p_parent):
    m_p_network_reader(NULL),
    m_current_downloaded_chunk_size(0),
    m_p_user_data(user_data),
    m_http_context(NULL),
    m_start_position(0),
    m_request_size(0),
    m_initial_padding(0),
    m_is_iframe_trickplay(XFALSE),
    m_downloadHandle(this),
    m_buffer_fsm_state(E_BUFFER_FSM_STATE_WAIT_READ),
    m_is_downloading_pointer_file(XFALSE),
    m_total_downloaded_chunk_bytes(0),
    m_p_pointer_file_buffer(NULL),
    m_required_destination_alignment(required_destination_alignment),
    m_p_network_reader_inplace(NULL),
    m_is_ts_quantum_required(XTRUE),
    m_decryption_restrictions_alignment(decryption_restrictions_alignment),
    m_decryption_restrictions_quantum(decryption_restrictions_quantum),
    m_is_subtitle_download(XFALSE)
{
    XBOOL is_local_playback = XFALSE;
    XDEBUG_DEFINE_FUNC_INFO("ABR_DOWNLOADER CTOR");
    SetParentTraceAssociation(p_parent);

    /*set values*/
    m_p_association_parent = p_parent;
    m_callback_func        = callback_func;
    m_event_func           = event_function;
    m_session_type         = session_type;

    memset(&m_abr_cyclic_buff_to_read, 0,sizeof(ABR_CIRCULAR_BUFFER_ENTRY));
    memset(m_current_downloaded_content_length,0,ABR_MS_MAX_CONTENT_LEN);

    if (session_type == VIDEO_SESSION)
    {
        m_is_ts_quantum_required = is_ts_quantum_required;
    }
    else /*audio and subtitle*/
    {
	/*HLSv4 and above autio can be ES format*/
	m_is_ts_quantum_required = XFALSE;
    }
    if (session_type == SUBTITLES_SESSION)
    {
	m_is_subtitle_download = XTRUE;
    }

    /* preparing the buffer manager with the given data buffer*/
    m_buffer.SetBuffer(media_buffer,maximum_memory_pool_size);

    m_p_pointer_file_buffer = aligned_manifest_buffer;
    XDEBUG_TRACE1_1("aligned pointer file buffer =%p", m_p_pointer_file_buffer);

    m_p_network_reader_inplace = MEMORY_MGR::malloc(sizeof(NETSRC_MAX_NETWORK_READER_SIZE));
    if (m_p_network_reader_inplace == XNULL)
    {
        MS_ASSERT_ZERO("Memory allocation failed for " 
                       "NETWORK READER");
    }

    if(NULL != p_url)
    {
        is_local_playback = IsLocalPlayback(p_url);
    }

    XDEBUG_TRACE1_2("calling network reader constructor for session type %s is_local_playback =%d", GetSessionTypeString(m_session_type), is_local_playback);
#ifdef MS_ENABLE_LOCAL_NET_LAYER
    if(XTRUE == is_local_playback)
    {
        m_is_ts_quantum_required = XFALSE;
        m_p_network_reader = new(m_p_network_reader_inplace)LOCAL_NET_LAYER(
                                 NetworkReaderCallback,
                                 (void*)this,
                                 this);
    }
    else
#endif
    {
        m_p_network_reader =
#ifdef ENABLE_CURL_NET_LAYER
        new(m_p_network_reader_inplace)FUSION_HTTP_NET_LAYER(m_url,
                             NetworkReaderCallback,
                             (void*)this,
                             this);
#else
        new(m_p_network_reader_inplace)FLM_NET_LAYER(m_url,
                                 NetworkReaderCallback,
                                 (void*)this,
                                 this);
#endif
    }
}
/*---------------------------------------------------------------------------*/

ABR_DOWNLOADER::~ABR_DOWNLOADER()
{
    XDEBUG_DEFINE_FUNC_INFO("ABR_DOWNLOADER DTOR");

    if (m_p_network_reader != NULL)
    {
	m_p_network_reader->~NET_LAYER();
    }

    /* freeing the network object inplace memory */
    if (m_p_network_reader_inplace != NULL)
    {
	MEMORY_MGR::free(m_p_network_reader_inplace);
    }

    m_buffer.BUFFER_MGR::~BUFFER_MGR();
    XDEBUG_TRACE1_0("DTOR-end");
}
/*---------------------------------------------------------------------------*/
/**
 * @brief
 * @pre
 *
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::GetDownloaderSource(ABRSRC_ASYNC_FILTER	**p_abrsrc)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDownloaderSource");

    *p_abrsrc = (ABRSRC_ASYNC_FILTER*)m_p_user_data;
    if (*p_abrsrc !=NULL)
    {
	XDEBUG_TRACE3_1("p_abrsrc=%x", *p_abrsrc);
    }
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::IssueHttpRequest(ABR_ISSUE_HTTP_REQUEST_INFO *p_issue_http_request)
{
    XDEBUG_DEFINE_FUNC_INFO("IssueHttpRequest");

    XDEBUG_TRACE1_1("in for session %s", GetSessionTypeString(m_session_type));
    BUFFER_FSM_DATA	 buffer_fsm_data;

    memset(&buffer_fsm_data,0, sizeof(buffer_fsm_data));

    buffer_fsm_data.u.p_issue_http_request = p_issue_http_request;
    BufferingFsm(E_BUFFER_FSM_EVENT_ISSUE_READ_REQUEST,	&buffer_fsm_data);
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::CancelHttpRequest()
{
    XDEBUG_DEFINE_FUNC_INFO("CancelHttpRequest");
    XDEBUG_TRACE1_1("in for session %s", GetSessionTypeString(m_session_type));
    BUFFER_FSM_DATA	 buffer_fsm_data;

    memset(&buffer_fsm_data,0, sizeof(buffer_fsm_data));
    BufferingFsm(E_BUFFER_FSM_EVENT_CANCEL_CHUNK,&buffer_fsm_data);
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::CloseNetworkConnection(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CloseNetworkConnection");
    XDEBUG_TRACE1_1("in for session %s", GetSessionTypeString(m_session_type));

    m_p_network_reader->Close();
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::UpdateDataReceived()
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateDataReceived");
    XDEBUG_TRACE1_1("in for session %s", GetSessionTypeString(m_session_type));
    BUFFER_FSM_DATA  buffer_fsm_data;

    memset(&buffer_fsm_data,0, sizeof(buffer_fsm_data));
    BufferingFsm(E_BUFFER_FSM_EVENT_UPDATE_DATA,&buffer_fsm_data);
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::FreeObjectData(ABR_FREE_OBJECT_DATA_INFO  *p_free_object_data_info)
{
    XDEBUG_DEFINE_FUNC_INFO("FreeObjectData");
    XDEBUG_TRACE1_1("in for session %s", GetSessionTypeString(m_session_type));
    BUFFER_FSM_DATA	 buffer_fsm_data;

    memset(&buffer_fsm_data,0, sizeof(buffer_fsm_data));

    buffer_fsm_data.u.p_free_object_data = p_free_object_data_info;
    BufferingFsm(E_BUFFER_FSM_EVENT_FREE_OBJECT_DATA,&buffer_fsm_data);
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::StartDataDownload(unsigned int target_amount)
{
    XDEBUG_DEFINE_FUNC_INFO("StartDataDownload");
    XDEBUG_TRACE1_1("in for session %s", GetSessionTypeString(m_session_type));

    if (m_is_downloading_pointer_file == XTRUE)
    {
	StartManifestObjectDownload();
    }
    else
    {
	StartCyclicObjectDownload(target_amount);
    }
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::StartCyclicObjectDownload(unsigned int target_amount)
{
    XDEBUG_DEFINE_FUNC_INFO("StartCyclicObjectDownload");

    XDEBUG_TRACE3_1("target_amount= %d",target_amount);
    ContinueReadingChunkData();
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::StartManifestObjectDownload()
{
    XDEBUG_DEFINE_FUNC_INFO("StartManifestDataDownload");
    NET_LAYER::NETWORK_CHUNK	network_read_chunk;
    m_network_chunks.Clear();

    XDEBUG_TRACE1_0("in");

    network_read_chunk.m_p_buff = m_p_pointer_file_buffer;
    if (m_current_downloaded_chunk_size == (unsigned long)ILLEGAL_CHUNK_SIZE)
    {
	/* adjusting the size for segmanted downlaod (alignment considerations for disk.. )*/
	network_read_chunk.m_buff_length = MANIFEST_FILE_MAX_SIZE - 2 * m_required_destination_alignment;
    }
    else
    {
	/*what if requested chunk size is more then allocated space?*/
	network_read_chunk.m_buff_length = m_current_downloaded_chunk_size;
    }
    m_network_chunks.Insert(&network_read_chunk);

    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ_DONE);
    /* performing the actual data retrival from the netcwork */
    m_p_network_reader->Recv(&m_network_chunks);
    return;
}
/*---------------------------------------------------------------------------*/
void ABR_DOWNLOADER::ContinueReadingChunkData()
{
    XDEBUG_DEFINE_FUNC_INFO("ContinueReadingChunkData");
    NET_LAYER::NETWORK_CHUNK    network_read_chunk;
    ABR_DOWNLOADER_NFY_INFO downloader_nfy_info;
    XBOOL           to_perform_read  = XTRUE;
    ABR_CIRCULAR_BUFFER_ENTRY   cyclic_buff_to_read;
    XULONG                      amount_left_to_download_in_chunk = 0;
    unsigned int                size_to_download = 0;
    unsigned int        lcm = MPEG_PACKET_SIZE;
    XULONG                      padding_added = 0;
    unsigned int   chunk_fragment_size  = 0; 
    unsigned int min_num_quantums_to_download = 50; /* This means we'll download at least 50 quantums in one go, 50*752 -> approx 37 KB  */
    unsigned int                packet_size = (m_session_type != SUBTITLES_SESSION) ? MPEG_PACKET_SIZE : 1; /* 188 for TS packets and 1 for others  */
    
    /* if drm_client is null then treat the values as 1 so 
       that quantum size is 188 or 1 depending on TS or not  */ 

    lcm = MSUTILS::Lcm(packet_size , m_decryption_restrictions_quantum);
        
    lcm = MSUTILS::Lcm(lcm , m_decryption_restrictions_alignment);
        
    if (XTRUE == m_is_iframe_trickplay)/*read full I-frame in one request instead of 4 parts*/
    {   
        size_to_download = (m_request_size == 0) ? m_current_downloaded_chunk_size : m_request_size;    
    }
    else /* not trick play */ 
    {
        if (!m_is_subtitle_download)
        {   
            /* Note that size_to_download can be fine tuned based on audio or video data here */     
            if (!m_is_chunked_encoding)
            {
                /* 1. Find out how much is left to be downloaded  */
                amount_left_to_download_in_chunk = m_current_downloaded_chunk_size - m_total_downloaded_chunk_bytes;

                /* 2. Find out what's the fragment size and trim to quantum  */
                chunk_fragment_size     = FRAGMENT_SIZE;
                unsigned int remainder = chunk_fragment_size  % lcm;
                chunk_fragment_size  -= remainder;          

                /*3. Set the bytes to download as the minimum of the two*/
                size_to_download = MIN(chunk_fragment_size  , amount_left_to_download_in_chunk);

				
                /* 4. If amount_left_to_download_in_chunk is only larger than chunk_fragment_size  by a small amount then
                   the final download amount for each chunk will be very small. It will
                   cause ABR client's BW measurements to go for a toss. Detect if the difference is smaller than 
                   min_num_bytes_to_download; if it is, then size_to_download is bumped up to amount_left_to_download_in_chunk.
                   So that the final iteration which would have been less than min_num_bytes_to_download is avoided 
                   altogether.
                  
                   Worked example: min_num_bytes_to_download = 37KBytes; size_to_download = 50KB; amount_left_to_download_in_chunk = 55KB;
                   This will cause next iteration to download only 5KB, which is not ideal. So we bump up size_to_download to 55KB.
                   Note that sending small amounts of data at wrap around point is OK as we're sending more_to_come status.
                */                

                unsigned int min_num_bytes_to_download = min_num_quantums_to_download * lcm;
                if (amount_left_to_download_in_chunk < (size_to_download + min_num_bytes_to_download))
                {
                    size_to_download = amount_left_to_download_in_chunk;
                }
            }
            else /* chunked encoding case*/
            {       
    
                /* Since we don't know the exact chunk size, we keep downloading in terms of chunk_fragment_size */
                chunk_fragment_size     = FRAGMENT_SIZE;
                unsigned int remainder = chunk_fragment_size  % lcm;
                chunk_fragment_size  -= remainder;
                size_to_download = chunk_fragment_size ;        
            }
        }
        else /* subtitle case */
        {
            size_to_download = MIN(m_current_downloaded_chunk_size, amount_left_to_download_in_chunk);
        }
    }  

    XDEBUG_TRACE1_2("for %s size_to_download is %d", GetSessionTypeString(m_session_type), size_to_download);  

    memset(&downloader_nfy_info,0,sizeof(downloader_nfy_info));

/*required only in debug build*/
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    /* get the pointers to the next free spaces in the buffer, only for debuging purpose*/
    m_buffer.GetWritePointers(&cyclic_buff_to_read.buff_length,
                              &cyclic_buff_to_read.p_buff,
                              &cyclic_buff_to_read.buff_aux_length,
                              &cyclic_buff_to_read.p_buff_aux);
    
    XDEBUG_TRACE2_5("for %s write pointers are before padding: buff_length =%u, p_buff =%p, buff_aux_length= %d, p_buff_aux= %p",
                    GetSessionTypeString(m_session_type),
                    cyclic_buff_to_read.buff_length,
                    cyclic_buff_to_read.p_buff,
                    cyclic_buff_to_read.buff_aux_length,
                    cyclic_buff_to_read.p_buff_aux); 
#endif
    
    memset(&cyclic_buff_to_read,0,sizeof(cyclic_buff_to_read));
    
    m_network_chunks.Clear();
    if((0 == m_total_downloaded_chunk_bytes) && (m_is_subtitle_download == XFALSE))
    {
        /* check if we need to add padding to the buffer -
           this is only done so that when we download a new chunk, the start address is
           always aligned. this is why we pad the buffer
           to the lcm  and when we will free the chunk the buffer manager will release it too.
        */
        padding_added = m_buffer.PadBufferToQuantumSize(lcm ,m_initial_padding);
        XDEBUG_TRACE1_2("for %s padding(garbage) bytes added= %lu", GetSessionTypeString(m_session_type), padding_added);
    }
    
    /* get the pointers to the next free spaces in the buffer
       we can read from the network into */
    m_buffer.GetWritePointers(&cyclic_buff_to_read.buff_length,
                              &cyclic_buff_to_read.p_buff,
                              &cyclic_buff_to_read.buff_aux_length,
                              &cyclic_buff_to_read.p_buff_aux);

    XDEBUG_TRACE1_5("for %s write pointers are after padding: buff_length= %u, p_buff= %p, buff_aux_length= %d, p_buff_aux= %p",
                    GetSessionTypeString(m_session_type),
                    cyclic_buff_to_read.buff_length,
                    cyclic_buff_to_read.p_buff,
                    cyclic_buff_to_read.buff_aux_length,
                    cyclic_buff_to_read.p_buff_aux);
    
   

    /*begin of segment download - figure out the start of the segment and store it */    
    if(0 == m_total_downloaded_chunk_bytes)
    {
        m_abr_cyclic_buff_to_read = cyclic_buff_to_read;

        XDEBUG_TRACE1_5("for %s write pointers for begin of chunk: buff_length =%u, p_buff=%p, buff_aux_length=%d, p_buff_aux=%p",
                        GetSessionTypeString(m_session_type),
                        m_abr_cyclic_buff_to_read.buff_length,
                        m_abr_cyclic_buff_to_read.p_buff,
                        m_abr_cyclic_buff_to_read.buff_aux_length,
                        m_abr_cyclic_buff_to_read.p_buff_aux);
    }
    /* To take  care of free in the middle of download, here we update the free space 
       that we have used for this chunk download. This should happen  
       for all cases and not only in the beginning of segment download */ 

    m_abr_cyclic_buff_to_read.buff_length = cyclic_buff_to_read.buff_length;

    
    /* if there is no need of the aux part of the buffer */
    if(size_to_download <=  cyclic_buff_to_read.buff_length)
    {
        network_read_chunk.m_p_buff = cyclic_buff_to_read.p_buff;
        network_read_chunk.m_buff_length = size_to_download;
        m_network_chunks.Insert(&network_read_chunk);
    }
    else
    {
        if((cyclic_buff_to_read.p_buff_aux == NULL) ||
           ((cyclic_buff_to_read.buff_aux_length + cyclic_buff_to_read.buff_length )< size_to_download))
        {
            /* not enough space in the buffer, return a NO_MEMORY status to ABR-LIB */
            XDEBUG_WARN1_1("for %s not enough space in the buffer for the next chunk", GetSessionTypeString(m_session_type));

            to_perform_read = XFALSE;
            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAITING_FOR_SPACE);
            downloader_nfy_info.tag             = E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED;
            downloader_nfy_info.downloadHandle          = m_downloadHandle;
            downloader_nfy_info.userdata            = m_p_user_data;
            downloader_nfy_info.context             = m_http_context;
            downloader_nfy_info.status              = MS_STATUS_OK;
            downloader_nfy_info.u.data_received.is_eof  = XFALSE;
            downloader_nfy_info.u.data_received.object_data.data= (unsigned char*)NULL;
            downloader_nfy_info.u.data_received.object_data.dataByteCount = 0;
            downloader_nfy_info.u.data_received.abr_progress_status = ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE;
            downloader_nfy_info.u.data_received.pointer_file_aquision_status = MS_STATUS_OK;
            SendNfyToClient(&downloader_nfy_info);
        }
        else
        {
            XDEBUG_WARN1_1("for %s both main and aux are present in this read request", GetSessionTypeString(m_session_type));
        
            network_read_chunk.m_p_buff      = cyclic_buff_to_read.p_buff;
            network_read_chunk.m_buff_length = cyclic_buff_to_read.buff_length;
            m_network_chunks.Insert(&network_read_chunk);

            /* if we're using the Aux buffer then we need to copy the start pointer - to deal with 
               the case where free was called and aux became available after a download was started  */ 
            m_abr_cyclic_buff_to_read.p_buff_aux = m_buffer.GetStartAddress(); 
                        
            network_read_chunk.m_p_buff      = cyclic_buff_to_read.p_buff_aux;
            network_read_chunk.m_buff_length = (size_to_download - cyclic_buff_to_read.buff_length);
            m_network_chunks.Insert(&network_read_chunk);

            /* When using AUX, check that we're in quantum; When not doing TM, we can go out of alignment in this case: 
               1. Download is started when free space is there as a single piece: (USed - Free - Used) 
               2. Buffer is adjusted to quantum.
               3. Size_to_download that is calculated fits in the free space, so download is started. 
               4. ABR frees some space, so the free space increases till end of buffer and then after wraparound. ( F - U - F ).
               5. The free-d space will be probably not in multiple of quantum size, so the remaining free space is not in quantum.
               6. The remaining free space is not enough to download the present segment so we have to go for AUX.
               7. Now, if are out of quantum at wrap around point.

               This situation is unlikely to happen though, so it is not handled - instead there's only assert.
               
               The solution is to trim this read to quantum and add padding to end of buffer. For TM case we should use add padding 
               all the way till the end of the buffer and use only aux. */

            MS_ASSERT(cyclic_buff_to_read.buff_length % lcm == 0);
            
        }
    }

    if(to_perform_read == XTRUE)
    {
        XDEBUG_TRACE2_2("for %s going to download %lu bytes from the net", GetSessionTypeString(m_session_type), size_to_download);
        BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ_DONE);
        /* performing the actual data retrival from the network */
        m_p_network_reader->Recv(&m_network_chunks);
    }
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::SendNfyToClient(ABR_DOWNLOADER_NFY_INFO *p_downloader_nfy_info)
{
    XDEBUG_DEFINE_FUNC_INFO("SendNfyToClient");

    XDEBUG_TRACE3_1("ABR_DOWNLOADER_NFY_INFO_TYPE = %d",p_downloader_nfy_info->tag);

    if(m_callback_func != NULL)
    {
	m_callback_func(p_downloader_nfy_info);
    }
    else
    {
	MS_ASSERT_ZERO("no client callback registered!!!");
    }
    return;
}

/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::RaiseEventToClient(ABR_DOWNLOADER_EVENT_TYPE	event_type,
					MS_STATUS			ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseEventToClient");

    ABR_DOWNLOADER_EVENT_INFO event_info;

    event_info.tag	 = event_type;
    event_info.userdata = m_p_user_data;
    event_info.status	 = ms_status;

    XDEBUG_TRACE2_1("ABR_DOWNLOADER_EVENT_TYPE = %d",event_type);

    if(m_event_func != NULL)
    {
	m_event_func(&event_info);
    }
    else
    {
	MS_ASSERT_ZERO("no client event function registered!!!");
    }
    return;
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<< Buffering FSM implementation >>>>>>>>>>>>>>>>>>>>>>>>*/
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/**
 * @brief setting a new state in the buffering FSm of this filter
 * @pre
 *
 * @param new_state the new state to set
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::BufferingFsmSetState(_in_ BUFFER_FSM_STATE    new_state)

{
    XDEBUG_DEFINE_FUNC_INFO("BufferingFsmSetState");

    XDEBUG_TRACE2_3(
	"for %s Changing Abrdownloaer Buffering FSM state: "
	"from old state = %s to new state = %s",
	GetSessionTypeString(m_session_type),
	BufferStateToString(m_buffer_fsm_state),
	BufferStateToString(new_state));

    m_buffer_fsm_state = new_state;

    return;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief final buffering state machine of this fileter
 * @pre
 *
 * @param event the event accured
 * @param p_data relevnt data for the event occured
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::BufferingFsm(_in_ BUFFER_FSM_EVENT	 event,
				  _in_ BUFFER_FSM_DATA	   *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("BufferingFsm");

    XDEBUG_TRACE1_3("for %s Received event %s at state %s",
					GetSessionTypeString(m_session_type),
		    BufferFsmEventToString(event),
		    BufferStateToString(m_buffer_fsm_state));

    /* sanity checks */
    MS_ASSERT((m_buffer_fsm_state > E_BUFFER_FSM_STATE_INVALID) &&
	      (m_buffer_fsm_state < E_BUFFER_FSM_STATE_LAST));

    MS_ASSERT((event > E_BUFFER_FSM_EVENT_INVALID) &&
	      (event < E_BUFFER_FSM_EVENT_LAST));

    switch (event)
    {
	case E_BUFFER_FSM_EVENT_INVALID:
	case E_BUFFER_FSM_EVENT_LAST:
	    MS_ASSERT("Invalid buffer fsm event");
	    break;
	case E_BUFFER_FSM_EVENT_ISSUE_READ_REQUEST:
	    /* going to perform the next (async)actioins:
	       1) Send  SetOpt to set for the new url
	       2) send http get request for the new chunk
	       3) Recive and parse the get response
	       in order to get the content length header (chunk size)*/
	    HandleBufferEventReadRequest(p_data->u.p_issue_http_request);
	    break;
	case E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE:
	    HandleBufferEventSetOptDone(p_data->ms_status);
	    break;
	case E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT:
	    HandleBufferEventSendHttpHeadersDone(p_data->ms_status);
	    break;
	case  E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED:
	    HandleBufferEventRecvHttpHeadersDone(p_data->ms_status,
						 p_data->u.response_received);
	    break;
	case E_BUFFER_FSM_EVENT_OPEN_DONE:
	    HandleBufferEventNetworkConnectionOpened(p_data->ms_status);
	    break;
	case E_BUFFER_FSM_EVENT_CLOSE_DONE:
	    HandleBufferEventNetworkConnectionClosed(p_data->ms_status);
	    break;
	case E_BUFFER_FSM_EVENT_READ_DONE:
	    HandleBufferEventReadDone(p_data->ms_status,
				      p_data->u.num_downloded_bytes,p_data->is_eof);
	    break;
	case E_BUFFER_FSM_EVENT_FREE_OBJECT_DATA:
	    HandleBufferEventFreeChunk(p_data->u.p_free_object_data);
	    break;
	case E_BUFFER_FSM_EVENT_UPDATE_DATA:
	    HandleBufferEventUpdateData(p_data->ms_status);
	    break;
	case E_BUFFER_FSM_EVENT_CANCEL_CHUNK:
	    HandleBufferEventCancelChunk();
	    break;
	case E_BUFFER_FSM_EVENT_CANCEL_CHUNK_DONE:
	    HandleBufferEventCancelChunkDone(p_data->ms_status);
	    break;
    }/* switch */
}
/*---------------------------------------------------------------------------*/
/**
 * @brief handeling the read chunk event of the buffering state machine.
 this function will initiate the chunk retrival from the network by setting its url to the network onject
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::HandleBufferEventReadRequest(_in_ const ABR_ISSUE_HTTP_REQUEST_INFO *p_issue_http_request)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventReadRequest");

    NET_LAYER::NET_SET_OPT_ENTRY    set_opt_entry[3];
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    char buffer[MAX_RANGE_HEADER_STRING_LENGTH]={0};
#endif 

    XDEBUG_TRACE3_0("in");

    m_is_downloading_pointer_file = p_issue_http_request->is_pointer_file;
    m_http_context = (void*)p_issue_http_request->context;

    m_start_position = p_issue_http_request->start_position;
    m_request_size = p_issue_http_request->request_size;    
    m_initial_padding = p_issue_http_request->initial_padding;
    m_is_iframe_trickplay = p_issue_http_request->is_iframe_trickplay;
    
	/* XDEBUG has trouble printing "%llu", so first it is printed to a local buffer and then passed to xdebug */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    snprintf(buffer, MAX_RANGE_HEADER_STRING_LENGTH, "%llu-%llu", m_request_size, m_start_position);
    
    XDEBUG_TRACE1_4("for %s byterange(length@offset)%s & m_initial_padding = %d & m_is_iframe_trickplay = %d",
                    GetSessionTypeString(m_session_type), buffer, m_initial_padding, m_is_iframe_trickplay);
#endif 

    m_total_downloaded_chunk_bytes = 0;

    if(m_is_downloading_pointer_file == XTRUE)
    {
        XDEBUG_TRACE1_0("ABR requested to retrieve a manifest/playlist file");
    }

    switch(m_buffer_fsm_state)
    {
    case E_BUFFER_FSM_STATE_INVALID:
    case E_BUFFER_FSM_STATE_LAST:
        MS_ASSERT_ZERO("unexpected state");
        break;
    case E_BUFFER_FSM_STATE_WAIT_READ:
    case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
        /* if after cancel ABR calls again to read chunk we're starting the read process as usual*/
        /* 1) first action in the read chunk process is to set the url for the chunk */
        /* the rest actions will be done in the NetworkReaderCallback funtion once the set opt action is done
           2) send http get request for the new chunk
           3) Recive and parse the get response
           in order to get the content length header (chunk size)*/
        BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE);

        /* url char pointer is going to be passed to the newtwork thread,
           so we don't want to have it on the stack */
        strcpy(m_url, p_issue_http_request->url);

        /* setting the url */
        set_opt_entry[0].type   = NET_LAYER::E_NET_SET_OPT_TYPE_URL;
        set_opt_entry[0].value  = m_url;

        /* setting the streaming type, so FLM can set streaming priority */
        m_net_streaming_type   = NET_LAYER::NET_STREAMING_TYPE_ABR_PLAY;
        set_opt_entry[1].type  = NET_LAYER::E_NET_SET_OPT_TYPE_STREAMING_TYPE;
        set_opt_entry[1].value = (void*)&m_net_streaming_type;

        XDEBUG_TRACE3_2("for %s Set new url for the network object: %s", GetSessionTypeString(m_session_type), m_url);

        if (p_issue_http_request->timeout != -1 )
        {
            set_opt_entry[2].type  = NET_LAYER::E_NET_SET_OPT_TYPE_SEND_RECV_TIMEOUT;
            set_opt_entry[2].value = (void*)p_issue_http_request->timeout;

            XDEBUG_TRACE1_3("Setting time out of %d for session type %s url %s", set_opt_entry[2].value, GetSessionTypeString(m_session_type), m_url);
            /* object network set opt call is  async */
            m_p_network_reader->SetOpt(set_opt_entry, 3);
        }
        else
        {
            /* object network set opt call is  async */
            m_p_network_reader->SetOpt(set_opt_entry, 2);
        }
        break;
    case E_BUFFER_FSM_STATE_WAITING_FOR_SPACE:
    case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
    case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
        MS_ASSERT_ZERO("Read chunk event is not expected in this state");
        break;
    }

    return;
}
/*---------------------------------------------------------------------------*/
void ABR_DOWNLOADER::HandleBufferEventSetOptDone(MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventSetOptDone");
    NET_LAYER::NETWORK_HEADER    header;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    char buffer[MAX_RANGE_HEADER_STRING_LENGTH]={0};
#endif 

    switch(m_buffer_fsm_state)
    {
    case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
        /* cleaning the headers list before using it*/
        if ( MS_STATUS_OPERATION_CANCELED == ms_status)
        {
            XDEBUG_WARN1_0("got set opt cancelled status from net object in WaitChunkSize-ignore"); 
        }
        else 
        {
            m_network_headers.Clear();
            header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
            m_network_headers.Insert(&header);

            /* if both request size and start offset are 0 then no range should be set */
            if (!((0 == m_request_size)&&(0 == m_start_position)))
            {
                header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
                memset(header.u.m_range, 0, MAX_RANGE_HEADER_STRING_LENGTH);        

            /* XDEBUG has trouble printing "%llu", so first it is printed to a local buffer and then passed to xdebug */        
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
                snprintf(buffer, MAX_RANGE_HEADER_STRING_LENGTH, "len=%llu@offset=%llu", m_request_size, m_start_position);
                XDEBUG_TRACE1_1("range is %s", buffer);
#endif 

                if ((0 != m_request_size)&&(0 != m_start_position))
                {
                    XDEBUG_WARN1_0("Setting range using the format '<offset>-<to>'");       
                    snprintf(header.u.m_range, 
                             MAX_RANGE_HEADER_STRING_LENGTH,
                             "%llu-%llu", 
                             m_start_position, 
                             m_start_position + m_request_size - 1);
                }
                else if ((0 == m_request_size)&&(0 != m_start_position))
                {
                    XDEBUG_WARN1_0("Setting range using the format '<offset>-'");
                    snprintf(header.u.m_range,
                             MAX_RANGE_HEADER_STRING_LENGTH,
                             "%llu-", 
                             m_start_position);
                }
                else if ((0 != m_request_size)&&(0 == m_start_position))
                {
                    XDEBUG_WARN1_0("Setting range using the format '0-<size>'");
                    snprintf(header.u.m_range,
                             MAX_RANGE_HEADER_STRING_LENGTH,
                             "0-%llu", 
                             m_request_size-1);
                }
                XDEBUG_TRACE3_1("range field value:%s", header.u.m_range);
                m_network_headers.Insert(&header);
            }
            else
            {
                XDEBUG_WARN1_0("Not setting range to get the whole chunk/file");      
            }

            /* sending the HTTP GET request (async call)*/
            m_p_network_reader->Send(&m_network_headers);
        }
        break;
    case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
        if ( MS_STATUS_OPERATION_CANCELED == ms_status)
        {
            XDEBUG_TRACE1_0("got cancelled status from net object, on set opt done operation-ignore");
            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
        }
        else if (MS_STATUS_OK == ms_status)
        {
            XDEBUG_WARN1_0("set opt done with MS_STATUS_OK in canceling state- ignore");
        }
        else
        {
            MS_ASSERT_ZERO("set opt done CB is not expected in this state");
        }
        break;
    case E_BUFFER_FSM_STATE_WAITING_FOR_SPACE:
    case E_BUFFER_FSM_STATE_WAIT_READ:
    case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
        XDEBUG_WARN1_1("set opt done CB was called in state %s",
                       BufferStateToString(m_buffer_fsm_state));
        MS_ASSERT_ZERO("SetOptDone CB in unexpected state");
        break;

    case E_BUFFER_FSM_STATE_INVALID:
    case E_BUFFER_FSM_STATE_LAST:
        MS_ASSERT_ZERO("invalid state");
        break;
    }

    return;
}

/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::HandleBufferEventSendHttpHeadersDone(MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventSendHttpHeadersDone");

    switch(m_buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	    /*main flow: going to read the HTTP rersponse*/
	    m_p_network_reader->Recv(&m_network_headers);
	    break;
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    if ( MS_STATUS_OPERATION_CANCELED == ms_status)
	    {
		XDEBUG_TRACE1_0("got cancelled status from net object, on send headers done operation-ignore");
		BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
	    }
	    else if (MS_STATUS_OK == ms_status)
	    {
		XDEBUG_WARN1_0("send header done with MS_STATUS_OK in canceling state- ignore");
	    }
	    else
	    {	MS_ASSERT_ZERO("send headers done is not expected in this state");	}
	    break;
	case E_BUFFER_FSM_STATE_WAITING_FOR_SPACE:
	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	    MS_ASSERT_ZERO("send headers done event in unexpected state");
	    break;
	case E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::HandleBufferEventRecvHttpHeadersDone(MS_STATUS ms_status,
							  HTTP_RESPONSE_RECEIVED_INFO response_received)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventRecvHttpHeadersDone");
    NET_LAYER::NETWORK_CHUNK    network_read_chunk;
    ABR_DOWNLOADER_NFY_INFO downloader_nfy_info;
    MS_STATUS latest_missed_chunk_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
    MS_STATUS latest_pointer_file_aquision_status = MS_STATUS_OK;
    XBOOL notify_response = XFALSE;
    XBOOL notify_error = XFALSE;
    ABR_ASYNC_RESULT abr_async_result = ABR_ASYNC_RESULT_COMPLETE;
    
    if(m_is_downloading_pointer_file == XTRUE)
    {
        /* updating the status of the pointer file download to be use in case of poiner file retrieval failure */
        latest_pointer_file_aquision_status = ms_status;
    }
    memset(&downloader_nfy_info,0,sizeof(downloader_nfy_info));

    switch(m_buffer_fsm_state)
    {
    case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
        switch(ms_status)
        {
        case MS_STATUS_OK:
            if (!m_is_chunked_encoding)
            {
                m_current_downloaded_chunk_size = response_received.content_length;
                snprintf(m_current_downloaded_content_length,ABR_MS_MAX_CONTENT_LEN,"%lu",response_received.content_length);
                /* verify that there's space allocated for pointer/manifest/playlist file */
                if ((m_is_downloading_pointer_file == XTRUE) && (m_current_downloaded_chunk_size > MANIFEST_FILE_MAX_SIZE))
                {
                    MS_ASSERT_ZERO("pointer/playlist/manifest file is bigger than allocated size");
                    XDEBUG_ERR1_1("pointer/playlist/manifest file of size %u is bigger than allocated size", m_current_downloaded_chunk_size);
                    notify_error            = XTRUE;
                    abr_async_result        = ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED;
                }
            }
            else
            {
                /* In case of chunked encoding, use an estimated size and ASSUME that HTTPC passes the EOF correctly */
                m_current_downloaded_chunk_size = m_buffer.GetCapacity() / MAX_HTTP_SEGMENTS_TO_BUFFER; /* This will be 4 chunks*/ 
                XDEBUG_TRACE1_1("Server is using chunked encoding, setting estimated m_current_downloaded_chunk_size to %d", 
                                m_current_downloaded_chunk_size);
            }
            
            if( (response_received.content_length % MPEG_PACKET_SIZE != 0) &&
                (m_is_ts_quantum_required == XTRUE) &&
                (response_received.content_length != (unsigned long)ILLEGAL_CHUNK_SIZE)&&
                (m_is_downloading_pointer_file == XFALSE))
            {
                MS_ASSERT("chunk is not in quantum of (MPEG_PACKET_SIZE)188, failing download");
                notify_error = XTRUE;
                abr_async_result = ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED;
            }
            else if (notify_error != XTRUE)
            {
                notify_response = XTRUE;
            }
            break;
        case MS_STATUS_OPERATION_CANCELED:
            /* do nothing as cancel done callback is expected soon (or already called), and we'll do the needed there */
            XDEBUG_TRACE1_0("got cancelled status from net object, on rcv headers done operation -ignore");
            break;
        case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
            notify_response = XTRUE;
            break;
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_OUT_OF_RANGE:
            /* all of those statuses should be considered as chunk loss */
            latest_missed_chunk_status = ms_status;
            XDEBUG_TRACE1_0("object not found (http 404), stoping this chunk retrieval and informing ABR lib");
            
            notify_error            = XTRUE;
            abr_async_result        = ABR_ASYNC_RESULT_SERVER_UNREACHABLE;
            break;
        case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
        case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
        case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
        default:
            /* this erorr return in illegsome cases from FLM (Evolution) */
            XDEBUG_ERR1_1("got ms status %s",MS_COMMON::StatusToString(ms_status));
            RaiseEventToClient(E_ABR_DOWNLOADER_EVENT_IP_STREAMING_SERVICE_FAILURE,ms_status);

            notify_error = XTRUE;
            abr_async_result         = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;

            XDEBUG_TRACE1_0("Unspecified IP err got from the network object, faling this chunk retrival");
            break;
        }

        if (ms_status != MS_STATUS_OPERATION_CANCELED )
        {
            MS_ASSERT(notify_response != notify_error);
        }

        /* In curl net layer, the "read" operation is still active when headers are received
           but data download has not yet been asked for by ABR client lib. In FLM, there's no 
           active operation from the FLM API perspective. So the FSM is put into different states. */    
#ifdef ENABLE_CURL_NET_LAYER
        if (notify_response == XTRUE) 
        {
            /* status is OK, then read is still active and ABR lib will be notified about response.  */
            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ_DONE);
        }
        else 
        {
            /* status is NOt OK, then read is NOT active any more as transfer complete will be called.  */
            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
        }
#else 
        BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
#endif 
        if (notify_response == XTRUE)
        {
            notify_response                             = XFALSE;
            downloader_nfy_info.tag                     = E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE;
            downloader_nfy_info.downloadHandle          = m_downloadHandle;
            downloader_nfy_info.userdata                = m_p_user_data;
            downloader_nfy_info.context                 = m_http_context;
            downloader_nfy_info.status                  = ms_status;
            downloader_nfy_info.u.response_received.content_length = response_received.content_length ; /*may be lenth no need to send*/
            downloader_nfy_info.u.response_received.status_code = response_received.status_code;
            downloader_nfy_info.u.response_received.pointer_file_aquision_status = latest_pointer_file_aquision_status;
            downloader_nfy_info.u.response_received.latest_missed_chunk_status = latest_missed_chunk_status;
            SendNfyToClient(&downloader_nfy_info);
        }
        else if (notify_error == XTRUE)
        {
            notify_error                                = XFALSE;
            downloader_nfy_info.tag                     = E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE;
            downloader_nfy_info.downloadHandle          = m_downloadHandle;
            downloader_nfy_info.userdata                = m_p_user_data;
            downloader_nfy_info.context                 = m_http_context;
            downloader_nfy_info.status                  = ms_status;
            downloader_nfy_info.u.transfer_completed.reason = abr_async_result;
            SendNfyToClient(&downloader_nfy_info);
        }       
        break;
    case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
        if ( MS_STATUS_OPERATION_CANCELED == ms_status)
        {
            XDEBUG_TRACE1_0("got cancelled status from net object, on rcv header done operation-ignore");
            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
        }
        else if (MS_STATUS_OK == ms_status)
        {
            XDEBUG_WARN1_0("Read header done with MS_STATUS_OK in canceling state- ignore");
        }
        else
        {   MS_ASSERT_ZERO("Read header done event is not expected in this state"); }
        break;
    case E_BUFFER_FSM_STATE_WAITING_FOR_SPACE:
    case E_BUFFER_FSM_STATE_WAIT_READ:
    case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
        MS_ASSERT_ZERO("Recv headers done event is not expected in this state");
        break;
    case E_BUFFER_FSM_STATE_INVALID:
    case E_BUFFER_FSM_STATE_LAST:
        MS_ASSERT_ZERO("invalid state");
        break;

    }
    return;
}
/*---------------------------------------------------------------------------*/

/**
 * @brief handle end of chunk retrieval from the network
 * @pre
 *
 * @param download_status the download status returned by the nectwork object
 * @param num_downloded_bytes actual num download bytes
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::HandleBufferEventReadDone(MS_STATUS  download_status,
					       unsigned int  num_downloded_bytes,
											   XBOOL is_eof)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventReadDone");
    ABR_DOWNLOADER_NFY_INFO downloader_nfy_info;
    ABR_HTTP_TRANSFER_PIECE  buff_goes_to_abrlib[1];
    MS_STATUS ms_status = MS_STATUS_OK;
    MS_STATUS latest_pointer_file_aquision_status = MS_STATUS_OK;
    XBOOL is_space_available = XTRUE;
    XBOOL is_more_data_to_come = XFALSE;
    size_t transfer_piece_address_offset = 0;
    int aux_byte_offset = 0;

    if(m_is_downloading_pointer_file == XTRUE)
    {
        /* updating the status of the pointer file download to be use in case of poiner file retrieval failure */
        latest_pointer_file_aquision_status = download_status;
    }
    memset(&downloader_nfy_info,0,sizeof(downloader_nfy_info));
    memset(&buff_goes_to_abrlib,0,sizeof(buff_goes_to_abrlib));
    
    XDEBUG_TRACE1_3("for %s num byte downloaded is %d and is_eof=%d", GetSessionTypeString(m_session_type), num_downloded_bytes, is_eof);

    switch(m_buffer_fsm_state)
    {
    case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
        switch(download_status)
        {
        case MS_STATUS_OK:
            if(m_is_downloading_pointer_file == XFALSE)
            {
                transfer_piece_address_offset = m_total_downloaded_chunk_bytes;
                m_total_downloaded_chunk_bytes += num_downloded_bytes;
            
                /* num bytes downloaded is not expected to be more than what we requested */
                if(!m_is_chunked_encoding)
                {
                    MS_ASSERT((m_total_downloaded_chunk_bytes <= m_current_downloaded_chunk_size) ||
                              (m_current_downloaded_chunk_size == (unsigned long)ILLEGAL_CHUNK_SIZE));
                }

                /* update the buffer goes to Abrlib.
                   it should include data since last data report and data downloaded until this point for the current chunk */
                if(num_downloded_bytes <=  m_abr_cyclic_buff_to_read.buff_length)
                {
                    char * ptr_to_notify = m_abr_cyclic_buff_to_read.p_buff + transfer_piece_address_offset;

                    /* if reading a single chunk after wraparound then account for that */
                    if (ptr_to_notify > m_buffer.GetStartAddress() + m_buffer.GetCapacity())
                    {
                        ptr_to_notify -= m_buffer.GetCapacity();
                        XDEBUG_TRACE1_2("for %s buff after wrap around case, ptr reduced by %d",
                                        GetSessionTypeString(m_session_type), m_buffer.GetCapacity());
                    }

                    downloader_nfy_info.u.data_received.object_data.data = (unsigned char *)ptr_to_notify;
                    downloader_nfy_info.u.data_received.object_data.dataByteCount   = num_downloded_bytes;
                    downloader_nfy_info.u.data_received.abr_progress_status     = ABR_ASYNC_PROGRESS_IO_PENDING;
                    XDEBUG_TRACE1_3("for %s Notifying  main buf to abr, main buf = 0x%x len =%d",
                                    GetSessionTypeString(m_session_type),
                                    downloader_nfy_info.u.data_received.object_data.data,  
                                    downloader_nfy_info.u.data_received.object_data.dataByteCount);

                }
                else
                {
                    /* assert that wrap around really happened */
                    MS_ASSERT(m_abr_cyclic_buff_to_read.p_buff + transfer_piece_address_offset + num_downloded_bytes > 
                              m_buffer.GetStartAddress() + m_buffer.GetCapacity());

                    XDEBUG_TRACE1_1("for %s both main and aux are present in this read done", GetSessionTypeString(m_session_type));

                    is_more_data_to_come = XTRUE;

                    downloader_nfy_info.u.data_received.object_data.data = (unsigned char *)m_abr_cyclic_buff_to_read.p_buff + transfer_piece_address_offset;
                    downloader_nfy_info.u.data_received.object_data.dataByteCount = m_abr_cyclic_buff_to_read.buff_length;
                    downloader_nfy_info.u.data_received.abr_progress_status = ABR_ASYNC_PROGRESS_MORE_DATA_TO_COME;

                    /*temp store the data to be send to abr lib*/
                    buff_goes_to_abrlib[0].data = (unsigned char *)m_abr_cyclic_buff_to_read.p_buff_aux;
                    buff_goes_to_abrlib[0].dataByteCount = num_downloded_bytes - m_abr_cyclic_buff_to_read.buff_length;

                    XDEBUG_TRACE1_5("for %s Notifying both main and aux to abr, main buf = 0x%x len =%d aux buf = 0x%x aux len = %d",
                                    GetSessionTypeString(m_session_type),
                                    downloader_nfy_info.u.data_received.object_data.data,  
                                    downloader_nfy_info.u.data_received.object_data.dataByteCount, 
                                    buff_goes_to_abrlib[0].data, buff_goes_to_abrlib[0].dataByteCount);

                }
            
                ms_status = m_buffer.AdvanceWritePointers(num_downloded_bytes);
                /* check if there are memory problems*/
                if(ms_status != MS_STATUS_OK)
                {
                    is_space_available = XFALSE;

                    MS_ASSERT_ZERO("buffer manager failed to advance write pointers, retruning INSUFFICIENT_MEMORY to ABRlib");
                    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAITING_FOR_SPACE);
                    downloader_nfy_info.u.data_received.abr_progress_status = ABR_ASYNC_PROGRESS_WAITING_FOR_SPACE;
                }
            }
            else/*manifest file case*/
            {
                if (m_p_pointer_file_buffer != NULL)
                {
                    XDEBUG_TRACE3_1("m_p_pointer_file_buffer is not null= %x\n",m_p_pointer_file_buffer);
                    downloader_nfy_info.u.data_received.object_data.data =(unsigned char*)m_p_pointer_file_buffer;
                }
                downloader_nfy_info.u.data_received.object_data.dataByteCount   = num_downloded_bytes;
                downloader_nfy_info.u.data_received.abr_progress_status = ABR_ASYNC_PROGRESS_IO_PENDING;
            }/*end manifest file case*/

            if ((is_eof == XFALSE) && (m_is_downloading_pointer_file == XFALSE)&&(is_space_available == XTRUE))
            {
                /*EOF is not set but requested databytes downloaded then set EOF flag to true and update the state accordingly*/
                if ((m_request_size != 0)&&(num_downloded_bytes == m_request_size))
                {
                    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
                    is_eof = XTRUE;
                    m_total_downloaded_chunk_bytes = 0;
                }           
            }
            else if(is_eof == XTRUE)
            {
                BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);

                if(m_is_downloading_pointer_file == XFALSE)
                {
                    if(!m_is_chunked_encoding)
                    {
                        MS_ASSERT(m_total_downloaded_chunk_bytes == m_current_downloaded_chunk_size);
                    }
                    XDEBUG_TRACE1_2("chunk completely downloaded (%lu bytes), content-length is %lu bytes",
                                    m_total_downloaded_chunk_bytes, m_current_downloaded_chunk_size);
                }
                m_total_downloaded_chunk_bytes = 0;
            }
            
            /*pass transfer piece to ABR lib*/
            downloader_nfy_info.tag           = E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED;
            downloader_nfy_info.downloadHandle        = m_downloadHandle;
            downloader_nfy_info.userdata              = m_p_user_data;
            downloader_nfy_info.context               = m_http_context;
            downloader_nfy_info.status                = download_status;
            downloader_nfy_info.u.data_received.pointer_file_aquision_status = latest_pointer_file_aquision_status;
            /*Dont send EOF if more data need to notify*/
            downloader_nfy_info.u.data_received.is_eof= (is_more_data_to_come == XTRUE)?XFALSE:is_eof;
            SendNfyToClient(&downloader_nfy_info);

            if (is_more_data_to_come == XTRUE)
            {
                is_more_data_to_come = XFALSE;
                downloader_nfy_info.tag           = E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED;
                downloader_nfy_info.downloadHandle        = m_downloadHandle;
                downloader_nfy_info.userdata              = m_p_user_data;
                downloader_nfy_info.context               = m_http_context;
                downloader_nfy_info.status                = download_status;
                downloader_nfy_info.u.data_received.is_eof  = is_eof;
                /*update transfer piece from temp buffer*/
                downloader_nfy_info.u.data_received.object_data.data = buff_goes_to_abrlib[0].data;
                downloader_nfy_info.u.data_received.object_data.dataByteCount = buff_goes_to_abrlib[0].dataByteCount;
                downloader_nfy_info.u.data_received.abr_progress_status = ABR_ASYNC_PROGRESS_IO_PENDING;
                downloader_nfy_info.u.data_received.pointer_file_aquision_status = latest_pointer_file_aquision_status;
                SendNfyToClient(&downloader_nfy_info);
            }
            
            if(is_eof == XFALSE)
            {
                XDEBUG_TRACE2_0("maintain the same buffer state wait_read_done as more data is expected");
                ContinueReadingChunkData();
            }
            break;
        case MS_STATUS_OPERATION_CANCELED:
            XDEBUG_TRACE1_0("got cancelled status from net object, on rcv done operation-ignore");
            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
            break;
        case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
        case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
        case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
        default:
            /* this erorr return in some cases from FLM (Evolution) */
            XDEBUG_ERR1_1("got ms status %s",MS_COMMON::StatusToString(download_status));
            RaiseEventToClient(E_ABR_DOWNLOADER_EVENT_IP_STREAMING_SERVICE_FAILURE,download_status);

            XDEBUG_TRACE1_0("got connection or unspecified err from network, returning to ABRlib with NETWORK_UNAVAILABLE status");

            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
            downloader_nfy_info.tag                     = E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE;
            downloader_nfy_info.downloadHandle          = m_downloadHandle;
            downloader_nfy_info.userdata                = m_p_user_data;
            downloader_nfy_info.context                 = m_http_context;
            downloader_nfy_info.status                  = download_status;
            downloader_nfy_info.u.transfer_completed.reason = ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE;
            SendNfyToClient(&downloader_nfy_info);
            break;
        }
        break;
    case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
        if ( MS_STATUS_OPERATION_CANCELED == download_status)
        {
            XDEBUG_TRACE1_0("got cancelled status from net object, on rcv done operation-ignore");
            BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ);
        }
        else if (MS_STATUS_OK == download_status)
        {
            XDEBUG_WARN1_0("Read done with MS_STATUS_OK in canceling state - ignore");
        }
        else
        {
            MS_ASSERT_ZERO("Read done event is not expected in this state");
        }
        break;
    case E_BUFFER_FSM_STATE_WAITING_FOR_SPACE:
    case E_BUFFER_FSM_STATE_WAIT_READ:
    case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
        MS_ASSERT_ZERO("Read done event is not expected in this state");
        break;
    case E_BUFFER_FSM_STATE_INVALID:
    case E_BUFFER_FSM_STATE_LAST:
        MS_ASSERT_ZERO("invalid state")
            break;
    }
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::HandleBufferEventCancelChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventCancelChunk");
    XDEBUG_TRACE3_0("in");

    switch(m_buffer_fsm_state)
    {
	/* NOTE: abr can call cancel chunk during session destroy in any state */
	case E_BUFFER_FSM_STATE_WAIT_READ:
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    XDEBUG_WARN1_0("chunk is already downloaded or cancelled, ignoring cancel call from ABRlib");
	    break;
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	case E_BUFFER_FSM_STATE_WAITING_FOR_SPACE:
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD);
	    XDEBUG_TRACE1_1("for %s calling the network object to cancel", GetSessionTypeString(m_session_type));
	    m_p_network_reader->Cancel();
	    break;
	case  E_BUFFER_FSM_STATE_INVALID:
	case E_BUFFER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state")
		break;
    }
    return;
}

/*---------------------------------------------------------------------------*/

/**
 * @brief freeing the memory of a chunk the ABR lib is done with
 (freeing a space in the chunk input buffer using the buffer manager object)
 * @pre
 *
 * @param p_circular_buffer_entry
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::HandleBufferEventFreeChunk(ABR_FREE_OBJECT_DATA_INFO  *p_free_object_data_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventFreeChunk");
    XULONG	num_bytes_to_release = 0;
    ABR_DOWNLOADER_NFY_INFO   downloader_nfy_info;

    memset(&downloader_nfy_info,0,sizeof(downloader_nfy_info));
    MS_STATUS   ms_status = MS_STATUS_OK;

    for(size_t i = 0; i<p_free_object_data_info->object_count; i++)
    {
	num_bytes_to_release += p_free_object_data_info->object_data[i].dataByteCount;

	XDEBUG_TRACE1_4("for %s Buffer to free is dataByteCount= %u, p_buff= %x, objectindex= %d",
					GetSessionTypeString(m_session_type),
			p_free_object_data_info->object_data[i].dataByteCount,
			p_free_object_data_info->object_data[i].data,i);
    }

    /* data must be alligned to packet size, unless we are freeing a chunk that was partially downloaded */
    if(((num_bytes_to_release % MPEG_PACKET_SIZE) != 0) && (m_is_ts_quantum_required == XTRUE));
    {
	XDEBUG_WARN1_1("num_bytes_to_release = %d not aligned to packet size. Freeing anyway",num_bytes_to_release);
    }

    /* If this is the present chunk that is being downloaded, then recede write pointers. A
       chunk that is being downloaded will never be completely presented, so it is never freed
       by doing advance read pointers. This check also assumes that there's no case where a
       cyclic object (chunk) which will exist only from an aux pointer. */


    if(p_free_object_data_info->object_count == MAX_OBJECT_COUNT_EXPECTED_IN_FREE)
    {
	if ((m_abr_cyclic_buff_to_read.p_buff_aux == (char*) p_free_object_data_info->object_data[0].data)&&
	    (m_abr_cyclic_buff_to_read.p_buff == (char*)p_free_object_data_info->object_data[1].data))
	{
	    XDEBUG_TRACE1_0("free for canceled chunk. Receding write pointers");
	    ms_status = m_buffer.RecedeWritePointers(num_bytes_to_release);
	}
	else
	{
	    if ((m_abr_cyclic_buff_to_read.p_buff == (char*) p_free_object_data_info->object_data[0].data) &&
		(m_abr_cyclic_buff_to_read.p_buff_aux ==(char*) p_free_object_data_info->object_data[1].data))
	    {
		XDEBUG_ERR1_0("free downloading chunk not unexpected until canceled");
	    }
	  
	    XDEBUG_TRACE1_0("free for presented chunk. Advancing Read pointers");
	    ms_status = m_buffer.AdvanceReadPointers(num_bytes_to_release);
	}
    }
    else
    {
	if((unsigned char*)m_abr_cyclic_buff_to_read.p_buff == p_free_object_data_info->object_data[0].data)
	{
	    XDEBUG_WARN1_0("Case of canceled chunk. Receding write pointers");
	    ms_status = m_buffer.RecedeWritePointers(p_free_object_data_info->object_data[0].dataByteCount);
	}
	else
	{
	    XDEBUG_TRACE1_0("Case of presented chunk. Advancing Read pointers");
	    ms_status = m_buffer.AdvanceReadPointers(p_free_object_data_info->object_data[0].dataByteCount);
	}
    }

    if(ms_status == MS_STATUS_OK)
    {
	if(m_buffer_fsm_state == E_BUFFER_FSM_STATE_WAITING_FOR_SPACE)
	{
	    BufferingFsmSetState(E_BUFFER_FSM_STATE_WAIT_READ_DONE);

	    /*to notify ABRlib for free space available and also start downloading data on free space*/
	    downloader_nfy_info.tag			= E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED;
	    downloader_nfy_info.downloadHandle		= m_downloadHandle;
	    downloader_nfy_info.userdata		= m_p_user_data;
	    downloader_nfy_info.context			= m_http_context;
	    downloader_nfy_info.status			= MS_STATUS_OK;
	    downloader_nfy_info.u.data_received.is_eof	= XFALSE;
	    downloader_nfy_info.u.data_received.object_data.data= (unsigned char*)NULL;
	    downloader_nfy_info.u.data_received.object_data.dataByteCount = 0;
	    downloader_nfy_info.u.data_received.abr_progress_status = ABR_ASYNC_PROGRESS_IO_PENDING;
	    downloader_nfy_info.u.data_received.pointer_file_aquision_status = MS_STATUS_OK;
	    SendNfyToClient(&downloader_nfy_info);

	    ContinueReadingChunkData();
	}
    }
    else
    {
	MS_ASSERT_ZERO("buffer manager failed to advance read pointers");
	num_bytes_to_release = 0;
    }

    downloader_nfy_info.tag	              = E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE;
    downloader_nfy_info.downloadHandle	      = m_downloadHandle;
    downloader_nfy_info.userdata	      = m_p_user_data;
    downloader_nfy_info.u.object_data_freed.type = p_free_object_data_info->object_type;
    downloader_nfy_info.u.object_data_freed.size_freed = num_bytes_to_release ;
    SendNfyToClient(&downloader_nfy_info);

    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::HandleBufferEventUpdateData(MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventUpdateData");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT(status == MS_STATUS_OK);
    MS_ASSERT(m_buffer_fsm_state == E_BUFFER_FSM_STATE_WAIT_READ_DONE);

    /*Need to call flm suspend-maintain the same state
      response of this will be handled in read done*/
    m_p_network_reader->Suspend();
    return;
}
/*---------------------------------------------------------------------------*/

void ABR_DOWNLOADER::HandleBufferEventCancelChunkDone(MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventCancelChunkDone");

    ABR_DOWNLOADER_NFY_INFO	   downloader_nfy_info;
    XDEBUG_TRACE1_0("in");

    MS_ASSERT(status == MS_STATUS_OK);
   
    memset(&downloader_nfy_info,0,sizeof(downloader_nfy_info));

    downloader_nfy_info.tag			 = E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE;
    downloader_nfy_info.downloadHandle		 = m_downloadHandle;
    downloader_nfy_info.userdata		 = m_p_user_data;
    downloader_nfy_info.context			 = m_http_context;
    downloader_nfy_info.status			 = status;
    downloader_nfy_info.u.transfer_completed.reason = ABR_ASYNC_RESULT_CANCELLED;
    SendNfyToClient(&downloader_nfy_info);
    return;
}
/*---------------------------------------------------------------------------*/

/**
 * @brief handeling the opene is done clbck from the network object
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::HandleBufferEventNetworkConnectionOpened(MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HndleBufferEventNetworkConnectionOpened");

    ABR_DOWNLOADER_NFY_INFO	downloader_nfy_info;

    XDEBUG_TRACE1_0("in");

    MS_ASSERT(status == MS_STATUS_OK);
    MS_ASSERT(m_buffer_fsm_state == E_BUFFER_FSM_STATE_WAIT_READ);

    memset(&downloader_nfy_info,0,sizeof(downloader_nfy_info));

    downloader_nfy_info.tag	              = E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED;
    downloader_nfy_info.downloadHandle	      = m_downloadHandle;
    downloader_nfy_info.userdata	      = m_p_user_data;
    downloader_nfy_info.status		      = status;
    SendNfyToClient(&downloader_nfy_info);
    return;
}
/*---------------------------------------------------------------------------*/

/**
 * @brief hadle the connection closed event (closed clbck from the network object)
 * @pre
 *
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void ABR_DOWNLOADER::HandleBufferEventNetworkConnectionClosed(MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleBufferEventNetworkConnectionClosed");
    ABR_DOWNLOADER_NFY_INFO   downloader_nfy_info;

    XDEBUG_TRACE1_0("in");

    memset(&downloader_nfy_info,0,sizeof(downloader_nfy_info));
    downloader_nfy_info.tag	                = E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED;
    downloader_nfy_info.downloadHandle	        = m_downloadHandle;
    downloader_nfy_info.userdata		= m_p_user_data;
    downloader_nfy_info.status			= status;
    SendNfyToClient(&downloader_nfy_info);
    return;
}
/*---------------------------------------------------------------------------*/
void ABR_DOWNLOADER::NetworkReaderCallback(NET_LAYER::NET_NFY_INFO *p_info)
/*!<
  \Description: Called by the net layer on event completion
  \Parameters:
  \- p_response: Pointer to the response structure
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetworkReaderCallback");

    ABR_DOWNLOADER       *p_abrdownloader = (ABR_DOWNLOADER*)(p_info->p_user_data);
    BUFFER_FSM_DATA  buffering_fsm_data;
    NET_LAYER::NETWORK_HEADER    header;
    NET_LAYER::NETWORK_HEADER   *p_header;

    memset(&buffering_fsm_data,0, sizeof(buffering_fsm_data));
    XDEBUG_TRACE2_1("got network cb with status %s\n",MS_COMMON::StatusToString(p_info->ms_status));

    switch(p_info->tag)
    {
    case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
        XDEBUG_TRACE2_0("got open done cb\n");

        buffering_fsm_data.ms_status = p_info->ms_status;

        p_abrdownloader->BufferingFsm(E_BUFFER_FSM_EVENT_OPEN_DONE,
                                      &buffering_fsm_data);
        break;
    case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
        XDEBUG_TRACE2_0("got set opt done cb\n");
        buffering_fsm_data.ms_status = p_info->ms_status;

        p_abrdownloader->BufferingFsm(E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE,
                                      &buffering_fsm_data);
        break;
    case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
        XDEBUG_TRACE2_0("got send header done done cb\n");
        buffering_fsm_data.ms_status = p_info->ms_status;

        p_abrdownloader->BufferingFsm(E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT,
                                      &buffering_fsm_data);
        break;
    case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
        XDEBUG_TRACE2_0("got read response done cb");
        buffering_fsm_data.ms_status = p_info->ms_status;

        /* 1. Find the http response status code: */
        header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE_CODE;
        p_header = p_abrdownloader->m_network_headers.Find(&header);
        if (p_header == NULL)
        {
            XDEBUG_WARN1_0("didn't find response code header in the http reponse, useing fake 501 (server error)");
            /* this value signals that there is no status code header in the http response,
               this is the value should be returned to ABRlib in case there is no response code header */
            buffering_fsm_data.u.response_received.status_code = (unsigned long)501;
        }
        else
        {
            XDEBUG_TRACE1_1("found response code in the http response = %d",p_header->u.m_response_status_code);
            buffering_fsm_data.u.response_received.status_code = p_header->u.m_response_status_code;
        }

        /* 2. If reposne code is one of the OK, responses, then figure out content length */
        if ((buffering_fsm_data.u.response_received.status_code >= 200) && 
            (buffering_fsm_data.u.response_received.status_code <= 206))
        {
            header.m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH;
            p_header = p_abrdownloader->m_network_headers.Find(&header);
            if (p_header == NULL)
            {
                XDEBUG_WARN1_0("didn't find Content-Length header in the http reponse, will use all of the free buffer space");
                /* this value siganls that there is no content length header in the http response,
                   this is the value should be returned to ABRlib in case there is no content length header */
                buffering_fsm_data.u.response_received.content_length = (unsigned long)ILLEGAL_CHUNK_SIZE;

                /* Enable chunk encoding if network header has transfer encoded field set to true */
                header.m_type = NET_LAYER::E_NETWORK_HEADER_CHUNKED_ENCODING;
                p_header = p_abrdownloader->m_network_headers.Find(&header);
                if((p_header != NULL) && (p_header->u.m_is_xfer_encoding_chunked == XTRUE))
                {
                    p_abrdownloader->m_is_chunked_encoding = true; 
                }
                else
                {
                    p_abrdownloader->m_is_chunked_encoding = false;
                }
            }
            else
            {
                XDEBUG_TRACE3_1("found Content-Length in the reponse, Content-Length = %lu",p_header->u.m_content_length);
                buffering_fsm_data.u.response_received.content_length = p_header->u.m_content_length;
                p_abrdownloader->m_is_chunked_encoding = false; 
            }
        }
        p_abrdownloader->m_network_headers.Print();
            
        p_abrdownloader->BufferingFsm(E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED,
                                      &buffering_fsm_data);
        break;
    case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
        XDEBUG_TRACE2_1("got recv done cb, size of %d",p_info->actual_size);
        
        buffering_fsm_data.ms_status = p_info->ms_status;
        
        buffering_fsm_data.u.num_downloded_bytes = p_info->actual_size;
        buffering_fsm_data.is_eof = p_info->is_eof;
        p_abrdownloader->BufferingFsm(E_BUFFER_FSM_EVENT_READ_DONE,
                                      &buffering_fsm_data);
        break;
    case NET_LAYER::E_NET_NFY_TYPE_ERROR:
        XDEBUG_WARN1_1("got error cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
        break;

    case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
        XDEBUG_TRACE2_0("got cancel done CB returning cancel status to ABR lib");
        buffering_fsm_data.ms_status = p_info->ms_status;

        p_abrdownloader->BufferingFsm(E_BUFFER_FSM_EVENT_CANCEL_CHUNK_DONE,
                                      &buffering_fsm_data);

        break;
    case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
        XDEBUG_TRACE2_0("got close done cb");

        buffering_fsm_data.ms_status = p_info->ms_status;

        p_abrdownloader->BufferingFsm(E_BUFFER_FSM_EVENT_CLOSE_DONE,
                                      &buffering_fsm_data);
        break;
    case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
    case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
    case NET_LAYER::E_NET_NFY_TYPE_INVALID:
    case NET_LAYER::E_NET_NFY_TYPE_LAST:
        XDEBUG_WARN1_0("illeagl notification from net reader");
        break;
    }
    return;
} 

XBOOL ABR_DOWNLOADER::IsLocalPlayback(char *p_url)
{
    XBOOL is_local_playback = XFALSE;
    char *p_substring         = NULL;
#ifdef MS_ENABLE_LOCAL_NET_LAYER
    p_substring = strstr(p_url, "127.0.0.1");

    if(p_substring != NULL)
    {
        is_local_playback = XTRUE;
    }
#endif
    return is_local_playback;
}
/*---------------------------------------------------------------------------*/

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *ABR_DOWNLOADER::BufferStateToString(
    _in_ BUFFER_FSM_STATE buffer_fsm_state)
/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BufferStateToString");

    switch (buffer_fsm_state)
    {
	case E_BUFFER_FSM_STATE_INVALID:
	    return "E_BUFFER_FSM_STATE_INVALID";
	case E_BUFFER_FSM_STATE_WAIT_READ:
	    return "E_BUFFER_FSM_STATE_WAIT_READ";
	case E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE:
	    return "E_BUFFER_FSM_STATE_WAIT_CHUNK_SIZE";
	case E_BUFFER_FSM_STATE_WAIT_READ_DONE:
	    return "E_BUFFER_FSM_STATE_WAIT_READ_DONE";
	case E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD:
	    return "E_BUFFER_FSM_STATE_CANCELING_CHUNK_DOWNLOAD";
	case E_BUFFER_FSM_STATE_WAITING_FOR_SPACE:
	    return "E_BUFFER_FSM_STATE_WAITING_FOR_SPACE";
	case E_BUFFER_FSM_STATE_LAST:
	    return "E_BUFFER_FSM_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid Buffer fsm state ");
    return "Illegal FSM_STATE";
}
/*---------------------------------------------------------------------------*/

const char *ABR_DOWNLOADER::BufferFsmEventToString(
    _in_ BUFFER_FSM_EVENT buffer_fsm_event)

/*!<
  \Description: translate event enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BufferFsmEventToString");

    switch (buffer_fsm_event)
    {
	case E_BUFFER_FSM_EVENT_INVALID:
	    return "E_BUFFER_FSM_EVENT_INVALID";
	case E_BUFFER_FSM_EVENT_ISSUE_READ_REQUEST:
	    return "E_BUFFER_FSM_EVENT_ISSUE_READ_REQUEST";
	case E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE:
	    return "E_BUFFER_FSM_EVENT_HTTP_SET_OPT_DONE";
	case E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT:
	    return "E_BUFFER_FSM_EVENT_HTTP_HEADER_SENT";
	case E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED:
	    return "E_BUFFER_FSM_EVENT_HTTP_HEADERS_RECIEVED";
	case E_BUFFER_FSM_EVENT_READ_DONE:
	    return "E_BUFFER_FSM_EVENT_READ_DONE";
	case E_BUFFER_FSM_EVENT_OPEN_DONE:
	    return "E_BUFFER_FSM_EVENT_OPEN_DONE";
	case E_BUFFER_FSM_EVENT_CLOSE_DONE:
	    return "E_BUFFER_FSM_EVENT_CLOSE_DONE";
	case E_BUFFER_FSM_EVENT_FREE_OBJECT_DATA:
	    return "E_BUFFER_FSM_EVENT_FREE_OBJECT_DATA";
	case E_BUFFER_FSM_EVENT_CANCEL_CHUNK:
	    return "E_BUFFER_FSM_EVENT_CANCEL_CHUNK";
	case  E_BUFFER_FSM_EVENT_UPDATE_DATA:
	    return "E_BUFFER_FSM_EVENT_UPDATE_DATA";
	case E_BUFFER_FSM_EVENT_CANCEL_CHUNK_DONE:
	    return "E_BUFFER_FSM_EVENT_CANCEL_CHUNK_DONE";
	case E_BUFFER_FSM_EVENT_LAST:
	    return "E_BUFFER_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid Buffering fsm event ");
    return "Illegal FSM_EVENT";
}
/*---------------------------------------------------------------------------*/
const char *ABR_DOWNLOADER::GetSessionTypeString(
    _in_     ABR_DOWNLOAD_SESSION_TYPE    session_type)
/*!<
  \Description: translate session type enum value to its name string
  \Parameters:
  \- fsm_event
  \Temporal Properties: Synchronous, short
  \Returns: string pointer
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetSessionTypeString");

    switch (session_type)
    {
	case VIDEO_SESSION:
	    return "video";
	case AUDIO_SESSION:
	    return "audio";
	case SUBTITLES_SESSION:
	    return "subtitle";
	case VIDEO_KEY_SESSION:
		return "video key";
	case AUDIO_KEY_SESSION:
		return "audio key";
    }
    MS_ASSERT_ZERO("Invalid download session");
    return "invalid";
}
#endif
