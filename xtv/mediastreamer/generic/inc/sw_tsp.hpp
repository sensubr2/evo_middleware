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

#ifndef SW_TSP_FILTER_HPP
#define SW_TSP_FILTER_HPP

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


#ifdef __cplusplus
namespace MSCPP
{
    /* SW_TSP_FILTER filter object */
    class SW_TSP_FILTER : public SHARED_FILTER, public MS_SRC_PUSH,public MS_DEST_PUSH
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
        virtual void Command(_in_ CMD          *p_cmd) ;

        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
        virtual void AttachDest(_in_ ITEM       *p_item,
                                _in_ MS_DEST_PUSH   *p_dest);
        virtual void DetachDest(_in_ ITEM        *p_item);
        virtual MS_FILTER *SrcPushCast2Filter();
        MS_SRC_PUSH *SrcPushCast2SrcPush();
        virtual void Command(_in_ MS_DEST_PUSH      *p_caller,
                             _in_ const SRC_CMD     *p_command);
        virtual void QueryProp(_in_ MS_DEST_PUSH            *p_caller,
                               _in_out_  SRC_PUSH_QUERY     *p_query);
        virtual void SetThreshold(_in_ MS_DEST_PUSH  *p_caller,
                                  _in_ XULONG        num_bytes);
        virtual void DataWasRead(
                                  _in_ MS_DEST_PUSH                       *p_caller,
                                  _in_ MS_STATUS                          ms_status,
                                  _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_info);

        virtual void EmptyBuffersDone(
                                  _in_ MS_DEST_PUSH         *p_caller,
                                  _in_ MS_STATUS             ms_status);
        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
        virtual void AttachSource(
                                  _in_ ITEM       *p_item,
                                  _in_ MS_SRC_PUSH    *p_src);
        virtual void DetachSource(
                                  _in_ ITEM       *p_item);
        virtual MS_FILTER  *DestPushCast2Filter();
        virtual void Command(
                                  _in_ MS_SRC_PUSH    *p_caller,
                                  _in_ const DEST_CMD     *p_command);
        virtual void QueryProp(
                                  _in_ MS_SRC_PUSH       *p_caller,
                                  _in_ DEST_QUERY        *p_query);
        virtual void ReadNeeded(
                                  _in_ MS_SRC_PUSH        *p_caller,
                                  _in_ const DEST_PUSH_READ_NEEDED_INFO       *p_info);
        virtual void EmptyBuffers(
                                  _in_ MS_SRC_PUSH        *p_caller);
        virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);

        /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        virtual const char* MS_APIIDToString(uint32_t API_call_id);
#endif
        virtual void DoHandleJob(
                                  uint32_t        job_id,
                                  JOB_OPERATION   operation,
                                  void           *p_user_data);
        virtual void DoHandleAPICall(uint32_t        API_call_id,
                                  SHARED_FILTER_API_OPERATION   operation,
                                  void           *API_params);
        virtual void DoNotHandleAPICall(uint32_t        API_call_id,
                                  SHARED_FILTER_API_OPERATION   operation,
                                  void           *API_params);
        /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
        static MS_STATUS Init(void);
        static void Term(void);
        static MS_STATUS DeclareMemory(int num_instances);
        SW_TSP_FILTER(_in_ ITEM *p_item);
        ~SW_TSP_FILTER();
    protected:

        /* States of FSM which controls data flow from sources to destination filter */
        enum SW_TSP_FSM_STATE
        {
            E_SW_TSP_FSM_STATE_WAIT_FOR_RN, /* Waiting for ReadNeeded */
            E_SW_TSP_FSM_STATE_PROCESSING_TS_PACKETS,
            E_SW_TSP_FSM_STATE_PASS_THROUGH,
            E_SW_TSP_FSM_STATE_LAST
        };

        /* pointer to the item and the adjacent filters */
        ITEM               *m_p_item;
        MS_SRC_PUSH        *m_p_attached_src;
        MS_DEST_PUSH       *m_p_attached_dest;

        /* fsm state */
        SW_TSP_FSM_STATE   m_sw_tsp_fsm_state;

        typedef struct _SW_TSP_THREAD_REQUEST
        {
        }SW_TSP_THREAD_REQUEST;

        typedef struct _SW_TSP_THREAD_RESPONSE
        {
            XULONG bytes_parsed;
        }SW_TSP_THREAD_RESPONSE;

    private:

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        uint16_t           m_dump_file_counter;
#endif

        /* DemuxerFsm events */
        enum SW_TSP_FSM_EVENT_TYPE
        {
            E_SW_TSP_FSM_EVENT_TYPE_INVALID = 0,
            E_SW_TSP_FSM_EVENT_TYPE_READ_NEEDED,
            E_SW_TSP_FSM_EVENT_TYPE_DATA_WAS_READ,
            E_SW_TSP_FSM_EVENT_TYPE_TS_PACKETS_PROCESSED,
            E_SW_TSP_FSM_EVENT_TYPE_CANCEL_READ_NEEDED,
            E_SW_TSP_FSM_EVENT_TYPE_SRC_REACHED_EOF,
            E_SW_TSP_FSM_EVENT_TYPE_LAST
        };

        struct SW_TSP_FSM_EVENT
        {
            SW_TSP_FSM_EVENT_TYPE type;
            MS_STATUS              ms_status;
            union
            {
                const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info;
                const SRC_PUSH_DATA_WAS_READ_INFO         *p_data_was_read_info;
            } data;
        };

        /* SWTSPFsm and its handler functions */
        void SWTSPFsm(_in_ SW_TSP_FSM_EVENT *p_event);

        void SWTSPFsmSetState(SW_TSP_FSM_STATE new_state);

        void SWTSPFsmHandleReadNeededEvent(
                _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

        void SWTSPFsmHandleSrcReachedEofEvent();

        void SWTSPFsmHandleCancelReadNeededEvent();

        void SWTSPFsmHandleDataWasReadEvent (const SRC_PUSH_DATA_WAS_READ_INFO   *p_info);

        /* static functions */
        static MS_STATUS LoadConfiguration(void);

        static void HandleSetDestRequirementInfoJob(
                                                   uint32_t        job_id,
                                                   JOB_OPERATION   operation,
                                                   void           *p_user_data);
        /* Job handlers */


        /* Printing functions */
        /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        void DumpToFile(_in_ const XI64   *p_pkt_num,
                        _in_ char   *p_addr,
                        _in_ XULONG  num_bytes,
                        _in_ char   *p_addr_aux,
                        _in_ XULONG  num_bytes_aux);
        static const char *SWTSPFsmEventToString(_in_ SW_TSP_FSM_EVENT_TYPE fsm_event_type);
        static const char *SWTSPFsmStateToString(_in_ SW_TSP_FSM_STATE fsm_state);
#endif
    };

};

#endif /* __cplusplus */

#endif /* SW_TSP_FILTER_HPP */

