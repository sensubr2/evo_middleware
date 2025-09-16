/*
   Copyright (c) Synamedia Limited 2018

   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with Synamedia Limited.
   Use of this material without an express licence from Synamedia Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup usb_cam usb_cam
 * @{
 */
/**
 *
 * @file   usb_cam.hpp
 * @author Ashok Jain
 * @date   Thu Feb 2023
 *
 * @brief  Implementation of usb cam filter
 */
/*****************************************************************************\
\Include files
\*****************************************************************************/
#ifndef _USB_CAM_FILTER_HPP_
#define _USB_CAM_FILTER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
    /* includes of c header files */ 
#include "ms.h"
#include "demuxchunkinput.h" /* needed for the DemuxChunkDescriptorEx struct  */
#include "dvbcicontroller.h"
#include "thread_pool.h"    
#include "cdi_server.h"    
#ifdef __cplusplus
}
#endif
/* includes of cpp header files */
#include "event_mgr.hpp"    
#include "item.hpp"

#include "filter.hpp"
#include "destpush.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MS_USB_CAM_MAX_CHUNKS_IN_CHUNKLIST (2) // number of chunks in chunk list (as per DVBCICONTROLLER_MAX_CHUNKS_IN_CHUNKLIST in dvbcicontroller.h)
#define MS_USB_CAM_CHUNKLIST_QUEUE_SIZE (50) //MS internal queue size to holds arrived chunk from demux output buffer or dvbci output
/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP 
{
    class USB_CAM_FILTER : public MS_FILTER, MS_DEST_PUSH
    {
        public:

        /*************        DEFINTIONS         *************/
        /************      VIRTUAL METHODS       *************/
        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
        virtual void AttachFilter(_in_ ITEM                 *p_item,
                                  _in_ ATTACH_FILTER_TYPE   type,
                                  _in_ void                 *p_other);

        virtual void DetachFilter(_in_ ITEM *p_item,
                                _in_ ATTACH_FILTER_TYPE type);

        virtual MS_FILTER *GetSource(_in_ ITEM *p_item);

        virtual MS_FILTER *GetDest(_in_ ITEM *p_item);
        /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
        virtual void AttachSource(_in_ ITEM *p_item,
                                _in_ MS_SRC_PUSH  *p_src);

        virtual void DetachSource(_in_ ITEM *p_item);

        virtual MS_FILTER *DestPushCast2Filter();

        virtual void Command(_in_ MS_SRC_PUSH  *p_caller,
                            _in_ const DEST_CMD *p_command);

        virtual void QueryProp(_in_ MS_SRC_PUSH *p_caller,
                            _in_ DEST_QUERY *p_query);

        virtual void ReadNeeded(_in_ MS_SRC_PUSH *p_caller,
                                _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

        virtual void EmptyBuffers(_in_ MS_SRC_PUSH *p_caller);

        virtual void CancelReadNeeded(_in_ MS_SRC_PUSH *p_caller);

        /*************         Class METHODS           *************/
        static MS_STATUS Init(void);
        static void Term(void);
        static MS_STATUS DeclareMemory(int num_instances);
        USB_CAM_FILTER(_in_ ITEM *p_item);
        /**
         * @brief class destructor
         *
         */
        virtual ~USB_CAM_FILTER();

        /************          MEMBERS           *************/

        protected:

        /*************        DEFINTIONS         *************/

        /************      VIRTUAL METHODS       *************/

        /*************         METHODS           *************/

        /************          MEMBERS           *************/

        private:
        /*************        DEFINTIONS         *************/
        /*
          a struct that holds info about structs that need to be pushed to the dvbci input,
          @note ms_chunklist_id is the one ms maintain for dvbci input and
          DVBCI provides its own chunklist Id to release the chunklist after processing.
        */
        struct DVBCI_INPUT_CHUNKLIST_INFO
        {
            bool                  was_already_pushed; /*used only for debug for now  */
            uint32_t              ms_chunklist_id;
            uint32_t              num_chunks;
            uint32_t              bytes_in_chunklist;
            DVBCIChunkDescriptor  chunks[MS_USB_CAM_MAX_CHUNKS_IN_CHUNKLIST];
        };

        /*
          a struct that holds info about structs that need to be pushed to the chunkinput
          @note dvbci chunklist id is the one we get from the dvbci ctr output, use it same to add dmx chunkinput and
          release the dvbci output chunklist on completion of chunklist.
        */
        struct DVBCI_OUTPUT_CHUNK_LIST_INFO
        {
            bool                  was_already_pushed; /*used only for debug for now  */
            uint32_t              dvbci_chunklist_id;
            uint32_t              num_chunks;
            DVBCIChunkDescriptor  chunks[MS_USB_CAM_MAX_CHUNKS_IN_CHUNKLIST];
        };

        /*
          holds information about chunk complete event
        */
        struct DEMUX_CHUNK_INPUT_CHUNK_COMPLETED_INFO
        {
            uint32_t last_completed_chunk_id;
        };

        struct DVBCI_INPUT_CHUNK_PROCESSED_INFO
        {
            uint32_t  no_of_bytes_processed;
        };

        typedef union _FSM_DATA
        {
            MS_STATUS ms_status;
            union
            {
                const DEST_PUSH_READ_NEEDED_INFO        *p_read_needed_info;
                DVBCI_INPUT_CHUNK_PROCESSED_INFO        *p_dvbci_input_chunk_processed_info;
                DVBCI_OUTPUT_CHUNK_LIST_INFO            *p_dvbci_output_chunk_list_info;
                DEMUX_CHUNK_INPUT_CHUNK_COMPLETED_INFO  *p_dmx_ci_chunk_completed_info;
            } u;
        } FSM_DATA;

        /*
          states of the USB_CAM filter fsm
        */
        enum USB_CAM_FSM_STATE_TYPE
        {
            E_FSM_STATE_USB_CAM_TYPE_INVALID,
            E_FSM_STATE_USB_CAM_TYPE_STARTED,
            E_FSM_STATE_USB_CAM_TYPE_DATA_IN_PROCESS,
            E_FSM_STATE_USB_CAM_TYPE_STOPPED,
            E_FSM_STATE_USB_CAM_TYPE_ERROR,
            E_FSM_STATE_USB_CAM_TYPE_LAST
        };

        /*
          event for the USB_CAM fsm
        */
        enum USB_CAM_FSM_EVENT_TYPE
        {
            E_FSM_EVENT_TYPE_INVALID,
            E_FSM_EVENT_SET_START_STATE,
            E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK, // data received from remux
            E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED,
            E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY,
            E_FSM_EVENT_DEMUX_CHUNK_INPUT_CHUNK_COMPLETE,
            E_FSM_EVENT_DVBCI_INPUT_ABORT, // abort DVBCI controller input read
            E_FSM_EVENT_DVBCI_FATAL_ERROR,
            E_FSM_EVENT_TYPE_LAST
        };

        /************      VIRTUAL METHODS       *************/

        /*************         METHODS           *************/
        void    SetFsmState(_in_ USB_CAM_FSM_STATE_TYPE    new_state);

        void    Fsm(_in_ USB_CAM_FSM_EVENT_TYPE  event, _in_ FSM_DATA  *p_data);

        void    HandleUSBCAMEventFatalError(MS_STATUS status);

        void    ProcessDemuxOutputNextChunk(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

        void    HandleWriteToDVBCIInPut();

        void    ProcessDVBCIInputChunkComplete(uint32_t no_of_bytes_processed);

        void    ProcessDVBCIOuputChunkListReady( DVBCI_OUTPUT_CHUNK_LIST_INFO *chunklist);

        void    PushChunkListsToChunkInputIfPossible();

        bool    CanPushDataToDVBCIInput();

        bool    CanPushDataToDemuxChunkInput();

        void    HandleReleaseOfDVBCIOutputChunk(uint32_t last_completed_chunk_id);

        void    RemoveChunklistFromIPQueue(_in_ DVBCI_INPUT_CHUNKLIST_INFO* p_chunklist_entry, _out_ uint32_t* p_chunklist_id);

        void    RemoveChunklistFromOPQueue(_in_ DVBCI_OUTPUT_CHUNK_LIST_INFO* p_chunklist_entry, _out_ uint32_t* p_chunklist_id);

        static void thread_pool_ctx_NotitifyTransferComplete(THREAD_POOL_NFY_DATA data);

        static void event_mgr_ctx_NotifyTransferCompleteOnAllChunklistsCallback(EVENTMGR_NFY_DATA nfy_data);

        /*job handlers  */
        static void HandlePrepareChunkInputForInjectionJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleRegisterForChunkInputEventsJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleOpenAndConfigureChunkInputJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleResolveDevicesJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleFlushChunkInputQueueJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleNotifyTransferCompleteOnAllChunklists(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleOpenDVBCIControllerJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleSetDVBCIRequirementInfoJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void            *p_user_data);

        static void HandleConfigureDVBCIControllerJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleRegisterForDVBCIControllerEventsJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        static void HandleRegisterDVBCIControllerInputProcessStartJob(
            uint32_t        job_id,
            JOB_OPERATION   operation,
            void           *p_user_data);

        /* callback functions  */
        static void DemuxEventHandler (EVENTMGR_NFY_DATA data);

        static void CDIServerCallback(CDISERVER_NFY_DATA *p_data);

        static void DVBCIControllerEventHandler(EVENTMGR_NFY_DATA data);

        static void GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data);

        static void MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);

        static void UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);

        static void PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data);

        static void TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data);

        static void AddingChunkListCompleteCallback(CDISERVER_NFY_DATA *p_data);

        static void EmptyChunkInputQueueCallback(CDISERVER_NFY_DATA *p_data);

        static void OpenDVBCIControllerCallback(CDISERVER_NFY_DATA *p_data);

        static void TerminateDVBCIControllerCallback(CDISERVER_NFY_DATA *p_data);

        static void ConfigureDVBCIControllerCallback(CDISERVER_NFY_DATA *p_data);

        static void ResolveDevicesCallback(void   *p_user_data,
                              XCONNECTION            xconn,
                              RESOLVE_DEVICE_RESULT *p_results,
                              int                    num_results);

        void FsmStartedState(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA  *p_data);

        void FsmDataInProcess(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA  *p_data);

        void FsmStoppedState(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA  *p_data);

        void FsmErrorState(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA  *p_data);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        /*ToString functions */
        const char *USBCAMEventToString(USB_CAM_FSM_EVENT_TYPE event);

        const char *USBCAMStateToString(USB_CAM_FSM_STATE_TYPE state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
        /************          MEMBERS           *************/
        /* usb_cam fsm state */
        USB_CAM_FSM_STATE_TYPE      m_fsm_state;
        MS_SRC_PUSH            *m_p_attached_src;
        /* the item of this xcon  */
        ITEM    *m_p_item;
        /* the chunklist Q - holds chunks from demux output "incoming"  */
        DVBCI_INPUT_CHUNKLIST_INFO m_input_chunklist_q[MS_USB_CAM_CHUNKLIST_QUEUE_SIZE];
        /* index of the first element in the Q  */
        int m_first_in_ip_q;
        /* index of the first elemnt in the Q we did not push yet  */
        int m_first_not_pushed_in_ip_q;
        /* index of the next free slot in the Q */
        int m_first_free_slot_in_ip_q;
        /* next ms chunklist id we will give to dvbci input */
        uint32_t m_next_ms_chunklist_id;
        /* next dvbci chunklist id we will give to dmx chunk input */
        uint32_t m_next_dvbci_chunklist_id;

        /* the chunklist Q - holds chunks from dvbci output "outgoing"  */
        DVBCI_OUTPUT_CHUNK_LIST_INFO m_output_chunklist_q[MS_USB_CAM_CHUNKLIST_QUEUE_SIZE];
        /* index of the first element in the Q  */
        int m_first_in_op_q;
        /* index of the first element in the Q we did not push yet  */
        int m_first_not_pushed_in_op_q;
        /* index of the next free slot in the Q */
        int m_first_free_slot_in_op_q;
        /* the last completed chunk id we got from the cdi server  */
        uint32_t m_last_completed_chunk_id;

        /* dev path  */
        char m_demux_chunk_input_dev_name[NDS_MAX_DEV_LENGTH];
        char m_dvbci_controller_dev_name[NDS_MAX_DEV_LENGTH];

        /* dev fd  */
        int m_chunk_input_fd;
        int m_dvbci_controller_fd;

        /* max chunks that the dvbci ctrl input Q can hold at once  */
        uint32_t m_max_chunks_in_dvbci_input_q;

        /* the dvbci dev required alignment  */
        int m_dvbci_chunk_start_alignment;

        /* pointer to the memory mapped buffers  */
        char    *m_p_demux_output_buffer;
        char    *m_p_chunk_input_buffer;

        /* size of the memory mapped buffers */
        XULONG  m_demux_output_buffer_size;
        XULONG  m_chunk_input_buffer_size;

        /* max chunks that the chunk input Q can hold at once  */
        uint32_t m_max_chunks_in_chunk_input_q;

        /* the chunk input dev required alignment  */
        int m_chunk_input_required_alignment;

        /* a flag that holds info on whether we want to register to chunk input/dvbci events  */
        bool m_register_chunk_input_events;
        bool m_register_dvbci_controller_events;

        /* handle in the event mgr of the chunk input/dvbci events */
        XULONG  m_chunk_input_event_reg_handle;
        XULONG  m_dvbci_controller_event_reg_handle;

        /*static members -Config file values  */
        static XLONG DemuxInputBufferMaxQueueSize;
        static XLONG DemuxInputBufferSize;
        static XLONG DemuxOutputTimeoutForUSBCAMLive;
    };
};
#endif   /* _cplusplus_ */
#endif /* _USB_CAM_FILTER_HPP_ */
