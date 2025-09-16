/*
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Audio Elementary Stream Processer
  ===========================================================================

\*****************************************************************************/

#ifndef AUDIO_ESP_H
#define AUDIO_ESP_H

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "ms_utils.hpp"
#include "trace_association.hpp"
#include "item.hpp"
#include "threadsafe_buffer_mgr.hpp"

#include "swesp.hpp"
#include "demuxed_pes_src_if.hpp"

#ifdef __cplusplus
extern "C" {
#endif
#include "xdebug.h" /* Needed for XDEBUG_CONFIG_COMPILE_LEVEL, can cause segmentation fault without it because size of class can change depending on header include */
#include "ms_types.h"
#include "thread_pool.h"
#include "cdi_server.h"
#include "ms_xdebug.h"
#include "bytes_to_start_code.h"
#include "device_resolver.h"
#include <fcntl.h>
#ifdef __cplusplus
}
#endif


/*****************************************************************************\
 \Definitions
\*****************************************************************************/

#ifdef __cplusplus

namespace MSCPP
{
    /* audio user buffer size which is used to read the data from ES filter, parse the PES data with in user buffer if required and write it to decoder. */
    #define ESP_MANAGER_AUDIO_BUFFER_SIZE   (512 * 1024) /* 512 KB */

    /* States of the AUDIO ESP */
    typedef enum _AUDIO_ESP_STATE
    {
        AUDIO_ESP_STATE_INVALID,
        AUDIO_ESP_STATE_INIT,
        AUDIO_ESP_STATE_USER_BUFFER_CONFIGURED,

        /* SOURCE must be selected in all the below states */

        /* Data is copied from source to decoder without any parsing. Equivalent
         * to PROCESSING_NO_CONDITION_SET CDI esprocessor state */
        AUDIO_ESP_STATE_PROCESSING_PASSTHROUGH,

        /* Data is being parsed to detect the PROCESS_UNTIL condition. Any data
         * before the condition is satisfied will be written to decoder */
        AUDIO_ESP_STATE_PROCESSING_PROCESS_UNTIL_SET,

        /* All data received from source is being discarded unconditionally */
        AUDIO_ESP_STATE_DISCARDING_NO_CONDITION_SET,

        /* Data is being parsed to detect the PROCESS_FROM condition. Any data
         * before the condition is satisfied will be discarded */
        AUDIO_ESP_STATE_DISCARDING_PROCESS_FROM_SET,

        AUDIO_ESP_STATE_LAST,
    } AUDIO_ESP_STATE;

    /* AUDIO ESP request type to Audio ESP thread */
    typedef enum _AUDIO_ESP_REQ_TYPE
    {
        AUDIO_ESP_REQ_INVALID,
        AUDIO_ESP_REQ_PROCESS_DATA_FROM_SOURCE,
        AUDIO_ESP_REQ_SET_PROCESS_UNTIL,
        AUDIO_ESP_REQ_SET_PROCESS_FROM,
        AUDIO_ESP_REQ_SELECT_SOURCE,
        AUDIO_ESP_REQ_RESET,
        AUDIO_ESP_REQ_HANDLE_SRC_REACHED_EOF, /* Edge Of File */
        AUDIO_ESP_REQ_INJECTION_START,
        AUDIO_ESP_REQ_INJECTION_STOP,
        AUDIO_ESP_REQ_FREE,
        AUDIO_ESP_REQ_LAST,
    } AUDIO_ESP_REQ_TYPE;

typedef enum _AUDIO_ESP_OP_TYPE
{
    AUDIO_ESP_OP_TYPE_INVALID = 0,
    AUDIO_ESP_OP_TYPE_ESFILTER_GET_BUFFER_STATE,                       /*!< @brief esfilter query for buffer state    */
    AUDIO_ESP_OP_TYPE_ESFILTER_READ,                                   /*!< @brief esfilter is in read operation        */
    AUDIO_ESP_OP_TYPE_DECODE_WRITE,                                    /*!< @brief decoder write operation             */
    AUDIO_ESP_OP_TYPE_PTS_SEARCH,                                      /*!< @brief In process of PTS search             */
    AUDIO_ESP_OP_TYPE_QUERY_RATE_BUFFER,                               /*!< @brief Query rate buffer                         */
    AUDIO_ESP_OP_TYPE_LAST
} AUDIO_ESP_OP_TYPE;

    /* CB prototype to be used for client call */
    typedef void (*SWESP_REQUEST_DONE_CB)(void *p_user_data,
                                          MS_STATUS  result);

    typedef struct _SWESP_AUDIO_REQUEST_DONE_INFO
    {
        SWESP_REQUEST_DONE_CB     callback_fn;
        void                      *p_user_data;
    } SWESP_AUDIO_REQUEST_DONE_INFO;

    class AUDIO_ESP : public TRACE_ASSOCIATION
    {
        public:
            AUDIO_ESP(_in_ XCONNECTION xcon_handle);

            virtual ~AUDIO_ESP();

            /*===========================================================================*/
            virtual MS_STATUS RegisterListener(SWESP_NOTIFY_FUNC p_clbk_func,
                                               void* p_user_data);
            /*!<
              \Description: Register callback listener for notifications
              \Parameters:
              \  p_clbk_func, the callback function pointer
              \  p_user_data, user_data to be passed back in callback
              \Returns: MS_STATUS_OK on success, MS_STATUS_ERROR on failure
              \*===========================================================================*/

            MS_STATUS Prepare(_in_ ITEM *p_item);

            MS_STATUS Run(void);

            MS_STATUS Stop(_in_ ITEM *p_item, SWESP_REQUEST_DONE_CB clbk_func);

            void Free(void);

            virtual void SetBufferInfo(char *p_buffer, XULONG buffer_size);

            void ResolveDecoder(void *p_user_data, SWESP_REQUEST_DONE_CB cb_func);

            MS_STATUS SetProcessUntil(_in_ MS_SWESP_TRIGGER_TYPE trigger_type,
                                  _in_ uint64_t trigger_pts);

            MS_STATUS SetProcessFrom(_in_ MS_SWESP_TRIGGER_TYPE trigger_type,
                                 _in_ uint64_t trigger_pts);

            MS_STATUS SelectSource(_in_ SWESP_SOURCE_TYPE selected_source,
                               _in_ DEMUXED_PES_SRC_IF *p_demuxed_pes_src);

            void EspReset();

            static MS_STATUS DeclareMemory(int num_instances);

            void StopDecoderAndFlushBuffer();

            void StartDecoder();


        private:
            static void ResolveDecoderCallback(
                                               void                  *p_user_data,
                                               XCONNECTION            xconn,
                                               RESOLVE_DEVICE_RESULT *p_results,
                                               int                    num_results);

            static void GetFDFromDeviceNameCallback(CDISERVER_NFY_DATA *p_data);


        protected:

            /* Request to send to thread */
            typedef struct _AUDIO_ESP_REQUEST
            {
                AUDIO_ESP_REQ_TYPE      req_type;

                MS_SWESP_TRIGGER_TYPE   trigger_type; /* For Process Until/From */
                uint64_t                trigger_pts;  /* For Process Until/From */

                SWESP_SOURCE_TYPE       selected_source;   /* For SelectSource */
                DEMUXED_PES_SRC_IF     *p_demuxed_pes_src; /* For SelectSource */
            } AUDIO_ESP_REQUEST;

            /* Calls the operation on thread */
            static void AudioEspThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data);

            void SendRequest(AUDIO_ESP_REQUEST *p_req);

            /* MAIN RequestHandler loop function which runs in AUDIO_ESP_THREAD */
            void AudioEspRequestHandlerThreadLoop();

            void SendNotificationFromEventMgrThread(SWESP_NOTIFY_INFO *p_response);

            static void EventMgrCallback(EVENTMGR_NFY_DATA nfy_data);

            void HandleRequest(AUDIO_ESP_REQUEST *p_req);

            void HandleRequestProcessDataFromSource();

            void HandleRequestSetProcessUntil(_in_ MS_SWESP_TRIGGER_TYPE trigger_type,
                                          _in_ uint64_t trigger_pts);

            void HandleRequestSetProcessFrom(_in_ MS_SWESP_TRIGGER_TYPE trigger_type,
                                         _in_ uint64_t trigger_pts);

            void HandleRequestSelectSource(_in_ SWESP_SOURCE_TYPE new_source_type,
                                       _in_ DEMUXED_PES_SRC_IF *p_demuxed_pes_src);

            void HandleRequestEspReset();

            void HandleRequestSrcReachedEofEvent();

            void SetState(_in_ AUDIO_ESP_STATE new_state);

            static void DemuxedPesSrcNotifyCb(DEMUXER_EVENT_TYPE event_type,
                                          void *p_user_data);

            void CheckIfProcessUntilEofSatisfied();

            static const char* StateToString(_in_ AUDIO_ESP_STATE state);

            static const char* RequestTypeToString(AUDIO_ESP_REQ_TYPE req_type);

            static const char* NotifyTypeToString(SWESP_NOTIFY_TYPE ntfy_type);

            static const char* GetOperationToString(AUDIO_ESP_OP_TYPE operation_type);

            MS_STATUS GetElementaryFilterBufferState(int es_filter_fd, XULONG *p_available_bytes);

            XLONG ElementaryFilterRead(int es_filter_fd, void *buf, XULONG nbyte);

            MS_STATUS HandleReadFromESFilter(void);

            MS_STATUS HandleWriteToDecoder(XULONG bytes_to_write);

            /*============================================================================*/
            MS_STATUS DoSearchTriggerPtsInPesBuffer(THREADSAFE_BUFFER_MGR *p_buffer,
                                                    XULONG *p_parse_offset,
                                                    uint64_t pts_to_search,
                                                    XBOOL *p_search_pts_found);
            /*!<
              \Description: Searches for the given PTS in the given PES data buffer from
                            given parse_offset.
                            If a PES header with PTS equal to or greater than given PTS
                            is found, parsing is stopped and parse_offset is updated to
                            the start of PES packet.
                            If there is no PES with PTS equal to or greater than given
                            PTS, then parse_offset is updated to the point in the buffer
                            upto which searching is done and confirmed to not have the
                            given PTS.
              \Parameters:
              \  p_buffer, circular PES buffer in which to do the search.
              \  p_parse_offset, As IN param, this specifies the offset from which to
                                 do the parsing.
                                 As OUT param, this specified the offset upto which
                                 parsing has been done.
              \  pts_to_search, PTS to search in the given buffer.
              \  p_search_pts_found, OUT param specifying whether pts_to_search is found.
              \  p_user_data, user_data to be passed back in callback
              \Returns: MS_STATUS_ERROR on any unexpected parsing failure else MS_SATUS_OK
              \*==========================================================================*/

            XBOOL CheckIfPesStart(unsigned char *p_data);

            XBOOL FindNextPesStartCodeInBuffer(THREADSAFE_BUFFER_MGR *p_buffer,
                                               XULONG *p_parse_offset);

            MS_STATUS InitialiseStartCodeBuffers(THREADSAFE_BUFFER_MGR *p_buffer_mgr,
                                                 XULONG      size,
                                                 XULONG      offset,
                                                 BYTES_TO_START_CODE_BUFFER *p_buffer,
                                                 BYTES_TO_START_CODE_BUFFER *p_buffer_aux);

            /* Get linear buffer with minimum size needed for PES header parsing */
            MS_STATUS GetLinearBufferForParsing(THREADSAFE_BUFFER_MGR *p_buffer,
                                                XULONG buffer_offset, XULONG buffer_size,
                                                unsigned char **p_linear_buffer);

            void ParsePTS(unsigned char *p_data, XULONG length, uint64_t *p_pts);

            XBOOL IsPtsGreaterOrEqual(uint64_t pts_target, uint64_t pts_origin);


            SWESP_NOTIFY_FUNC   m_p_nfy_func;          /* Client callback function                */
            void               *m_p_user_data;         /* Client user data to pass back to client */

            int                 m_control_pipe_read_fd;  /* Control pipe - read file descriptor */
            int                 m_control_pipe_write_fd; /* Control pipe - write file descriptor */
            int                 m_poll_timeout;

            int                 m_es_filter_fd;
            int                 m_decoder_handle; /* CDI_PROXY handle to AUDIO decoder */

            AUDIO_ESP_STATE     m_state;


            THREADSAFE_BUFFER_MGR m_user_buffer;         /* Buffer manager of allocated buffer */
            XULONG                m_parse_offset;

            XBOOL               m_found_pes_sync;      /* To maintain PES sync found status */

            /* If XTRUE, then m_parse_offset is in the middle of a PES packet whose
               header is received and parse but is not yet fully received */
            XBOOL               m_curr_pes_hdr_parsed;

            /* Valid only when m_curr_pes_hdr_parsed is XTRUE. Contains the bytes from
               current m_parse_offset to reach start of next PES which is also
               end of current PES */
            uint32_t            m_bytes_to_next_pes;


            XCONNECTION         m_main_xcon;

            SWESP_SOURCE_TYPE   m_selected_source;
            DEMUXED_PES_SRC_IF *m_p_demuxed_pes_src;
            XBOOL               m_src_reached_eof; /* has source notified EOF */

            MS_SWESP_TRIGGER_TYPE  m_trigger_type;
            uint64_t               m_trigger_pts; /* If TRIGGER_TYPE is PTS */

            ITEM                  *m_p_item;
            char                   m_decoder_dev_name[NDS_MAX_DEV_LENGTH]; /* String containing path to the device */

            SWESP_AUDIO_REQUEST_DONE_INFO m_request_done_info;

            XULONG                 m_decoder_error_counter; /* number of decoder error(rate buffer full) occured continuously */
            XULONG                 m_user_buffer_full_counter; /* number of time user buffer is getting full continuously */
            XBOOL                  m_decoder_recovery_inprogress; /* flag for audio esp doing decoder recovery */
            int                    m_watchdog_handle;

            XBOOL                  m_is_esp_enabled; /* flag to track MW enabled audio component or not */

            /* Performance profiling related properties and methods */
#ifdef MS_ENABLE_SWESP_PERFORMANCE_PROFILING
            uint32_t        m_total_poll_time;         /* total time spend in poll() system call in the profiling period */
            uint32_t        m_total_data_process_time;
            uint32_t        m_total_esfilter_read_time;
            uint32_t        m_total_pes_parsing_time;
            uint32_t        m_total_decoder_write_time;
            uint16_t        m_num_decoder_writes;
            uint32_t        m_max_decoder_write_time;
            XULONG          m_bytes_read_from_esfilter;
            XULONG          m_bytes_written_to_decoder;
            uint32_t        m_profiling_start_time; /* Time when current profiling cycle started */
            uint32_t        m_total_startcode_parsing_time;     /*  to track the start code parsing time */
#endif

            void DumpAndResetProfilingStats(); /* helper function to dump and reset profiling stats at interesting points */

            /* PES dumping code only enabled in debug builds */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
            uint16_t m_dump_file_counter;
            void OpenNewPesDumpFile();
#endif
    };
};

#endif  /* __cplusplus */
#endif  /* AUDIO_ESP_H */

