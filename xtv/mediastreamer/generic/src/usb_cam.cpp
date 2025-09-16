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
 * @file   usb_cam.cpp
 * @author Ashok Jain
 * @date   Thu Feb 2023
 *
 * @brief  Implementation of usb cam filter
 */
/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include "usb_cam.hpp"
extern "C"
{
#include <string.h>
#include <stdlib.h>
/* project include files */
#include "graphs.h"
#include "cdi_server.h"
#include "ms_types.h"
#include "ms_xdebug.h"
#include "demuxcommon.h"
#include "config_mgr.h"
#include "ms_cdi_proxy.h"
};
#include "event_mgr.hpp"
#include "item.hpp"
#include "ms_common.hpp" /* for StatusToString  */

using namespace MSCPP;
#define MS_USB_CAM_MAX_CHUNK_LIST_ID (65536)
#define MS_USB_CAM_DEMUX_PACKET_SIZE (188)
#define MS_USB_CAM_INVALID_CHUNK_ID (0xFFFFFFFF)
#define MS_USB_CAM_MAX_CHUNKLISTS_IN_QUEUE (MS_USB_CAM_CHUNKLIST_QUEUE_SIZE -1)

/* calculates the next index according to array size  */
#define MS_USB_CAM_INCREMENT_INDEX_IN_Q(index)\
    ((index+1)%(MS_USB_CAM_CHUNKLIST_QUEUE_SIZE))

/*calculate the number of elements between first and last according to the array size  */
#define MS_USB_CAM_CALCULATE_DIFFERENCE_IN_Q(last,first)            \
    ((first<=last)?(last-first):(last-first+MS_USB_CAM_CHUNKLIST_QUEUE_SIZE))

#define DEMUX_BUFFER_THRESHOLD_CROSSED_PERCENTAGE 100
#define DEMUX_BUFFER_THRESHOLD_CROSSED_TIME_FACTOR 0

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_USB_CAM_FILE_ID, "USB_CAM_FILTER");

XLONG     USB_CAM_FILTER::DemuxInputBufferMaxQueueSize;
XLONG     USB_CAM_FILTER::DemuxInputBufferSize;
XLONG     USB_CAM_FILTER::DemuxOutputTimeoutForUSBCAMLive;

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
void USB_CAM_FILTER::AttachFilter(_in_ ITEM  *p_item,
                 _in_ ATTACH_FILTER_TYPE     type,
                 _in_ void       *p_other) {
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_SRC_PUSH *p_other_src_push;

    switch(type)
    {
        case E_ATTACH_DEST_FILTER:
        case E_ATTACH_SOURCE_PULL:
        case E_ATTACH_DEST_PULL:
        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("Invalid attach filter type");
            break;

        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item, E_ATTACH_DEST_PUSH,(MS_DEST_PUSH*)this);
            break;

        case E_ATTACH_SOURCE_PUSH:
            p_other_src_push = (MS_SRC_PUSH*)p_other;
            p_other_src_push->AttachDest(p_item, this);
            break;
    }/* switch */
    return;
}

void USB_CAM_FILTER::DetachFilter(_in_ ITEM  *p_item,
                 _in_ ATTACH_FILTER_TYPE     type) {
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");
    switch(type)
    {
        case E_ATTACH_DEST_FILTER:
        case E_ATTACH_SOURCE_PULL:
        case E_ATTACH_DEST_PULL:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("Invalid detach filter type");
            break;

        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
    }/* switch */
    return;
}

MS_FILTER *USB_CAM_FILTER::GetSource(_in_ ITEM *p_item) {
    return m_p_attached_src->SrcPushCast2Filter();
}

MS_FILTER *USB_CAM_FILTER::GetDest(_in_ ITEM *p_item) {
    return (MSCPP::MS_FILTER *)XNULL;
}

/*<<<<<<<<<<<<<<<<<<<<< dest push interface implementation >>>>>>>>>>>>>>>>>>>>>*/
/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::AttachSource(_in_ ITEM *p_item, _in_ MS_SRC_PUSH     *p_src) {
    m_p_attached_src = p_src;
    return;
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::DetachSource(_in_ ITEM *p_item) {
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *USB_CAM_FILTER::DestPushCast2Filter() {
    return this;
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::Command(_in_ MS_SRC_PUSH *p_caller, _in_ const DEST_CMD *p_command) {
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
          (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag){
        case E_DEST_CMD_UPDATE_BUFFER_INFO:
            m_demux_output_buffer_size = p_command->data.update_buffer_info_data.size;
            m_p_demux_output_buffer = p_command->data.update_buffer_info_data.p_buffer;
            XDEBUG_TRACE1_2("got output buffer  info : "
                "m_demux_output_buffer_size = %d m_p_demux_output_buffer = %p",
                m_demux_output_buffer_size, m_p_demux_output_buffer);
            break;
        case E_DEST_CMD_ERROR_NOTIFICATION:
            XDEBUG_ERR1_0("Demux output buffer overflow seen");
            break;
        case E_DEST_CMD_SET_SPEED_TAG:
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
        case E_DEST_CMD_SEEK_WRITE_TAG:
        case E_DEST_CMD_UPDATE_FILE_TAG:
        case E_DEST_CMD_SEND_PMT_DATA:
        case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
        case E_DEST_CMD_STEP_IFRAME:
        case E_DEST_CMD_STREAMING_MODE:
        case E_DEST_CMD_UNDERFLOW_RAISE_CHECK:
        break;

        case E_DEST_CMD_UNDEF_TAG:
        case E_DEST_CMD_LAST_TAG:
            XDEBUG_ASSERT_ZERO("Illegal Command in USB_CAM Filter");
            break;
    }
    return;
}

void USB_CAM_FILTER::QueryProp(_in_ MS_SRC_PUSH *p_caller,_in_ DEST_QUERY *p_query) {
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");
    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
          (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch(p_query->tag)
    {
        case E_DEST_QUERY_TAG_INVALID:
        case E_DEST_QUERY_TAG_MAX_SPEED:
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
        case E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS:
        case E_DEST_QUERY_TAG_FILE_SIZE:
        case E_DEST_QUERY_TYPE_LAST:
            XDEBUG_TRACE1_0(" QueryProp handling not required ");
            break;
    }
    return;
}

MS_STATUS USB_CAM_FILTER::Init(void) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    MS_STATUS ms_status;

    XDEBUG_TRACE1_0("IN");

    /* Load DemuxInputBufferMaxQueueSize */
    ms_status = CONFIG_MGR_GetValueSignedInt32("DemuxInputBufferMaxQueueSize", &DemuxInputBufferMaxQueueSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("DemuxInputBufferMaxQueueSize = %d", DemuxInputBufferMaxQueueSize);

    /* Load LocalDemuxInputBufferSize188 */
    ms_status = CONFIG_MGR_GetValueSignedInt32("LocalDemuxInputBufferSize188", &DemuxInputBufferSize);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("LocalDemuxInputBufferSize188 = %d", DemuxInputBufferSize);

    ms_status = CONFIG_MGR_GetValueSignedInt32("DemuxOutputTimeoutForRecord", &DemuxOutputTimeoutForUSBCAMLive);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("DemuxOutputTimeoutForUSBCAMLive = %d", DemuxOutputTimeoutForUSBCAMLive);

    // Resolved chunk input and DVBCICtroller Device
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_USB_CAM_RESOLVE_DEVICES,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleResolveDevicesJob);

    /* Register job handlers */
    /* Chunk In put device start */
    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_USB_CAM_OPEN_AND_CONFIGURE_CHUNK_INPUT,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleOpenAndConfigureChunkInputJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleRegisterForChunkInputEventsJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_USB_CAM_PREPARE_CHUNK_INPUT_FOR_INJECTION,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandlePrepareChunkInputForInjectionJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_USB_CAM_FLUSH_CHUNK_INPUT_QUEUE,
                   E_MS_FILTER_TYPE_USB_CAM,
                   HandleFlushChunkInputQueueJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_USB_CAM_NOTIFY_TRANSFER_COMPLETE_ON_ALL_CHUNKLISTS,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleNotifyTransferCompleteOnAllChunklists);
    /* Chunk Input device end */

    /* USB CAM device start */

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_OPEN_DVBCI_CONTROLLER,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleOpenDVBCIControllerJob); //open,connect,attach

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_SET_DVBCI_REQUIREMENT_INFO,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleSetDVBCIRequirementInfoJob); //set dvbci requirement to src

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_CONFIGURE_DVBCI_CONTROLLER,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleConfigureDVBCIControllerJob); //Configure + subscribe

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_REGISTER_FOR_DVBCI_CONTROLLER_EVENTS,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleRegisterForDVBCIControllerEventsJob); //register events

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_DVBCICONTROLLER_INPUT_PROCESS_ABORT,
                  E_MS_FILTER_TYPE_USB_CAM,
                  HandleRegisterDVBCIControllerInputProcessStartJob); //abort input

    XDEBUG_EXIT_POINT:
    return ms_status;
}

void USB_CAM_FILTER::Term(void) {
    /*Do nothing */
}

MS_STATUS USB_CAM_FILTER::DeclareMemory(int num_instances) {
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/**
 * @brief construct a USB CAM filter
 * @pre
 *
 * @param p_item the item of this USB CAM xcon
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
USB_CAM_FILTER::USB_CAM_FILTER(_in_ ITEM *p_item) : MS_FILTER(p_item),MS_DEST_PUSH() {
    XDEBUG_DEFINE_FUNC_INFO("USB_CAM_FILTER");
    XDEBUG_TRACE1_1("IN, got p_item = 0x%x",p_item);
    /*filter's members  */
    m_type                      = E_MS_FILTER_TYPE_USB_CAM;
    /* USB CAM filter logic  */
    m_p_item                    = p_item;
    m_fsm_state                 = E_FSM_STATE_USB_CAM_TYPE_STOPPED;

    m_first_in_ip_q                 = 0;
    m_first_not_pushed_in_ip_q      = 0;
    m_first_free_slot_in_ip_q       = 0;

    m_first_in_op_q                 = 0;
    m_first_not_pushed_in_op_q      = 0;
    m_first_free_slot_in_op_q       = 0;

    m_next_ms_chunklist_id          = 0u;
    m_next_dvbci_chunklist_id       = 0u;
    m_last_completed_chunk_id       = MS_USB_CAM_INVALID_CHUNK_ID;

    memset(m_input_chunklist_q,0,sizeof(m_input_chunklist_q));
    memset(m_output_chunklist_q,0,sizeof(m_output_chunklist_q));
    /* chunk input  */
    m_p_chunk_input_buffer      = NULL;
    m_chunk_input_buffer_size   = DemuxInputBufferSize;

    //Chunk Output info Need to get from previous filter
    m_demux_output_buffer_size  = 0;
    m_p_demux_output_buffer     = NULL;

    m_chunk_input_fd            = -1;
    m_dvbci_controller_fd       = -1;

    m_register_chunk_input_events    = XFALSE;
    m_register_dvbci_controller_events = XFALSE;

    m_chunk_input_event_reg_handle = -1;
    m_dvbci_controller_event_reg_handle = -1;

    m_max_chunks_in_chunk_input_q    = 0;
    m_chunk_input_required_alignment = 0;

    m_max_chunks_in_dvbci_input_q = 0 ;
    m_dvbci_chunk_start_alignment = 0 ;

    memset(m_demux_chunk_input_dev_name,0,NDS_MAX_DEV_LENGTH);
    memset(m_dvbci_controller_dev_name,0,NDS_MAX_DEV_LENGTH);
}

/**
 * @brief destruct a USB CAM filter
 * @pre
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
USB_CAM_FILTER::~USB_CAM_FILTER() {
    XDEBUG_DEFINE_FUNC_INFO("~USB_CAM_FILTER");
    XDEBUG_TRACE1_0("IN");
}

void USB_CAM_FILTER::ReadNeeded(_in_ MS_SRC_PUSH *p_caller,_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info) {
    FSM_DATA data;

    data.u.p_read_needed_info = p_info;
    Fsm(E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK, &data);

    return;
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH *p_caller) {
    /* since can't cancel a read to the file system server - ignore
       this function */
    return;
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH *p_caller) {
    /* this filter is not holding any data in buffers -
       so nothing to be done  */
    m_p_attached_src->EmptyBuffersDone(this,
                       MS_STATUS_OK);
}

/*<<<<<<<<<<<<<<<<<<<<<<< USB CAM filter FSM implementation >>>>>>>>>>>>>>>>>>>>>>*/
/*---------------------------------------------------------------------------*/
/*!<
  \Description: Final state machine of USB_CAM filter
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::Fsm(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE1_3("usbcam %#x in FSM state = %s received event = %s",
            this,
            USBCAMStateToString(m_fsm_state),
            USBCAMEventToString(event));

    /* sanity checks */
    MS_ASSERT((m_fsm_state > E_FSM_STATE_USB_CAM_TYPE_INVALID) &&
          (m_fsm_state < E_FSM_STATE_USB_CAM_TYPE_LAST));

    MS_ASSERT((event > E_FSM_EVENT_TYPE_INVALID) &&
          (event < E_FSM_EVENT_TYPE_LAST));

    switch(m_fsm_state)
    {
        case E_FSM_STATE_USB_CAM_TYPE_INVALID:
        case E_FSM_STATE_USB_CAM_TYPE_LAST:
            XDEBUG_ASSERT_ZERO("invalid event");
        break;
        case E_FSM_STATE_USB_CAM_TYPE_STARTED:
            FsmStartedState(event, p_data);
        break;
        case E_FSM_STATE_USB_CAM_TYPE_DATA_IN_PROCESS:
            FsmDataInProcess(event, p_data);
        break;
        case E_FSM_STATE_USB_CAM_TYPE_STOPPED:
            FsmStoppedState(event, p_data);
            break;
        case E_FSM_STATE_USB_CAM_TYPE_ERROR:
            FsmErrorState(event,p_data);
            break;
        default:
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Changes state of USB CAM FSM
  \Parameters:
  \- new_state: the state to switch into
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::SetFsmState(_in_ USB_CAM_FSM_STATE_TYPE    new_state) {
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");

    XDEBUG_TRACE2_2("Changing USB CAM's FSM state: from old state = %s to new state = %s ",
                    USBCAMStateToString(m_fsm_state), USBCAMStateToString(new_state));

    m_fsm_state = new_state;

    return;
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Final state machine for idle state
  \Parameters:
  \- event: Event occured
  \- p_data: Pointer to the attached data sent with the event
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::FsmStartedState(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA  *p_data) {
    XDEBUG_DEFINE_FUNC_INFO("FsmStartedState");
    XDEBUG_TRACE3_1("USB CAM FSM event = %s",USBCAMEventToString(event));

    switch(event)
    {
        case E_FSM_EVENT_TYPE_INVALID :
        case E_FSM_EVENT_TYPE_LAST:
        case E_FSM_EVENT_SET_START_STATE:
            MS_ASSERT_ZERO("Invalid event in FsmStartedState");
            break;
        case E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK :
            SetFsmState(E_FSM_STATE_USB_CAM_TYPE_DATA_IN_PROCESS);
            ProcessDemuxOutputNextChunk(p_data->u.p_read_needed_info) ; //update the MS queue
            HandleWriteToDVBCIInPut();
            break;
        case E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED:
        case E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY:
        case E_FSM_EVENT_DEMUX_CHUNK_INPUT_CHUNK_COMPLETE:
            MS_ASSERT_ZERO("Invalid event in FsmStartedState");
            break;
        case E_FSM_EVENT_DVBCI_INPUT_ABORT:
            XDEBUG_ERR2_0("Stopped Item called before remux data received");
            SetFsmState(E_FSM_STATE_USB_CAM_TYPE_STOPPED);
            (this->m_p_item)->JobUndone(MS_JOB_ID_DVBCICONTROLLER_INPUT_PROCESS_ABORT);
            break;
        case E_FSM_EVENT_DVBCI_FATAL_ERROR :
            XDEBUG_ERR2_0("Need to handle error case ");
            HandleUSBCAMEventFatalError(p_data->ms_status);
            break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::FsmDataInProcess(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO("FsmDataInProcess");
    XDEBUG_TRACE3_1("USB CAM FSM event = %s",USBCAMEventToString(event));

    switch(event){
        case E_FSM_EVENT_TYPE_INVALID :
        case E_FSM_EVENT_TYPE_LAST:
        case E_FSM_EVENT_SET_START_STATE:
            MS_ASSERT_ZERO("Invalid event in FsmDataInProcess");
            break;
        case E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK:
            ProcessDemuxOutputNextChunk(p_data->u.p_read_needed_info); //to update the MS queue
            HandleWriteToDVBCIInPut();
            break;
        case E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED:
            ProcessDVBCIInputChunkComplete( p_data->u.p_dvbci_input_chunk_processed_info->no_of_bytes_processed );
        break;
        case E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY:
            ProcessDVBCIOuputChunkListReady(p_data->u.p_dvbci_output_chunk_list_info);
            PushChunkListsToChunkInputIfPossible();
            break;
        case E_FSM_EVENT_DEMUX_CHUNK_INPUT_CHUNK_COMPLETE:
            HandleReleaseOfDVBCIOutputChunk(p_data->u.p_dmx_ci_chunk_completed_info->last_completed_chunk_id);
            break;
        case E_FSM_EVENT_DVBCI_INPUT_ABORT:
            SetFsmState(E_FSM_STATE_USB_CAM_TYPE_STOPPED);
            CDISERVER_DVBCI_CONTROLLER_InputChunk_Abort((this->m_p_item)->GetXconnection(),
                                                        m_dvbci_controller_fd,
                                                        CDIServerCallback,
                                                        this);
            break;
        case E_FSM_EVENT_DVBCI_FATAL_ERROR :
            XDEBUG_ERR2_0("Need to handle error case ");
            HandleUSBCAMEventFatalError(p_data->ms_status);
            break;
    }
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::FsmStoppedState(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA  *p_data) {
    XDEBUG_DEFINE_FUNC_INFO("FsmStoppedState");
    XDEBUG_TRACE3_1("USB CAM FSM event = %s",USBCAMEventToString(event));
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    switch(event)
    {
        case E_FSM_EVENT_TYPE_INVALID :
        case E_FSM_EVENT_TYPE_LAST:
            break;
        case E_FSM_EVENT_SET_START_STATE:
            SetFsmState(E_FSM_STATE_USB_CAM_TYPE_STARTED);
            break;
        case E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK :
            XDEBUG_WARN1_0("Data received in stopped state no need to pass to DVBCI");
            // Return data consumed without pushing to DVBCI controller so demux output buffer can be released
            data_was_read_info.processing_done = XTRUE;
            data_was_read_info.bytes_read = p_data->u.p_read_needed_info->header.num_bytes + p_data->u.p_read_needed_info->header.num_bytes_aux;
            m_p_attached_src->DataWasRead(this, MS_STATUS_OK, &data_was_read_info);
            break;
        case E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED:
            ProcessDVBCIInputChunkComplete( p_data->u.p_dvbci_input_chunk_processed_info->no_of_bytes_processed );
            break;
        case E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY:
            ProcessDVBCIOuputChunkListReady( p_data->u.p_dvbci_output_chunk_list_info );
            // Release dvbci output without adding to chunk input Q as this is stop flow
            HandleReleaseOfDVBCIOutputChunk( p_data->u.p_dvbci_output_chunk_list_info->dvbci_chunklist_id );
            break;
        case E_FSM_EVENT_DEMUX_CHUNK_INPUT_CHUNK_COMPLETE:
            HandleReleaseOfDVBCIOutputChunk( p_data->u.p_dmx_ci_chunk_completed_info->last_completed_chunk_id );
            break;
        case E_FSM_EVENT_DVBCI_INPUT_ABORT:
             XDEBUG_ERR2_0("Not expected events");
            break;
        case E_FSM_EVENT_DVBCI_FATAL_ERROR :
            XDEBUG_ERR2_0("Need to handle error case ");
            HandleUSBCAMEventFatalError(p_data->ms_status);
            break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::FsmErrorState(_in_ USB_CAM_FSM_EVENT_TYPE event, _in_ FSM_DATA  *p_data) {
    XDEBUG_DEFINE_FUNC_INFO("FsmErrorState");
    XDEBUG_TRACE3_1("USB CAM FSM event = %s",USBCAMEventToString(event));
    switch(event)
    {
        case E_FSM_EVENT_TYPE_INVALID :
        case E_FSM_EVENT_TYPE_LAST:
        case E_FSM_EVENT_SET_START_STATE:
        case E_FSM_EVENT_DVBCI_FATAL_ERROR :
            XDEBUG_ERR1_0("not expected event");
        break;
        case E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK :
        case E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED:
        case E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY:
            XDEBUG_WARN1_0("ignore these events and maintain the error state");
        break;
        case E_FSM_EVENT_DVBCI_INPUT_ABORT:
            SetFsmState(E_FSM_STATE_USB_CAM_TYPE_STOPPED);
            CDISERVER_DVBCI_CONTROLLER_InputChunk_Abort((this->m_p_item)->GetXconnection(),
                                        m_dvbci_controller_fd,
                                        CDIServerCallback,
                                        this);
        break;
    }/* switch */
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handles the Fatal error event
 * @pre
 *
 * @param status the error status
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void USB_CAM_FILTER::HandleUSBCAMEventFatalError(MS_STATUS status) {
    XDEBUG_DEFINE_FUNC_INFO("HandleUSBCAMEventFatalError");
    XDEBUG_TRACE3_0("IN");

    switch(m_fsm_state)
    {
        case E_FSM_STATE_USB_CAM_TYPE_STARTED:
        case E_FSM_STATE_USB_CAM_TYPE_DATA_IN_PROCESS:
            SetFsmState(E_FSM_STATE_USB_CAM_TYPE_ERROR);
            m_p_item->FatalError(status);
            break;
        case E_FSM_STATE_USB_CAM_TYPE_ERROR:
            XDEBUG_TRACE1_0("got Fatal error in error state - ignoring");
            break;
        case E_FSM_STATE_USB_CAM_TYPE_STOPPED:
        case E_FSM_STATE_USB_CAM_TYPE_INVALID:
        case E_FSM_STATE_USB_CAM_TYPE_LAST:
            XDEBUG_ASSERT_ZERO("invalid state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandleResolveDevicesJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_USB_CAM_RESOLVE_DEVICES and job.
  \Parameters:
  \- job_id : The job id
  \- operation: the type of the operation (must be do).
  \- p_user_data : Pointer to the usb cam filter.
  \Temporal Properties: Synchronous, Immediate
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleResolveDevicesJob");

    USB_CAM_FILTER *p_usb_cam = (USB_CAM_FILTER*)p_user_data;
    MS_DEVICE_TYPE devs_to_resolve[] = { E_MS_DEV_TYPE_CHUNK_INPUT, E_MS_DEV_TYPE_DVB_CI_CONTROLLER };

    MS_ASSERT(job_id == MS_JOB_ID_USB_CAM_RESOLVE_DEVICES);
    MS_ASSERT(operation == E_JOB_OPERATION_DO);

    /* Ask the device resolver to resolve the devices */
    /* TODO: Resolve devices (only if needed) */
    XDEBUG_TRACE2_0("Requesting the device resolver to resolve the devices");
    DEVRESOLVER_ResolveDevice((p_usb_cam->m_p_item)->GetXconnection(),
                  devs_to_resolve,
                  2,
                  p_usb_cam,
                  ResolveDevicesCallback);
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description:
  \Parameters:
  \-
  \Returns:
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::ResolveDevicesCallback(
        void                  *p_user_data,
        XCONNECTION            xconn,
        RESOLVE_DEVICE_RESULT *p_results,
        int                    num_results) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ResolveDevicesCallback");

    USB_CAM_FILTER     *p_usb_cam = (USB_CAM_FILTER*)p_user_data;
    MS_STATUS          status = MS_STATUS_OK;
    int                i;
    XBOOL              resolved_chunk_input = XFALSE;
    XBOOL              resolved_usb_cam = XFALSE;

    MS_ASSERT(p_usb_cam != NULL);
    MS_ASSERT(num_results == 2);

    for (i = 0 ; i < num_results ; ++i)
    {
        if (p_results[i].resolve_status != MS_STATUS_OK)
        {
            XERR_RAISE(status, p_results[i].resolve_status);
        }

        switch (p_results[i].dev_type)
        {
            case E_MS_DEV_TYPE_CHUNK_INPUT:
                memcpy(p_usb_cam->m_demux_chunk_input_dev_name,
                       p_results[i].dev_path,
                       strlen(p_results[i].dev_path));
                resolved_chunk_input = XTRUE;
                XDEBUG_TRACE1_1("Resolved chunk input is %s",
                        p_usb_cam->m_demux_chunk_input_dev_name);
            break;
            case E_MS_DEV_TYPE_DVB_CI_CONTROLLER:
                memcpy(p_usb_cam->m_dvbci_controller_dev_name,
                       p_results[i].dev_path,
                       strlen(p_results[i].dev_path));
                resolved_usb_cam = XTRUE;
                XDEBUG_TRACE1_1("Resolved usb cam is %s",
                        p_usb_cam->m_dvbci_controller_dev_name);
            break;

            case E_MS_DEV_TYPE_DEMUX_OUTPUT:
            case E_MS_DEV_TYPE_VIDEO_DECODER:
            case E_MS_DEV_TYPE_AUDIO_DECODER:
            case E_MS_DEV_TYPE_CLOCK_SYNC:
            case E_MS_DEV_TYPE_IP_FRONTEND:
            case E_MS_DEV_TYPE_IP_DGREADER:
            case E_MS_DEV_TYPE_GPDMA:
            case E_MS_DEV_TYPE_GPDMA_CHANNEL:
            case E_MS_DEV_TYPE_CMD:
            case E_MS_DEV_TYPE_SUBTITLES_DECODER:
            case E_MS_DEV_TYPE_IPTV_INPUT:
            case E_MS_DEV_TYPE_TRANSCODER:
            case E_MS_DEV_TYPE_MUXER:
            case E_MS_DEV_TYPE_VIDEO_ENCODER:
            case E_MS_DEV_TYPE_AUDIO_ENCODER:
                MS_ASSERT_ZERO("Did not expect to resolve this device");
                XERR_RAISE(status, MS_STATUS_ERROR);
            break;

            case E_MS_DEV_TYPE_INVALID:
            case E_MS_DEV_TYPE_LAST:
                MS_ASSERT_ZERO("Invalid dev type");
                XERR_RAISE(status, MS_STATUS_ERROR);
            break;
        }
    }

    if (!resolved_chunk_input || !resolved_usb_cam)
    {
        MS_ASSERT_ZERO("Did not resolve all the required devices");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }

    XDEBUG_EXIT_POINT:
    (p_usb_cam->m_p_item)->JobDone(MS_JOB_ID_USB_CAM_RESOLVE_DEVICES,status);
}

/*!<
  \Description: Handles the MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandleOpenAndConfigureChunkInputJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data){
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenAndConfigureChunkInputJob");
    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_USB_CAM_OPEN_AND_CONFIGURE_CHUNK_INPUT);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_3("Requesting CDIServer to prepare the chunk input "
                "dev name=%s, buffer_size=%d, packet size=%d",
                p_this->m_demux_chunk_input_dev_name,
                p_this->m_chunk_input_buffer_size,
                MS_USB_CAM_DEMUX_PACKET_SIZE);

            CDISERVER_PrepareChunkInput(p_this->m_demux_chunk_input_dev_name,
                                        p_this->m_chunk_input_buffer_size,
                                        MS_USB_CAM_DEMUX_PACKET_SIZE,
                                        (int)DemuxInputBufferMaxQueueSize,
                                        PrepareChunkInputCallback,
                                        p_this);
            break;
        case E_JOB_OPERATION_UNDO:
                /* close chunk input */
            XDEBUG_TRACE2_0("Asking CDIServer to terminate the chunk input");
            CDISERVER_TerminateChunkInput(p_this->m_chunk_input_fd,
                                        TerminateChunkInputCallback,
                                        p_this);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrepareChunkInputCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_PREPARED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
                XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_this->m_chunk_input_fd =
            p_data->data.chunk_input_prepared_data.fd;
            p_this->m_chunk_input_required_alignment =
            p_data->data.chunk_input_prepared_data.req_align;
            p_this->m_max_chunks_in_chunk_input_q =
            p_data->data.chunk_input_prepared_data.max_q_size;
            XDEBUG_TRACE1_5("Max queue is %d, required alignment is %d, "
                "max_smooth_reverse_injection is %d, is_tpid_monitor_supported = %s, "
                "max_pids_to_monitor is %d.",
                p_this->m_max_chunks_in_chunk_input_q,
                p_this->m_chunk_input_required_alignment,
                p_data->data.chunk_input_prepared_data.max_reverse_injection,
                XBOOL_TO_STRING(p_data->data.chunk_input_prepared_data.is_tpid_monitor_supported),
                p_data->data.chunk_input_prepared_data.max_pids_to_monitor);

        MS_ASSERT((p_this->m_chunk_input_buffer_size % MSUTILS::Lcm(MS_USB_CAM_DEMUX_PACKET_SIZE, p_this->m_chunk_input_required_alignment)) == 0);
        break;

        default:
            MS_ASSERT_ZERO("Unknown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    (p_this->m_p_item)->JobDone(
         MS_JOB_ID_USB_CAM_OPEN_AND_CONFIGURE_CHUNK_INPUT,
         p_data->ms_status);
}

/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateChunkInputCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                /* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
            }

            XDEBUG_TRACE1_0("job is Un done");

            /* set fd back to invalid */
            p_this->m_chunk_input_fd = -1;

            (p_this->m_p_item)->JobUndone(MS_JOB_ID_USB_CAM_OPEN_AND_CONFIGURE_CHUNK_INPUT);
        break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
        break;
    }
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::DemuxEventHandler(EVENTMGR_NFY_DATA data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DemuxEventHandler");

    MS_STATUS    status = MS_STATUS_OK;
    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)XNULL;

    if (data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
        /* chunk completed or queue empty events occured */
        MS_XERR_AB(data.data.event_occured_data.fd != -1);
        if (data.data.event_occured_data.fd == -1)
        {
            /* do we really want a FatalError on this one? */
            XERR_RAISE(status,MS_STATUS_ERROR);
        }

        /* get a pointer to this filter */
        p_this = (USB_CAM_FILTER*)data.data.event_occured_data.p_user_data;

        /* Mark that we are unregistered, in case cancel job is requested
           before we re-register */
        p_this->m_chunk_input_event_reg_handle = 0;

        /* problem is: we might have already started the Unregister Cancel Job,
           and then a notification arrived (this is more likely to happen if we
           reported FatalError and started to be cancelled, in the middle of streaming).
           In this case we might go on and re-register incorrectly here,
           on an event arriving instead of unregistration event.
           So we have to refer to an event as Unregistration after we
           started the CancelJob.*/
        if (p_this->m_register_chunk_input_events == XFALSE)
        {
            XDEBUG_TRACE1_0("usb cam filter is unregistered to demux events");
            (p_this->m_p_item)->JobUndone( MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS);
        }
        else
        {
            CDISERVER_GetChunkInputEvents(p_this->m_chunk_input_fd,
                                          GetChunkInputEventsCallback,
                                          p_this);
        }
    }
    else
    {
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
        /* get a pointer to this USB CAM filter */
        p_this = (USB_CAM_FILTER*)data.data.registration_cancel_data.p_user_data;

        XDEBUG_TRACE1_0("usb cam filter canceled registration to demux events");
        (p_this->m_p_item)->JobUndone( MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS);
    }
XDEBUG_EXIT_POINT:
    return;
}

/*!<
  \Description: Callback from the cdi server with the results of the
  get events of the demux chunk input device
  \Parameters:
  \- p_data : results of the event the occured on the demux chunk input device.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetChunkInputEventsCallback");

    USB_CAM_FILTER     *p_this = (USB_CAM_FILTER*)p_data->p_user_data;
    int                  events;
    FSM_DATA             data;
    DEMUX_CHUNK_INPUT_CHUNK_COMPLETED_INFO  dmx_ci_chunk_completed_info;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_EVENT:
            /* register for events again */
            if ((p_this->m_register_chunk_input_events == XTRUE) &&
            (p_this->m_chunk_input_event_reg_handle == 0))
            {
                EVENTMGR::RegisterEventNfyFunc(DemuxEventHandler,
                                                p_this->m_chunk_input_fd,
                                                MS_PORT_POLLPRI,
                                                -1,
                                                p_this,
                                                &p_this->m_chunk_input_event_reg_handle);
            }

            /* make sure CDI did not return error status */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
                data.ms_status = p_data->ms_status;
                p_this->Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR,&data);
            }
            /* get the events that occured */
            events = p_data->data.chunk_input_events_data.events;

            XDEBUG_TRACE1_6(
            "events=%x, queue empty=%s, chunk list completed=%s, "
            "TPID monitor threshold=%s, TPID monitor overflow=%s "
            "last completed chunk id %d",
            events,
            XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY)),
            XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED)),
            XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_THRESHOLD_REACHED)),
            XBOOL_TO_STRING(XBOOLIFY((unsigned)events & DEMUX_EVENT_TPIDMONITOR_OVERFLOW)),
            p_data->data.chunk_input_events_data.chunk_id);

        /* if we got a queue empty event - raise it to the fsm */
        if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY))
        {
            /*hmaron : Ignore for now */
            XDEBUG_TRACE1_0("got Q empty event - ignoring...");
        }

        if (XBOOLIFY((unsigned)events & DEMUX_EVENT_CHUNK_LIST_COMPLETED))
        {
            /* init the chunk complete info struct  */
            memset(&dmx_ci_chunk_completed_info,0,sizeof(dmx_ci_chunk_completed_info));
            dmx_ci_chunk_completed_info.last_completed_chunk_id = p_data->data.chunk_input_events_data.chunk_id;
            /*Build and fire the event tp the fsm  */
            data.ms_status = MS_STATUS_OK;
            data.u.p_dmx_ci_chunk_completed_info = &dmx_ci_chunk_completed_info;
            p_this->Fsm(E_FSM_EVENT_DEMUX_CHUNK_INPUT_CHUNK_COMPLETE,&data);
        }
        break;

    default:
        MS_ASSERT_ZERO("Unexpected callback from CDISERVER");
        break;
    }
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Handles the MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandleRegisterForChunkInputEventsJob(
    uint32_t             job_id,
    JOB_OPERATION        operation,
    void            *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterForChunkInputEventsJob");
    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS);

    switch (operation)
    {
    case E_JOB_OPERATION_DO:
        /* Make initial registration for demux input events */
        if (p_this->m_chunk_input_fd != -1)
        {
            EVENTMGR::RegisterEventNfyFunc(DemuxEventHandler,
                                            p_this->m_chunk_input_fd,
                                            MS_PORT_POLLPRI,
                                            -1,
                                            p_this,
                                            &p_this->m_chunk_input_event_reg_handle);

                p_this->m_register_chunk_input_events = XTRUE;

                (p_this->m_p_item)->JobDone(
                 MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS,
                 MS_STATUS_OK);
        }
        else
        {
            (p_this->m_p_item)->JobDone(
                MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS,
                MS_STATUS_ERROR);
        }
        break;
    case E_JOB_OPERATION_UNDO:
        /* Mark we are waiting for unregister ack, in order to ignore
           events if they arrive in this state, and to finish the job */
        p_this->m_register_chunk_input_events = XFALSE;

        /* Send unregister request to the event manager (unless we're unregistered!) */
        if (p_this->m_chunk_input_event_reg_handle == 0)
        {
            XDEBUG_WARN1_0("USB CAM filter is already unregistered to demux events");
            (p_this->m_p_item)->JobUndone( MS_JOB_ID_USB_CAM_REGISTER_FOR_CHUNK_INPUT_EVENTS);
        }
        else
        {
            EVENTMGR::UnregisterEventNfyFunc(p_this->m_chunk_input_event_reg_handle);
            /* Mark we are unregistered */
            p_this->m_chunk_input_event_reg_handle = 0;
        }
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid type of operation");
        break;
    }
}

/*!<
  \Description: Handles the MS_JOB_ID_MMAP_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandlePrepareChunkInputForInjectionJob(
    uint32_t             job_id,
    JOB_OPERATION        operation,
    void            *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareChunkInputForInjectionJob");

    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_USB_CAM_PREPARE_CHUNK_INPUT_FOR_INJECTION);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_0("Requesting CDIServer to mmap the chunk input");
            CDISERVER_MmapChunkInput(p_this->m_chunk_input_fd,
                                    p_this->m_chunk_input_buffer_size,
                                    XFALSE,
                                    MmapChunkInputCallback,
                                    p_this);
            break;
        case E_JOB_OPERATION_UNDO:
            /* close chunk input */
            XDEBUG_TRACE1_0("Asking CDIServer to unmap the chunk input");
            CDISERVER_UnmapChunkInput(p_this->m_chunk_input_fd,
                                        p_this->m_p_chunk_input_buffer,
                                        p_this->m_chunk_input_buffer_size,
                                        UnmapChunkInputCallback,
                                        p_this);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MmapChunkInputCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_MMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer");
                XERR_GO(p_data->ms_status == MS_STATUS_OK);
            }

            p_this->m_p_chunk_input_buffer =
            p_data->data.chunk_input_mmaped_data.mmaped_buffer_address;
            MS_ASSERT(p_this->m_p_chunk_input_buffer != 0);
        break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }

XDEBUG_EXIT_POINT:
    (p_this->m_p_item)->JobDone(
         MS_JOB_ID_USB_CAM_PREPARE_CHUNK_INPUT_FOR_INJECTION,
         p_data->ms_status);
}

/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UnmapChunkInputCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_UNMAPED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                /* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
            }

            p_this->m_p_chunk_input_buffer = NULL;
            XDEBUG_TRACE1_0("job is done");

            (p_this->m_p_item)->JobUndone( MS_JOB_ID_USB_CAM_PREPARE_CHUNK_INPUT_FOR_INJECTION);
        break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
        break;
    }
}

/*!<
  \Description: Handles the flush CI job job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandleFlushChunkInputQueueJob(
    uint32_t             job_id,
    JOB_OPERATION        operation,
    void            *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleFlushChunkInputQueueJob");

    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_USB_CAM_FLUSH_CHUNK_INPUT_QUEUE);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
        case E_JOB_OPERATION_UNDO:
            XDEBUG_TRACE1_0("requesting cdi server to flush Q");
            CDISERVER_EmptyChunkInputQueue((p_this->m_p_item)->GetXconnection(),
                           p_this->m_chunk_input_fd,
                           -1,
                           EmptyChunkInputQueueCallback,
                           p_this);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/**
 * @brief notifies transfer complete on all chunklists in the Q
 * @pre
 *
 * @param job_id Id of the job we want to do
 * @param operation do / unso
 * @param p_user_data this USB CAM filter
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void USB_CAM_FILTER::HandleNotifyTransferCompleteOnAllChunklists(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleNotifyTransferCompleteOnAllChunklists");

    USB_CAM_FILTER   *p_this         = (USB_CAM_FILTER*)p_user_data;
    ITEM*             p_item        = p_this->m_p_item;
    int               i;
    int               bytes_to_release = 0 ;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    MS_ASSERT(job_id == MS_JOB_ID_USB_CAM_NOTIFY_TRANSFER_COMPLETE_ON_ALL_CHUNKLISTS);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
        case E_JOB_OPERATION_UNDO:
            /*Get total pending data bytes from MS DVBCI input Q*/
            for (i = p_this->m_first_in_ip_q; i != p_this->m_first_free_slot_in_ip_q; i = MS_USB_CAM_INCREMENT_INDEX_IN_Q(i))
            {
                bytes_to_release += p_this->m_input_chunklist_q[i].bytes_in_chunklist;
            }
            if (bytes_to_release > 0) {
                data_was_read_info.processing_done = XTRUE;
                data_was_read_info.bytes_read = bytes_to_release;
                /* To release pending data bytes notify DataWasRead to Remux src*/
                p_this->m_p_attached_src->DataWasRead(p_this, MS_STATUS_OK, &data_was_read_info);
            }
            else {
                 XDEBUG_TRACE1_0("Nothing pending to release in MS DVBCI input Q");
            }

            memset(p_this->m_input_chunklist_q,0,sizeof(p_this->m_input_chunklist_q));
            memset(p_this->m_output_chunklist_q,0,sizeof(p_this->m_output_chunklist_q));
            p_this->m_first_in_ip_q                 = 0;
            p_this->m_first_not_pushed_in_ip_q      = 0;
            p_this->m_first_free_slot_in_ip_q       = 0;

            p_this->m_first_in_op_q                 = 0;
            p_this->m_first_not_pushed_in_op_q      = 0;
            p_this->m_first_free_slot_in_op_q       = 0;
            p_item->JobUndone(MS_JOB_ID_USB_CAM_NOTIFY_TRANSFER_COMPLETE_ON_ALL_CHUNKLISTS);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

void USB_CAM_FILTER::EmptyChunkInputQueueCallback(CDISERVER_NFY_DATA *p_data)
/*!<
  \Description: Callback from the CDI server that notifies that chunk input
  queue was emptied (hopefully..)
  \Parameters:
  \- p_data : Data containing success status.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EmptyChunkInputQueueCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_INPUT_QUEUE_EMPTIED:
            XDEBUG_TRACE1_2("Flush Q done, status=%s, result=%d",
                    MS_COMMON::StatusToString(p_data->ms_status),
                    p_data->data.empty_chunk_input_q_data.flush_res);
            /* make sure CDI did not return error status. Report otherwise. */
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Error from CDIServer on emptying chunks queue");
            }
            (p_this->m_p_item)->JobUndone( MS_JOB_ID_USB_CAM_FLUSH_CHUNK_INPUT_QUEUE);
        break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
            break;
    }
}

//DVBCI Controller device
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_DVBCI_CONTROLLER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandleOpenDVBCIControllerJob(uint32_t job_id,
                                                  JOB_OPERATION operation,
                                                  void *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenChunkInputJob");
    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_DVBCI_CONTROLLER);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_1("Requesting CDIServer to open the DVB CI CAM Controller"
                    "dev name=%s", p_this->m_dvbci_controller_dev_name);

            CDISERVER_DVBCI_CONTROLLER_Open((p_this->m_p_item)->GetXconnection(),
                                            p_this->m_dvbci_controller_dev_name,
                                            OpenDVBCIControllerCallback,
                                            p_this);
            break;
        case E_JOB_OPERATION_UNDO:
            /* close dvbci controller */
            XDEBUG_TRACE2_0("Asking CDIServer to close the DVBCI Controller");

            CDISERVER_DVBCI_CONTROLLER_Terminate(p_this->m_dvbci_controller_fd,
                                                TerminateDVBCIControllerCallback,
                                                p_this);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*!<
  \Description: Handles the MS_JOB_ID_OPEN_DVBCI_CONTROLLER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandleSetDVBCIRequirementInfoJob(uint32_t job_id,
                                                      JOB_OPERATION operation,
                                                      void  *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetDVBCIRequirementInfoJob");
    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_user_data;
    SRC_CMD cmd;
    MS_STATUS ms_status = MS_STATUS_OK;
    MS_ASSERT(job_id == MS_JOB_ID_SET_DVBCI_REQUIREMENT_INFO);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_0("share dvbci required aligment to remux(src) -DO Job") ;
            cmd.tag = E_SRC_CMD_READ_REQUERIMENT_INFO_TAG;
            cmd.data.read_requirements_info.quantum_size_bytes = MS_USB_CAM_DEMUX_PACKET_SIZE;
            cmd.data.read_requirements_info.alignment_bytes = p_this->m_dvbci_chunk_start_alignment;
            cmd.data.read_requirements_info.read_timeout = DemuxOutputTimeoutForUSBCAMLive;
            cmd.data.read_requirements_info.should_pass_data = XTRUE;
            cmd.data.read_requirements_info.buffer_threshold_crossed_percentage = DEMUX_BUFFER_THRESHOLD_CROSSED_PERCENTAGE;
            cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor = DEMUX_BUFFER_THRESHOLD_CROSSED_TIME_FACTOR;
            cmd.data.read_requirements_info.max_buffer_size = 0; /* 0 means no limitation */
            p_this->m_p_attached_src->Command(p_this,&cmd);
            p_this->m_p_item->JobDone(job_id, ms_status);
        break;
        case E_JOB_OPERATION_UNDO:
           XDEBUG_TRACE1_0("share dvbci required aligment to remux(src) -UNDO Job") ;
            cmd.tag = E_SRC_CMD_READ_REQUERIMENT_INFO_TAG;
            cmd.data.read_requirements_info.quantum_size_bytes = MS_USB_CAM_DEMUX_PACKET_SIZE;
            cmd.data.read_requirements_info.alignment_bytes = p_this->m_dvbci_chunk_start_alignment;
            cmd.data.read_requirements_info.read_timeout = DemuxOutputTimeoutForUSBCAMLive;
            cmd.data.read_requirements_info.should_pass_data = XFALSE;
            cmd.data.read_requirements_info.buffer_threshold_crossed_percentage = DEMUX_BUFFER_THRESHOLD_CROSSED_PERCENTAGE;
            cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor = DEMUX_BUFFER_THRESHOLD_CROSSED_TIME_FACTOR;
            cmd.data.read_requirements_info.max_buffer_size = 0; /* 0 means no limitation */
            p_this->m_p_attached_src->Command(p_this,&cmd);
            p_this->m_p_item->JobUndone(job_id);
        break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

void USB_CAM_FILTER::OpenDVBCIControllerCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OpenDVBCIControllerCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OPENED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                /* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
            }

            XDEBUG_TRACE1_3("DVB CI CAM Controller dev fd = %d, num_max_input_chunk_queue_entries = %d, input chunk_start_alignment = %d ",
                    p_data->data.dvbci_open_data.fd,
                    p_data->data.dvbci_open_data.num_max_input_chunk_queue_entries,
                    p_data->data.dvbci_open_data.chunk_start_alignment);

            p_this->m_dvbci_controller_fd = p_data->data.dvbci_open_data.fd;
            p_this->m_max_chunks_in_dvbci_input_q = p_data->data.dvbci_open_data.num_max_input_chunk_queue_entries;
            p_this->m_dvbci_chunk_start_alignment = p_data->data.dvbci_open_data.chunk_start_alignment;

            XDEBUG_TRACE1_0("job is done");

            (p_this->m_p_item)->JobDone(MS_JOB_ID_OPEN_DVBCI_CONTROLLER, MS_STATUS_OK);
        break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
        break;
    }
}

/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::TerminateDVBCIControllerCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TerminateDVBCIControllerCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_TERMINATED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                /* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
            }

            XDEBUG_TRACE1_0("job is un done");

            /* set fd back to invalid */
            p_this->m_dvbci_controller_fd = -1;

            (p_this->m_p_item)->JobUndone(MS_JOB_ID_OPEN_DVBCI_CONTROLLER);
        break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
        break;
    }
}

/*!<
  \Description: Handles the MS_JOB_ID_CONFIGURE_DVBCI_CONTROLLER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::HandleConfigureDVBCIControllerJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleConfigureChunkInputJob");
    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_CONFIGURE_DVBCI_CONTROLLER);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_5("Requesting CDIServer to prepare the DVB CI CAM Controller"
                    " dev fd = %d "
                    " output_buffer = %p "
                    " output buffer_size = %d "
                    " input buffer = %p "
                    " input buffer_size = %d ",
                    p_this->m_dvbci_controller_fd,
                    p_this->m_p_demux_output_buffer,
                    p_this->m_demux_output_buffer_size,
                    p_this->m_p_chunk_input_buffer,
                    p_this->m_chunk_input_buffer_size);

            MS_ASSERT((p_this->m_demux_output_buffer_size % MSUTILS::Lcm(MS_USB_CAM_DEMUX_PACKET_SIZE, p_this->m_dvbci_chunk_start_alignment)) == 0);

            CDISERVER_DVBCI_CONTROLLER_Configure((p_this->m_p_item)->GetXconnection(),
                                                p_this->m_dvbci_controller_fd,
                                                ConfigureDVBCIControllerCallback,
                                                p_this->m_p_demux_output_buffer,
                                                p_this->m_demux_output_buffer_size,
                                                p_this->m_p_chunk_input_buffer,
                                                p_this->m_chunk_input_buffer_size,
                                                p_this);
            break;
        case E_JOB_OPERATION_UNDO:
            MS_ASSERT_ZERO("Undo of configure is not expected");
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

void USB_CAM_FILTER::ConfigureDVBCIControllerCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConfigureDVBCIControllerCallback");

    USB_CAM_FILTER  *p_this = (USB_CAM_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_CONFIGURED:
            if (p_data->ms_status != MS_STATUS_OK)
            {
                /* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
            }

            XDEBUG_TRACE1_0("job is done");
            (p_this->m_p_item)->JobDone(MS_JOB_ID_CONFIGURE_DVBCI_CONTROLLER,MS_STATUS_OK);
        break;

        default:
            MS_ASSERT_ZERO("Unown notification from CDI Server");
        break;
    }
}

void USB_CAM_FILTER::HandleRegisterForDVBCIControllerEventsJob( uint32_t        job_id,
                                                                JOB_OPERATION   operation,
                                                                void           *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO("HandleRegisterForDVBCIControllerEventsJob");
    int       real_dvbci_controller_fd;
    USB_CAM_FILTER *p_usb_cam = (USB_CAM_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_REGISTER_FOR_DVBCI_CONTROLLER_EVENTS);
    switch (operation)
    {
        case E_JOB_OPERATION_DO:
             /* Make initial registration for dvbci controller events */
            if (p_usb_cam->m_dvbci_controller_fd != -1)
            {
                /* translating the dvbci controller fd received from cdi proxy to real fd */
                if (MS_CDI_PROXY_GetRealFD(p_usb_cam->m_dvbci_controller_fd, &real_dvbci_controller_fd) == -1)
                {
                    (p_usb_cam->m_p_item)->JobDone(MS_JOB_ID_REGISTER_FOR_DVBCI_CONTROLLER_EVENTS, MS_STATUS_ERROR);
                    return;
                }

                p_usb_cam->m_register_dvbci_controller_events = XTRUE;
                EVENTMGR::RegisterEventNfyFunc(DVBCIControllerEventHandler,
                                                real_dvbci_controller_fd,
                                                MS_PORT_POLLPRI,
                                                -1,
                                                p_usb_cam,
                                                &p_usb_cam->m_dvbci_controller_event_reg_handle);

                (p_usb_cam->m_p_item)->JobDone(MS_JOB_ID_REGISTER_FOR_DVBCI_CONTROLLER_EVENTS, MS_STATUS_OK);
            }
            else
            {
                (p_usb_cam->m_p_item)->JobDone(MS_JOB_ID_REGISTER_FOR_DVBCI_CONTROLLER_EVENTS, MS_STATUS_ERROR);
            }
        break;
    case E_JOB_OPERATION_UNDO:
        p_usb_cam->m_register_dvbci_controller_events = XFALSE;

        /* Send unregister request to the event manager (unless we're unregistered!) */
        if (p_usb_cam->m_dvbci_controller_event_reg_handle == 0)
        {
            XDEBUG_WARN1_0("USB CAM is already unregistered to dvb ci controller events");
            (p_usb_cam->m_p_item)->JobUndone(MS_JOB_ID_REGISTER_FOR_DVBCI_CONTROLLER_EVENTS);
        }
        else
        {
            EVENTMGR::UnregisterEventNfyFunc(p_usb_cam->m_dvbci_controller_event_reg_handle);
            /* Mark we are unregistered */
            p_usb_cam->m_dvbci_controller_event_reg_handle = 0;
        }
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid operatino");
        break;
    }
}

void USB_CAM_FILTER::HandleRegisterDVBCIControllerInputProcessStartJob( uint32_t        job_id,
                                                                        JOB_OPERATION   operation,
                                                                        void    *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterDVBCIControllerInputProcessStartJob");
    USB_CAM_FILTER *p_usb_cam = (USB_CAM_FILTER*)p_user_data;
    FSM_DATA     data;

    MS_ASSERT(job_id == MS_JOB_ID_DVBCICONTROLLER_INPUT_PROCESS_ABORT);
    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            data.ms_status = MS_STATUS_OK;
            p_usb_cam->Fsm(E_FSM_EVENT_SET_START_STATE, &data);
            (p_usb_cam->m_p_item)->JobDone(MS_JOB_ID_DVBCICONTROLLER_INPUT_PROCESS_ABORT, MS_STATUS_OK);
            break;
        case E_JOB_OPERATION_UNDO:
            data.ms_status = MS_STATUS_OK;
            p_usb_cam->Fsm(E_FSM_EVENT_DVBCI_INPUT_ABORT, &data);
            //Update job undone after receiving INPUT_ABORT_FINISHED
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid operatino");
            break;
    }
}

void USB_CAM_FILTER::DVBCIControllerEventHandler(EVENTMGR_NFY_DATA data) {
    XDEBUG_DEFINE_FUNC_INFO("DVBCIControllerEventHandler");

    MS_STATUS    status = MS_STATUS_OK;
    USB_CAM_FILTER  *p_usb_cam = (USB_CAM_FILTER*)XNULL;
    FSM_DATA        fsm_data;

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
        XDEBUG_TRACE2_1("dvbci controller events = %d",data.data.event_occured_data.events);

        p_usb_cam = (USB_CAM_FILTER*)data.data.event_occured_data.p_user_data;

        /* mark that we are no longer registered at the event manager,
        as we are not going to re-register here immediately! so we should be
        aware of this state, in case we are requested to Unregister now. */
        p_usb_cam->m_dvbci_controller_event_reg_handle = 0;

        if (data.data.event_occured_data.fd == -1)
        {
            MS_XERR_AB(data.data.event_occured_data.fd != -1);
            XERR_RAISE(status,MS_STATUS_ERROR);
        }

        if ( p_usb_cam->m_register_dvbci_controller_events == XFALSE)
        {
            XDEBUG_TRACE1_0("USB CAM is unregistered to DVB CI events");
        }
        else
        {  /* DVB CI controller event occured */
            CDISERVER_DVBCI_CONTROLLER_GetEventsStatus((p_usb_cam->m_p_item)->GetXconnection(),
                                                        p_usb_cam->m_dvbci_controller_fd,
                                                        CDIServerCallback,
                                                        p_usb_cam);
        }
    }
    else
    {
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);

        p_usb_cam = (USB_CAM_FILTER*)data.data.registration_cancel_data.p_user_data;

        XDEBUG_TRACE1_0("usb cam filter canceled registration to dvbci controller events");

        (p_usb_cam->m_p_item)->JobUndone( MS_JOB_ID_REGISTER_FOR_DVBCI_CONTROLLER_EVENTS);
    }
    XDEBUG_EXIT_POINT:
    return;
}

/*!<
  \Description: CDI server callback function
  \Parameters:
  \- p_data: Pointer to CDI server notification data
  \Temporal Properties: Synchronous, Immediate
  \Returns: void
  \*---------------------------------------------------------------------------*/
void USB_CAM_FILTER::CDIServerCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CDIServerCallback");

    USB_CAM_FILTER     *p_this = (USB_CAM_FILTER *)p_data->p_user_data;
    FSM_DATA data;
    DVBCI_INPUT_CHUNK_PROCESSED_INFO dvbci_input_chunk_processed_info;
    DVBCI_OUTPUT_CHUNK_LIST_INFO dvbci_output_chunk_list;
    int real_dvbci_controller_fd;

    XDEBUG_TRACE3_0("IN");
    switch(p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_LIST_CHUNK_ADDED:
            XDEBUG_TRACE3_0("DVBCI_CONTROLLER_INPUT_CHUNK_LIST_CHUNK_ADDED");
            if (p_data->ms_status != MS_STATUS_OK)
            {
                /* We do not report errors on cancel jobs. */
                MS_ASSERT_ZERO("Error from CDIServer");
                data.ms_status = p_data->ms_status;
                p_this->Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR, &data);
            }
            break;
        case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_EVENTS_STATUS:
            /* Register for events again */
            if ((p_this->m_register_dvbci_controller_events == XTRUE) &&
                (p_this->m_dvbci_controller_event_reg_handle == 0))
            {
                XDEBUG_TRACE1_0("Registering again for dvbci events");
                /* translating the dvbci controller fd received from cdi proxy to real fd */
                if (MS_CDI_PROXY_GetRealFD(p_this->m_dvbci_controller_fd, &real_dvbci_controller_fd) == -1)
                {
                    MS_ASSERT_ZERO("Error from CDIProxy");
                    data.ms_status = MS_STATUS_ERROR;
                    p_this->Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR, &data);
                }

                EVENTMGR::RegisterEventNfyFunc(DVBCIControllerEventHandler,
                                                real_dvbci_controller_fd,
                                                MS_PORT_POLLPRI,
                                                -1,
                                                p_this,
                                                &p_this->m_dvbci_controller_event_reg_handle);
            }else{
                 XDEBUG_WARN1_0("Item Stopped or already Registered so not registering again");
            }

            switch(p_data->data.dvbci_event_status.type)
            {
                case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_LIST_COMPLETED:
                    XDEBUG_TRACE3_0("DVBCI_CONTROLLER_INPUT_CHUNK_LIST_COMPLETED");
                    if (p_data->ms_status != MS_STATUS_OK)
                    {
                        /* We do not report errors on cancel jobs. */
                        MS_ASSERT_ZERO("Error from CDIServer");
                        data.ms_status = p_data->ms_status;
                        p_this->Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR, &data);
                    }

                    memset(&dvbci_input_chunk_processed_info,0,sizeof(dvbci_input_chunk_processed_info));
                    dvbci_input_chunk_processed_info.no_of_bytes_processed = p_data->data.dvbci_event_status.dvbci_data.input_chunk_completed_status.no_of_bytes_processed;
                    data.ms_status = MS_STATUS_OK;
                    data.u.p_dvbci_input_chunk_processed_info = &dvbci_input_chunk_processed_info;
                    p_this->Fsm(E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED, &data);
                    break;
                case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_READY:
                    XDEBUG_TRACE3_0("DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_READY");
                    if (p_data->ms_status != MS_STATUS_OK)
                    {
                        /* We do not report errors on cancel jobs. */
                        MS_ASSERT_ZERO("Error from CDIServer");
                    }

                    memset(&dvbci_output_chunk_list,0,sizeof(dvbci_output_chunk_list));
                    dvbci_output_chunk_list.dvbci_chunklist_id = p_data->data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.chunkListID;
                    dvbci_output_chunk_list.num_chunks = p_data->data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.numChunks;

                    memcpy(dvbci_output_chunk_list.chunks,
                           p_data->data.dvbci_event_status.dvbci_data.output_chunk_status.chunk_list.chunks,
                           dvbci_output_chunk_list.num_chunks * sizeof(DVBCIChunkDescriptor));

                    data.ms_status = MS_STATUS_OK;
                    data.u.p_dvbci_output_chunk_list_info = &dvbci_output_chunk_list;
                    p_this->Fsm(E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY, &data);
                    break;
                case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED:
                    XDEBUG_TRACE3_0("DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED");
                    (p_this->m_p_item)->JobUndone(MS_JOB_ID_DVBCICONTROLLER_INPUT_PROCESS_ABORT);
                    break;
                default:
                    MS_ASSERT_ZERO("Invalid notification type from CDI Server");
                    break;
            }
            break;
        case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_RELEASED:
            XDEBUG_TRACE1_0("E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_OUTPUT_CHUNK_LIST_RELEASED");

            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Fail to release chunk from dvbci output");
                data.ms_status = p_data->ms_status;
                p_this->Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR, &data);
            }
            break;
        case E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_ABORT_RESP:
            XDEBUG_TRACE1_0("DVBCI_CONTROLLER_INPUT_CHUNK_ABORT_RESP");
            if (p_data->ms_status != MS_STATUS_OK)
            {
                MS_ASSERT_ZERO("Fail to abort chunk from dvbci input");
                data.ms_status = p_data->ms_status;
                p_this->Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR, &data);
            }
            else
            {
                if (p_data->data.dvbci_event_status.type ==
                    E_CDISERVER_NFY_TYPE_DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED){
                    XDEBUG_TRACE1_0("DVBCI_CONTROLLER_INPUT_CHUNK_STATUS_ABORTED");
                    (p_this->m_p_item)->JobUndone(MS_JOB_ID_DVBCICONTROLLER_INPUT_PROCESS_ABORT);
                }
            }
            break;
        default:
            MS_ASSERT_ZERO("Invalid notification type from CDI Server");
            break;
    }
}

void USB_CAM_FILTER::AddingChunkListCompleteCallback(CDISERVER_NFY_DATA *p_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddChunkToChunkInputCallback");

    USB_CAM_FILTER *p_this = (USB_CAM_FILTER*)p_data->p_user_data;
    FSM_DATA data;
    memset(&data,0,sizeof(data));

    switch (p_data->type)
    {
        case E_CDISERVER_NFY_TYPE_CHUNK_LIST_ADDED_TO_CHUNK_INPUT:
        /* make sure CDI did not return error status. Report otherwise. */
        if (p_data->ms_status != MS_STATUS_OK)
        {
            MS_ASSERT_ZERO("Error from CDIServer on adding chunkList to Q");
            data.ms_status = p_data->ms_status;
            p_this->Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR, &data);
        }
        break;

        default:
            MS_ASSERT_ZERO("Unknown notification from CDI Server");
            break;
    }
}

void USB_CAM_FILTER::ProcessDemuxOutputNextChunk(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info) {
    XDEBUG_DEFINE_FUNC_INFO("ProcessDemuxOutputNextChunk");
    uint32_t  base_id        = 0;
    int  num_chunklists_in_q = MS_USB_CAM_CALCULATE_DIFFERENCE_IN_Q(m_first_free_slot_in_ip_q,m_first_in_ip_q);

    /* we need to check that there is a free slot in the Q for the incoming chunk */
    if(num_chunklists_in_q < MS_USB_CAM_MAX_CHUNKLISTS_IN_QUEUE ){
        XDEBUG_TRACE1_1("Read needed info: %s", MSUTILS::HeaderPointersToString(&p_read_needed_info->header));

        /* build the chunk list info struct and pass to dvb ci input */
        m_input_chunklist_q[m_first_free_slot_in_ip_q].was_already_pushed = XFALSE;
        m_input_chunklist_q[m_first_free_slot_in_ip_q].ms_chunklist_id = m_next_ms_chunklist_id;
        /* calculate the base id for the chunks  */
        base_id = (m_input_chunklist_q[m_first_free_slot_in_ip_q].ms_chunklist_id) << 16u;
        if(p_read_needed_info->header.num_bytes != 0){
            m_input_chunklist_q[m_first_free_slot_in_ip_q].num_chunks = 1;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].bytes_in_chunklist = p_read_needed_info->header.num_bytes;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[0].chunkID = base_id ;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[0].command = DVBCICONTROLLER_CHUNKINPUT_CMD_DATA;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[0].ptr = p_read_needed_info->header.p_src;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[0].length = p_read_needed_info->header.num_bytes;
        }
        if(p_read_needed_info->header.num_bytes_aux != 0){
            m_input_chunklist_q[m_first_free_slot_in_ip_q].num_chunks = 2;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].bytes_in_chunklist += p_read_needed_info->header.num_bytes_aux;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[1].chunkID = base_id + 1;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[1].command = DVBCICONTROLLER_CHUNKINPUT_CMD_DATA;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[1].ptr = p_read_needed_info->header.p_src_aux;
            m_input_chunklist_q[m_first_free_slot_in_ip_q].chunks[1].length = p_read_needed_info->header.num_bytes_aux;
        }

        m_next_ms_chunklist_id = (m_next_ms_chunklist_id +1) % MS_USB_CAM_MAX_CHUNK_LIST_ID;
        /*increment num of elements in Q  */
        m_first_free_slot_in_ip_q = MS_USB_CAM_INCREMENT_INDEX_IN_Q(m_first_free_slot_in_ip_q);
    }
    else /*filter Q is full - droping chunklist  */
    {
        FSM_DATA        data;
        memset(&data,0,sizeof(data));
        XDEBUG_ERR1_1("Dropping chunk list, No free slot in MS DVBCI Input Q Size= %d", num_chunklists_in_q );
        /* @todo notify transfer complete/raise error*/
        data.ms_status = MS_STATUS_ERROR;
        Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR,&data);
    }
}

/**
 * @brief checks if the next unpushed chunklist can be pushed to dvbci input
 * @pre
 * @return true iff the chunklist can be pushed
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
bool USB_CAM_FILTER::CanPushDataToDVBCIInput() {
    XDEBUG_DEFINE_FUNC_INFO("CanPushDataToDVBCIInput");

    int     num_pushed_chunklists_in_q   = MS_USB_CAM_CALCULATE_DIFFERENCE_IN_Q(m_first_not_pushed_in_ip_q, m_first_in_ip_q);
    int     num_unpushed_chunklists_in_q = MS_USB_CAM_CALCULATE_DIFFERENCE_IN_Q(m_first_free_slot_in_ip_q,m_first_not_pushed_in_ip_q);
    bool    can_push =  ((num_pushed_chunklists_in_q < (int)m_max_chunks_in_dvbci_input_q) && (num_unpushed_chunklists_in_q >0));
    XDEBUG_TRACE1_7("can_push=%d m_max_chunks_in_dvbci_input_q=%d, m_first_in_ip_q=%d, m_first_not_pushed_in_ip_q=%d, m_first_free_slot_in_ip_q=%d , num pushed=%d , num_unpushed=%d",
            can_push,
            m_max_chunks_in_dvbci_input_q,
            m_first_in_ip_q,
            m_first_not_pushed_in_ip_q,
            m_first_free_slot_in_ip_q,
            num_pushed_chunklists_in_q,
            num_unpushed_chunklists_in_q);
    /*
      Need to check 2 things:
      1. chunk input Q is not full.
      2. there are chunklists in the filter Q that are wainting to be pushed.
    */
    return can_push;
}

void USB_CAM_FILTER::HandleWriteToDVBCIInPut(){
    XDEBUG_DEFINE_FUNC_INFO("HandleWriteToDVBCIInPut");
    XDEBUG_TRACE3_0("IN");

    while (CanPushDataToDVBCIInput()) {

        XDEBUG_TRACE1_2("about to add chunklist with ms chunkListid=%lu, from slot=%d",
                m_input_chunklist_q[m_first_not_pushed_in_ip_q].ms_chunklist_id,
                m_first_not_pushed_in_ip_q);

        if(m_input_chunklist_q[m_first_not_pushed_in_ip_q].was_already_pushed == XFALSE) {
            /* Ask cdi server to add the chunklist to the dvbci input Q  */
            CDISERVER_DVBCI_CONTROLLER_InputChunk_Add((this->m_p_item)->GetXconnection(),
                                                    m_dvbci_controller_fd,
                                                    m_input_chunklist_q[m_first_not_pushed_in_ip_q].ms_chunklist_id,
                                                    m_input_chunklist_q[m_first_not_pushed_in_ip_q].num_chunks,
                                                    m_input_chunklist_q[m_first_not_pushed_in_ip_q].chunks,
                                                    CDIServerCallback,
                                                    this);
            m_input_chunklist_q[m_first_not_pushed_in_ip_q].was_already_pushed = XTRUE;
            /*increment index  */
            m_first_not_pushed_in_ip_q = MS_USB_CAM_INCREMENT_INDEX_IN_Q(m_first_not_pushed_in_ip_q);
        }
    }
}

/**
 * @brief removes a chunklist from the DVBCI input data Q and updates filter data members
 * @pre
 *
 * @param i the index of the chunklist to remove
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void USB_CAM_FILTER::RemoveChunklistFromIPQueue(_in_ DVBCI_INPUT_CHUNKLIST_INFO* p_chunklist_entry,
                          _out_ uint32_t* p_chunklist_id) {
    XDEBUG_DEFINE_FUNC_INFO("RemoveChunklistFromIPQueue");

    *p_chunklist_id = p_chunklist_entry->ms_chunklist_id;

    /* delete the entry in the Q */
    memset(p_chunklist_entry,0,sizeof(DVBCI_INPUT_CHUNKLIST_INFO));
    /*update filter members */
    m_first_in_ip_q = MS_USB_CAM_INCREMENT_INDEX_IN_Q(m_first_in_ip_q);
}

void USB_CAM_FILTER::ProcessDVBCIInputChunkComplete(uint32_t  no_of_bytes_processed) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessDVBCIInputChunkComplete");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    uint32_t    chunklist_ids;
    int i = m_first_in_ip_q;
    MS_STATUS  ms_status = MS_STATUS_OK;

    if (no_of_bytes_processed > 0) {
        data_was_read_info.processing_done = XTRUE;
    }
    else {
        data_was_read_info.processing_done = XFALSE;
        XDEBUG_WARN1_1("no_of_bytes_processed = %d so processing_done = XFALSE", no_of_bytes_processed);
    }

    if (m_input_chunklist_q[i].bytes_in_chunklist == no_of_bytes_processed) {
        RemoveChunklistFromIPQueue(&m_input_chunklist_q[i],&chunklist_ids);
        XDEBUG_TRACE1_1("processed chunklist_ids = %d",chunklist_ids);
    }
    else {
        XDEBUG_ERR1_0("bytes processed are not same as bytes in first chunklist ");
    }

    data_was_read_info.bytes_read = no_of_bytes_processed;
    /* notify src that read was done */
    m_p_attached_src->DataWasRead(this, ms_status, &data_was_read_info);
    return ;
}

void USB_CAM_FILTER::ProcessDVBCIOuputChunkListReady( DVBCI_OUTPUT_CHUNK_LIST_INFO *chunklist_info) {
    XDEBUG_DEFINE_FUNC_INFO("ProcessDVBCIOuputChunkListReady");
    int  num_chunklists_in_q = MS_USB_CAM_CALCULATE_DIFFERENCE_IN_Q(m_first_free_slot_in_op_q,m_first_in_op_q);
    DVBCIChunkDescriptor *chunk_array;

    /* we need to check that there is a free slot in the Q for the incoming chunk */
    if( num_chunklists_in_q < MS_USB_CAM_MAX_CHUNKLISTS_IN_QUEUE ) {
        XDEBUG_TRACE1_2("about to add dvbci chunkList id = %d to slot number = %d in the MS DVBCI OutPut Q",
        chunklist_info->dvbci_chunklist_id, m_first_free_slot_in_op_q);

        /* fill chunklist info   */
        m_output_chunklist_q[m_first_free_slot_in_op_q].dvbci_chunklist_id = chunklist_info->dvbci_chunklist_id;
        m_output_chunklist_q[m_first_free_slot_in_op_q].num_chunks = chunklist_info->num_chunks;
        m_output_chunklist_q[m_first_free_slot_in_op_q].was_already_pushed = XFALSE;

        chunk_array = m_output_chunklist_q[m_first_free_slot_in_op_q].chunks;
        for(int i=0U; i < chunklist_info->num_chunks; ++i)
        {
            chunk_array[i].chunkID = chunklist_info->chunks[i].chunkID;
            chunk_array[i].command = chunklist_info->chunks[i].command;
            chunk_array[i].length  = chunklist_info->chunks[i].length;
            chunk_array[i].ptr     = chunklist_info->chunks[i].ptr;
        }

        /*increment num of elements in Q  */
        m_first_free_slot_in_op_q = MS_USB_CAM_INCREMENT_INDEX_IN_Q(m_first_free_slot_in_op_q);
    }
    else /*filter Q is full - droping chunklist  */
    {
        FSM_DATA        data;
        memset(&data,0,sizeof(data));
        XDEBUG_ERR1_1("Dropping chunk list, No free slot in MS DVBCI Output Q Size= %d", num_chunklists_in_q );
        /* @todo notify transfer complete/raise error*/
        data.ms_status = MS_STATUS_ERROR;
        Fsm(E_FSM_EVENT_DVBCI_FATAL_ERROR,&data);
    }
}

/**
 * @brief checks if the next unpushed chunklist can be pushed to chunk input
 * @pre
 * @return true iff the chunklist can be pushed
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
bool USB_CAM_FILTER::CanPushDataToDemuxChunkInput() {
    XDEBUG_DEFINE_FUNC_INFO("CanPushDataToDemuxChunkInput");

    int     num_pushed_chunklists_in_q   = MS_USB_CAM_CALCULATE_DIFFERENCE_IN_Q(m_first_not_pushed_in_op_q, m_first_in_op_q);
    int     num_unpushed_chunklists_in_q = MS_USB_CAM_CALCULATE_DIFFERENCE_IN_Q(m_first_free_slot_in_op_q,m_first_not_pushed_in_op_q);
    bool    can_push = ((num_pushed_chunklists_in_q < (int)m_max_chunks_in_chunk_input_q)&&(num_unpushed_chunklists_in_q >0));
    XDEBUG_TRACE1_7("can_push=%d m_max_chunks_in_chunk_input_q=%d, m_first_in_ip_q=%d, m_first_not_pushed_in_ip_q=%d, m_first_free_slot_in_ip_q=%d , num pushed=%d , num_unpushed=%d",
            can_push,
            m_max_chunks_in_chunk_input_q,
            m_first_in_op_q,
            m_first_not_pushed_in_op_q,
            m_first_free_slot_in_op_q,
            num_pushed_chunklists_in_q,
            num_unpushed_chunklists_in_q);
    /*
      Need to check 2 things:
      1. chunk input Q is not full.
      2. there are chunklists in the filter Q that are wainting to be pushed.
    */
    return can_push;
}

void USB_CAM_FILTER::PushChunkListsToChunkInputIfPossible() {
    XDEBUG_DEFINE_FUNC_INFO("PushChunkListsToChunkInputIfPossible");

    XDEBUG_TRACE3_0("IN");

    while(CanPushDataToDemuxChunkInput())
    {
        XDEBUG_TRACE1_2("about to add chunklist with ms id=%lu, from slot=%d",
                m_output_chunklist_q[m_first_not_pushed_in_op_q].dvbci_chunklist_id,
                m_first_not_pushed_in_op_q);
        /*sanity check  */
        MS_ASSERT(m_output_chunklist_q[m_first_not_pushed_in_op_q].was_already_pushed == XFALSE);
        /*ask cdi server to add the chunklist to the chunk input Q  */
        CDISERVER_AddChunkListToChunkInput(m_chunk_input_fd,
                            m_output_chunklist_q[m_first_not_pushed_in_op_q].dvbci_chunklist_id,
                            m_output_chunklist_q[m_first_not_pushed_in_op_q].num_chunks,
                            (DemuxChunkDescriptorEx*)m_output_chunklist_q[m_first_not_pushed_in_op_q].chunks,
                            AddingChunkListCompleteCallback,
                            this);
        m_output_chunklist_q[m_first_not_pushed_in_op_q].was_already_pushed = XTRUE;
        /*increment index  */
        m_first_not_pushed_in_op_q = MS_USB_CAM_INCREMENT_INDEX_IN_Q(m_first_not_pushed_in_op_q);
    }
}

/**
 * @brief removes a chunklist from the DVBCI output data Q and updates filter data members
 * @pre
 *
 * @param i the index of the chunklist to remove
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
void USB_CAM_FILTER::RemoveChunklistFromOPQueue(_in_ DVBCI_OUTPUT_CHUNK_LIST_INFO* p_chunklist_entry,
                          _out_ uint32_t* p_chunklist_id) {
    XDEBUG_DEFINE_FUNC_INFO("RemoveChunklistFromOPQueue");

    *p_chunklist_id = p_chunklist_entry->dvbci_chunklist_id;

    /* delete the entry in the Q */
    memset(p_chunklist_entry,0,sizeof(DVBCI_OUTPUT_CHUNK_LIST_INFO));
    /*update filter members */
    m_first_in_op_q = MS_USB_CAM_INCREMENT_INDEX_IN_Q(m_first_in_op_q);
}

void USB_CAM_FILTER::HandleReleaseOfDVBCIOutputChunk(uint32_t last_completed_chunk_id) {
    XDEBUG_DEFINE_FUNC_INFO("HandleReleaseOfDVBCIOutputChunk");
    XDEBUG_TRACE3_0("IN");
    int         i            = m_first_in_op_q;
    int         chunklistId_index = m_first_in_op_q;
    int         chunkId_index = 0;
    uint32_t    last_complete_chunklist_id = last_completed_chunk_id;
    uint32_t    num_chunklists_to_release  = 0;
    uint32_t    release_chunklist_ids[MS_USB_CAM_CHUNKLIST_QUEUE_SIZE];
    XBOOL found = XFALSE;

    //find chunklist Id from last completed ChunkId
    for ( chunklistId_index; chunklistId_index <  MS_USB_CAM_CHUNKLIST_QUEUE_SIZE ; chunklistId_index++ ) {
        for ( chunkId_index; chunkId_index < m_output_chunklist_q[chunklistId_index].num_chunks; chunkId_index++ ) {
            if ( m_output_chunklist_q[chunklistId_index].chunks[chunkId_index].chunkID == last_completed_chunk_id){
                last_complete_chunklist_id = m_output_chunklist_q[chunklistId_index].dvbci_chunklist_id;
                found = XTRUE;
                break;
            }
        }
        if (found == XTRUE){
            break;
        }
    }

    XDEBUG_TRACE1_4("Release: last completed chunk id = %d and respective chunklist id = %lu m_first_in_op_q(i) = %d ,found = % d ",
                    last_completed_chunk_id, last_complete_chunklist_id ,m_first_in_op_q, found);
    /*
      if we get the same chunk id for the second time we dont have to do nothing,
      on the first time the m_last_completed_chunk_id is initialized to invalid chunklist id so
      it works
     */
    if (m_last_completed_chunk_id != last_completed_chunk_id) {
        m_last_completed_chunk_id = last_completed_chunk_id;

        /* Go over the Q from the first chunk to the chunk that corresponds to the chunklist we got and add to array*/
        while(m_output_chunklist_q[i].dvbci_chunklist_id != last_complete_chunklist_id)
        {
            RemoveChunklistFromOPQueue(&m_output_chunklist_q[i], &release_chunklist_ids[num_chunklists_to_release]);
            ++num_chunklists_to_release;
            /*increment index  */
            i = MS_USB_CAM_INCREMENT_INDEX_IN_Q(i);
        }
        /*
          now i points to the chunklist that contains the last completed chunk
          and we can check if this chunk is the last in this chunk list.
        */
        if (m_output_chunklist_q[i].was_already_pushed == XTRUE) {
            if(m_output_chunklist_q[i].chunks[m_output_chunklist_q[i].num_chunks-1].chunkID == last_completed_chunk_id) {
                CDISERVER_DVBCI_CONTROLLER_OutputChunkList_Release((this->m_p_item)->GetXconnection(),
                                                                    m_dvbci_controller_fd,
                                                                    m_output_chunklist_q[i].dvbci_chunklist_id,
                                                                    m_output_chunklist_q[i].num_chunks,
                                                                    m_output_chunklist_q[i].chunks,
                                                                    CDIServerCallback,
                                                                    this);
                RemoveChunklistFromOPQueue(&m_output_chunklist_q[i], &release_chunklist_ids[num_chunklists_to_release]);
                XDEBUG_TRACE1_2("chunkListID released = %d at index = %d",release_chunklist_ids[num_chunklists_to_release],i);
                ++num_chunklists_to_release;
            }
        }
        else
        {
             XDEBUG_ERR1_0("This chunklist is not pushed yet");
        }
    }
    else
    {
        XDEBUG_TRACE1_0("Got the same chunk id - ignoring.");
    }
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
/**
 * @brief
 * @pre
 *
 * @param event
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
const char *USB_CAM_FILTER::USBCAMEventToString(USB_CAM_FSM_EVENT_TYPE event) {
    XDEBUG_DEFINE_FUNC_INFO("USBCAMEventToString");
    switch(event)
    {
        case E_FSM_EVENT_TYPE_INVALID:
            return "E_FSM_EVENT_TYPE_INVALID";
        case E_FSM_EVENT_SET_START_STATE:
            return "E_FSM_EVENT_SET_START_STATE";
        case E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK:
            return "E_FSM_EVENT_DEMUX_OUTPUT_NEXT_CHUNK";
        case E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED:
            return "E_FSM_EVENT_DVBCI_INPUT_CHUNK_LIST_COMPLETED";
        case E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY:
            return "E_FSM_EVENT_DVBCI_OUTPUT_CHUNK_LIST_READY";
        case E_FSM_EVENT_DEMUX_CHUNK_INPUT_CHUNK_COMPLETE:
            return "E_FSM_EVENT_DEMUX_CHUNK_INPUT_CHUNK_COMPLETE";
        case E_FSM_EVENT_DVBCI_INPUT_ABORT:
            return "E_FSM_EVENT_DVBCI_INPUT_ABORT";
        case E_FSM_EVENT_DVBCI_FATAL_ERROR:
            return "E_FSM_EVENT_DVBCI_FATAL_ERROR";
        case E_FSM_EVENT_TYPE_LAST:
            return "E_FSM_EVENT_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid USB CAM event to print");
    return "Illegal USB CAM event";
}
/**
 * @brief
 * @pre
 *
 * @param state
 *
 * @return
 *
 * @temporal synchronous/asynchronous, immediate/long
 * @sa
 */
const char *USB_CAM_FILTER::USBCAMStateToString(USB_CAM_FSM_STATE_TYPE state) {
    XDEBUG_DEFINE_FUNC_INFO("USBCAMStateToString");
    switch(state)
    {
        case E_FSM_STATE_USB_CAM_TYPE_INVALID:
            return "E_FSM_STATE_USB_CAM_TYPE_INVALID";
        case E_FSM_STATE_USB_CAM_TYPE_STARTED:
            return "E_FSM_STATE_USB_CAM_TYPE_STARTED";
        case E_FSM_STATE_USB_CAM_TYPE_DATA_IN_PROCESS:
            return "E_FSM_STATE_USB_CAM_TYPE_DATA_IN_PROCESS";
        case E_FSM_STATE_USB_CAM_TYPE_STOPPED:
            return "E_FSM_STATE_USB_CAM_TYPE_STOPPED";
        case E_FSM_STATE_USB_CAM_TYPE_LAST:
            return "E_FSM_STATE_USB_CAM_TYPE_LAST";
        case E_FSM_STATE_USB_CAM_TYPE_ERROR:
            return "E_FSM_STATE_USB_CAM_TYPE_ERROR";
    }
    MS_ASSERT_ZERO("Invalid USB CAM state to print");
    return "Illegal USB CAM state";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */