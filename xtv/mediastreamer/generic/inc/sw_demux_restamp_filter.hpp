/*
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: See CPP file for details.
  ===========================================================================

\*****************************************************************************/

#ifndef SW_DEMUX_RESTAMP_FILTER_HPP
#define SW_DEMUX_RESTAMP_FILTER_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "shared_filter.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "ms_utils.hpp"
#include "item.hpp"
#include "buffer_mgr.hpp"

#include "demuxed_pes_src_if.hpp"

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define SWDEMUX_ENABLE_PERFORMANCE_PROFILING


#ifdef __cplusplus
namespace MSCPP
{

    /* SW_DEMUX_RESTAMP_FILTER filter object */
    class SW_DEMUX_RESTAMP_FILTER : public SHARED_FILTER, public MS_DEST_PUSH, public DEMUXED_PES_SRC_IF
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

        /*<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from SHARED_FILTER >>>>>>>>>>>>>>>>>>*/
        virtual void DoHandleJob(uint32_t job_id,
                                 JOB_OPERATION operation,
                                 void *p_user_data);

        virtual void DoHandleAPICall(uint32_t API_call_id,
                                     SHARED_FILTER_API_OPERATION operation,
                                     void *API_params);

        virtual void DoNotHandleAPICall(uint32_t API_call_id,
                                        SHARED_FILTER_API_OPERATION operation,
                                        void* API_params);

        /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        virtual const char* MS_APIIDToString(uint32_t API_call_id);
#endif

        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
        virtual void AttachSource(
            _in_ ITEM         *p_item,
            _in_ MS_SRC_PUSH  *p_src);
        virtual void DetachSource(
            _in_ ITEM         *p_item);
        virtual MS_FILTER *DestPushCast2Filter();
        virtual void Command(
            _in_ MS_SRC_PUSH  *p_caller,
            _in_ const DEST_CMD     *p_command);
        virtual void QueryProp(
            _in_ MS_SRC_PUSH       *p_caller,
            _in_ DEST_QUERY        *p_query);
        virtual void ReadNeeded(
            _in_ MS_SRC_PUSH                *p_caller,
            _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
        virtual void EmptyBuffers(
            _in_ MS_SRC_PUSH   *p_caller);
        virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);

        /*<<<<<<<<<<<<<<<< DEMUXED_PES_SRC_IF >>>>>>>>>>>>>>>>>>>>*/
        virtual void SetPtsDtsRestampOffset(_in_ uint64_t restamp_offset_pts_units);
        virtual MS_STATUS AttachPesDest(MS_COMPONENT_TYPE component_type,
                                       THREADSAFE_BUFFER_MGR *p_buff_mgr,
                                       DEMUXER_EVENT_NFY_FUNC p_notify_func,
                                       void *p_user_data);

        /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
        static MS_STATUS Init(void);
        static void Term(void);
        static MS_STATUS DeclareMemory(int num_instances);
        SW_DEMUX_RESTAMP_FILTER(_in_ ITEM *p_item);
        ~SW_DEMUX_RESTAMP_FILTER();

        void SwitchChain(_in_ ITEM        *p_item,
                         _in_ MS_SRC_PUSH *p_src_push);


    protected:

        /* States of FSM which controls data flow from sources to destination filter */
        enum DEMUXER_FSM_STATE
        {
            E_DEMUXER_FSM_STATE_WAIT_FOR_RN, /* Waiting for ReadNeeded */
            E_DEMUXER_FSM_STATE_PROCESSING_CHUNK,
            E_DEMUXER_FSM_STATE_LAST
        };

        /* pointer to the item and the adjacent filters */
        ITEM               *m_p_item;
        MS_SRC_PUSH        *m_p_attached_src;

        /* fsm state */
        DEMUXER_FSM_STATE   m_demuxer_fsm_state;

        typedef struct _SW_DEMUX_THREAD_REQUEST
        {
            XI64         first_packet_number;

            char        *p_addr;
            XULONG       num_bytes;
            char        *p_addr_aux;
            XULONG       num_bytes_aux;

            XBOOL        is_edge_of_file;
        }SW_DEMUX_THREAD_REQUEST;

        typedef struct _SW_DEMUX_THREAD_RESPONSE
        {
            XULONG bytes_parsed;
        }SW_DEMUX_THREAD_RESPONSE;


    private:
        struct PES_DESTINATION
        {
            uint16_t                selected_tpid;
            THREADSAFE_BUFFER_MGR   *p_buff_mgr;
            DEMUXER_EVENT_NFY_FUNC  p_notify_func;
            void                   *p_user_data;

            XULONG                  bytes_written;
        };

        PES_DESTINATION     m_video_pes_dest;
        PES_DESTINATION     m_audio_pes_dest;

        XBOOL               m_eof_notified_to_destinations;

        /* Tracks number of DATA_WRITTEN_TO_BUFFER notifications send to destination.
         * Used to limit notifications after sending some initially. */
        XULONG              m_num_data_written_notified;

        XBOOL               m_cancel_requested;

        /* (target_start_pts [MAIN out_pts] - actual_asset_start_pts) in PTS
           units (33 bits unsigned) is the restamp offset. Note that this is
           always a positive value. If the updated PTS range we need is less
           than actual, this offset will be a large value which results in 33bit
           wrap to reach needed PTS range. (eg). If SUB has 60-90 as actual
           range and we want to restamp it to 30-60 target MAIN range, then
           restamp offset will be (unsigned 33bit)(30u - 60u) which is 8589934562 */
        uint64_t            m_restamp_offset_pts_units;

#ifdef SWDEMUX_ENABLE_PERFORMANCE_PROFILING
        uint32_t            m_total_demuxing_realtime; /* Total realtime spend in DEMUXING including wait for freespace */
        uint32_t            m_sleeptime_in_demuxing_time; /* Total sleep time in m_total_demuxing_realtime waiting for freespace */
#endif

        char               *m_p_input_buffer;

        DEST_PUSH_READ_NEEDED_INFO m_pending_read_needed;

        /* Config values for ESFILTER buffer sizes */
        static XLONG        LocalDemuxInputBufferSize188;
        static XULONG       SwDemuxInputBufferSize188;
        static XULONG       MaxActiveSubstitutions;
        static XULONG       UserSpaceBufferAlignment;
        static XULONG       InputBufSizeWithExtraForAlignment;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        uint16_t            m_dump_file_counter;
#endif

        /* DemuxerFsm events */
        enum DEMUXER_FSM_EVENT_TYPE
        {
            E_DEMUXER_FSM_EVENT_TYPE_INVALID = 0,
            E_DEMUXER_FSM_EVENT_TYPE_READ_NEEDED,
            E_DEMUXER_FSM_EVENT_TYPE_CHUNK_PROCESSED,
            E_DEMUXER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED,
            E_DEMUXER_FSM_EVENT_TYPE_SRC_REACHED_EOF,
            E_DEMUXER_FSM_EVENT_TYPE_LAST
        };

        struct DEMUXER_FSM_EVENT
        {
            DEMUXER_FSM_EVENT_TYPE type;
            MS_STATUS              ms_status;
            union
            {
                const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info;
                XULONG                            bytes_processed;
            } data;
        };


        /* DemuxerFsm and its handler functions */
        void DemuxerFsm(_in_ DEMUXER_FSM_EVENT *p_event);

        void SetDemuxerFsmState(DEMUXER_FSM_STATE new_state);

        void DemuxerFsmHandleReadNeededEvent(
                _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

        void DemuxerFsmHandleChunkProcessedEvent(
                                             _in_ XULONG bytes_processed);

        void DemuxerFsmHandleSrcReachedEofEvent();

        void DemuxerFsmHandleCancelReadNeededEvent();


        /* Helper functions used by DemuxerFsm */
        void GetActualDataPointersFromHeader(
                        _in_ const DEST_CONTENT_HEADER  *p_header,
                        _out_ XULONG                    *p_num_bytes,
                        _out_ char                     **p_p_addr,
                        _out_ XULONG                    *p_num_bytes_aux,
                        _out_ char                     **p_p_addr_aux);

        void SendDemuxRequestToSwDemuxThread(
                        _in_ const DEST_CONTENT_HEADER *p_header);
        void SendSrcReachedEofToSwDemuxThread();
        static void SwDemuxThreadProcessChunk(THREAD_POOL_NFY_DATA nfy_data);
        void SwDemuxThreadProcessChunkHandler(
                        _in_ SW_DEMUX_THREAD_REQUEST *p_request);
        static void SwDemuxProcessChunkCompleted(EVENTMGR_NFY_DATA nfy_data);

        XULONG RestampAndDemuxTsChunk(_in_ char *p_addr,
                                      _in_ XULONG num_bytes);

        void NotifyBytesWrittenToAllDestinations();

        void CreateAndSendDataWasRead(_in_ MS_STATUS ms_status,
                                      _in_ XULONG bytes_read,
                                      _in_ XBOOL processing_done);

        void ParseAndUpdatePTSDTS(unsigned char *p_packet_data,
                              uint64_t offset_in_pts_units);

        void DumpTsPacketStart(unsigned char *p_addr);


        /* static functions */
        static MS_STATUS LoadConfiguration(void);

        /* Job handlers */
        static void HandlePrepareInputBufferJob(
                        uint32_t        job_id,
                        JOB_OPERATION   operation,
                        void           *p_user_data);

        static void HandleConfigureComponentsJob(
                        uint32_t        job_id,
                        JOB_OPERATION   operation,
                        void           *p_user_data);


        /* Printing functions */
        /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        void DumpToFile(_in_ const XI64   *p_pkt_num,
                        _in_ char   *p_addr,
                        _in_ XULONG  num_bytes,
                        _in_ char   *p_addr_aux,
                        _in_ XULONG  num_bytes_aux);
        static const char *DemuxerFsmEventToString(_in_ DEMUXER_FSM_EVENT_TYPE fsm_event_type);
        static const char *DemuxerFsmStateToString(_in_ DEMUXER_FSM_STATE fsm_state);
#endif
    };

};

#endif /* __cplusplus */

#endif /* SW_DEMUX_RESTAMP_FILTER_HPP */

