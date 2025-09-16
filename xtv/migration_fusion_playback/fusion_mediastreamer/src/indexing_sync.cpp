/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
 */

/** @addtogroup indexing_sync indexing_sync
 * @{
 */
/**
 * 
 * @file   indexing_sync.cpp
 * @author Shali Mor
 * @date   Tue Nov  1 16:50:13 2011
 * 
 * @brief  Syncing between MDI and MS on the first & last packet to record when record is joing live to net chain.
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/indexing_sync.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
extern "C" {
    /* external include files */
#include <string.h>
#include <stddef.h>
    /* internal includes */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "mdi_server.h"
#include "graphs.h" 
}
#include "ms_common.hpp"
#include "ms_utils.hpp" /* for xi64 prints */
#include "item_mgr.hpp"
#include "item.hpp"
#include "indexing_sync.hpp"

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_INDEXING_SYNC_FILE_ID, "INDEXING_SYNC");

/* maximum acceptable diff in packet from coordinate packet which is acceptable at eof*/
#define MAX_ACCEPTABLE_COORDINATE_PACKET_DIFF 1000

/* maximum time we are willing to wait from getting the cb from mdi, and getting the coordinate packet from remux before giving up on it */
#define MAX_WAITING_LAST_PACKET_TIME_IN_MS 1000
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/** 
 * @brief Initialize the filter. and register job handlers
 * @return MS_STATUS_OK.
 * @temporal synchronous, immediate
 */

MS_STATUS INDEXING_SYNC_FILTER::Init(void) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INDEXING_SYNC_Init");

    XDEBUG_TRACE2_0("IN");
    /* register job handlers */
    ITEM::RegisterFilterJobHandler(
            MS_JOB_ID_MDI_COORDINATE_FIRST_PACKET,
            E_MS_FILTER_TYPE_INDEXING_SYNC,
            HandleMdiCoordinateFirstPacketJob);

    ITEM::RegisterFilterJobHandler(
            MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET,
            E_MS_FILTER_TYPE_INDEXING_SYNC,
            HandleWriteLastCoordinateMDIPacketJob);

    ITEM::RegisterFilterJobHandler(
            MS_JOB_ID_WAIT_TILL_LAST_PACKET_WRITTEN,
            E_MS_FILTER_TYPE_INDEXING_SYNC,
            HandleWaitTillLastPacketWrittenJob);


    return MS_STATUS_OK;

}

/*===========================================================================*/
/** 
 * @brief Terminate , do nothing.
 * @temporal synchronous, immediate
 */

void INDEXING_SYNC_FILTER::Term(void) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INDEXING_SYNC_Term");
    XDEBUG_TRACE1_0("INDEXING_SYNC terminates ");
}

/*===========================================================================*/
/** 
 * @brief declare memory. currnelty no addtional memory required. 
 * @param num_instances instances of this filter throughout the chains. 
 * @return MS STATUS. 
 * 
 * @temporal synchronous, long 
 */

MS_STATUS INDEXING_SYNC_FILTER::DeclareMemory(int num_instances) {
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/

/** 
 * @brief Constructor. initialize state , filter type and item member. 
 * @param p_item Item owning this chain.
 * 
 * @temporal synchronous, immediate
 */
INDEXING_SYNC_FILTER::INDEXING_SYNC_FILTER(_in_ ITEM *p_item) :
MS_FILTER(p_item) {
    XDEBUG_DEFINE_FUNC_INFO("INDEXING_SYNC_Construct");

    XDEBUG_TRACE3_1("IN this= %p\n", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_INDEXING_SYNC;

    /* save pointer to item */
    m_p_item = p_item;
    m_state = E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST;
    m_jump_interval_packet = 0;

    /* construct the needed timer */
    m_wait_coordinated_last_packet_timer.Construct(
            WaitCoordinateLastPacketTimerTick,
            this);

    m_last_packet_was_written = false;
    m_should_notify_last_packet_was_written = false;

    m_waiting_dwr_till_eof = 0;
    m_stalled_read.should_consume_all_data = XFALSE;
    m_p_attached_dest = (MS_DEST_PUSH*) XNULL;
    m_p_attached_src = (MS_SRC_PUSH*) XNULL;
}

/*===========================================================================*/
INDEXING_SYNC_FILTER::~INDEXING_SYNC_FILTER() {
    XDEBUG_DEFINE_FUNC_INFO("INDEXING_SYNC_Destruct");
    XDEBUG_TRACE3_1("this= %p\n", this);

    /* destruct the timers (if needed, cancel it first) */
    if (m_wait_coordinated_last_packet_timer.IsSet()) {
        XDEBUG_TRACE1_0("timer is still set, how come we didn't cancel it? ");
        m_wait_coordinated_last_packet_timer.Cancel();
    }
    m_wait_coordinated_last_packet_timer.~TIMER();

}

/**************************   PRIVATE FUNCS       ****************************/

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::AttachFilter(_in_ ITEM *p_item,
        _in_ ATTACH_FILTER_TYPE type,
        _in_ void *p_other) {
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) {
        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*) p_other;
            p_other_filter->AttachFilter(p_item,
                    E_ATTACH_SOURCE_PUSH,
                    (MS_SRC_PUSH*)this);
            break;
        case E_ATTACH_DEST_PUSH:
            p_other_dest_push = (MS_DEST_PUSH*) p_other;
            p_other_dest_push->AttachSource(p_item,
                    this);
            break;
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*) p_other;
            p_other_filter->AttachFilter(p_item,
                    E_ATTACH_DEST_PUSH,
                    (MS_DEST_PUSH*)this);
            break;
        case E_ATTACH_SOURCE_PUSH:
            p_other_src_push = (MS_SRC_PUSH*) p_other;
            p_other_src_push->AttachDest(p_item,
                    this);
            break;

        case E_ATTACH_SOURCE_PULL:
        case E_ATTACH_DEST_PULL:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}

/*===========================================================================*/
void INDEXING_SYNC_FILTER::DetachFilter(_in_ ITEM *p_item,
        _in_ ATTACH_FILTER_TYPE type) {
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type) {
        case E_ATTACH_DEST_FILTER:
            DetachDest(p_item);
            break;
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;

        case E_ATTACH_SOURCE_PULL:
        case E_ATTACH_DEST_PULL:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("invalid detach filter type");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *INDEXING_SYNC_FILTER::GetSource(_in_ ITEM *p_item) {
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *INDEXING_SYNC_FILTER::GetDest(ITEM *p_item) {
    /* XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); */

    /* XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); */
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::Command(_in_ CMD *p_cmd) {
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
            (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type) {
        case E_CMD_TYPE_SOURCE:
            Command(NULL, &p_cmd->data.src_cmd);
            break;
        case E_CMD_TYPE_DEST:
            Command(NULL, &p_cmd->data.dest_cmd);
            break;
        case E_CMD_TYPE_INVALID:
        case E_CMD_TYPE_LAST:
            MS_ASSERT_ZERO("unknown command type");
            break;
    }
    return;
}


/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::AttachDest(_in_ ITEM *p_item,
        _in_ MS_DEST_PUSH *p_attached_dest) {
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
            "p_attached_dest= 0x%x\n", this, p_item,
            p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::DetachDest(_in_ ITEM *p_item) {
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x\n", p_src_push,
            p_item);

    m_p_attached_dest = (MS_DEST_PUSH*) XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *INDEXING_SYNC_FILTER::SrcPushCast2Filter() {
    return this;
}

/*---------------------------------------------------------------------------*/
MS_SRC_PUSH *INDEXING_SYNC_FILTER::SrcPushCast2SrcPush() {
    return (MS_SRC_PUSH *)this;
}

/*---------------------------------------------------------------------------*/

void INDEXING_SYNC_FILTER::Command(_in_ MS_DEST_PUSH *p_caller,
        _in_ const SRC_CMD *p_command) {
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
            "p_command->tag = %d\n",
            this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
            (p_command->tag < E_SRC_CMD_LAST_TAG));


    /* first of all, pass commands on to source  */
    m_p_attached_src->Command(this, p_command);

    switch (p_command->tag) {
        case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:

            /* save jump interval for latter use */
            /* assuming that quantum_size_bytes in align to packet size */
            m_jump_interval_packet = p_command->data.read_requirements_info.quantum_size_bytes / MPEG_PACKET_SIZE;

            /* 
               this command pass during the run graph, and it is prerequisite to the coordingate job
               (as we need to have the jump interval)
               use it to reset the state machine to inital state to support stop-free-prepare-run sequence
             */
            FsmChangeState(E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST);
            break;
        case E_SRC_CMD_FRAME_PROCESSED_TAG:
        case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
        case E_SRC_CMD_SET_POSITION_TAG:
        case E_SRC_CMD_FILE_READY:
        case E_SRC_CMD_FRAME_DECODED:
            break;

        case E_SRC_CMD_REMUX_RESET:
        case E_SRC_CMD_HIT_ME:
        case E_SRC_CMD_UNDEF_TAG:
        case E_SRC_CMD_LAST_TAG:
            /* all the rest should not occur */
            MS_ASSERT_ZERO("unexpected command");
            break;
        default:
            if (NULL != m_p_attached_src) {
                XDEBUG_TRACE1_1("passing command (%d) to src", p_command->tag);
                m_p_attached_src->Command(this, p_command);
            }
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::QueryProp(_in_ MS_DEST_PUSH *p_caller,
        _in_ SRC_PUSH_QUERY *p_query) {
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
            (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch (p_query->tag) {
        case E_SRC_PUSH_QUERY_TAG_BUFFER:
        case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
            /* passing on to source */
            m_p_attached_src->QueryProp(this, p_query);
            break;

        case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
        case E_SRC_PUSH_QUERY_TAG_INVALID:
        case E_SRC_PUSH_QUERY_TAG_LAST:
            /*
             * Invalid query
             */
            MS_ASSERT_ZERO("Invalid query in INDEXING_SYNC");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
        _in_ XULONG num_bytes) {
    /* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::DataWasRead(_in_ MS_DEST_PUSH *p_caller,
        _in_ MS_STATUS ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info) {

    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    INDEXING_SYNC_EVENT event;
    XDEBUG_TRACE3_0("IN");

    event.tag = E_INDEXING_SYNC_EVENT_TAG_DATA_WAS_READ;
    event.data.dwr_info.ms_status = ms_status;
    /* NOTE: copying the data was read info as it is not const */

    if (ms_status == MS_STATUS_OK) {
        event.data.dwr_info.info = *p_info;
    }

    Fsm(&event);
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::EmptyBuffersDone(_in_ MS_DEST_PUSH *p_caller,
        _in_ MS_STATUS ms_status) {
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersDone");
    XDEBUG_TRACE3_0("");

    /* send event up stream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::AttachSource(_in_ ITEM *p_item,
        _in_ MS_SRC_PUSH *p_attached_src) {
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
            " p_attached_src= 0x%x\n", this, p_item,
            p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::DetachSource(_in_ ITEM *p_item) {
    m_p_attached_src = (MS_SRC_PUSH*) XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *INDEXING_SYNC_FILTER::DestPushCast2Filter() {
    return this;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::Command(_in_ MS_SRC_PUSH *p_caller,
        _in_ const DEST_CMD *p_command) {
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");
    INDEXING_SYNC_EVENT event;

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
            (p_command->tag < E_DEST_CMD_LAST_TAG));

    /*
      first pass the command ownwards 
       better to do this before handling the command so that 
       we will not get events related to the status before the command
       after we chagned our status
     */
    m_p_attached_dest->Command(this, p_command);

    switch (p_command->tag) {
        case E_DEST_CMD_SET_SPEED_TAG:
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
        case E_DEST_CMD_SEND_PMT_DATA:
        case E_DEST_CMD_STEP_IFRAME:
        case E_DEST_CMD_STREAMING_MODE:
            MS_ASSERT_ZERO("Not supported");
            break;

        case E_DEST_CMD_SEEK_WRITE_TAG:
        case E_DEST_CMD_UPDATE_FILE_TAG:
        case E_DEST_CMD_UPDATE_BUFFER_INFO:
        case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
            break;

        case E_DEST_CMD_ERROR_NOTIFICATION:
            event.tag = E_INDEXING_SYNC_EVENT_TAG_ERROR_CMD;
            /* should pass the error itself, or we don't realy care about error type?*/
            Fsm(&event);
            break;

        case E_DEST_CMD_UNDEF_TAG:
        case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("Unexpected Command");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::QueryProp(_in_ MS_SRC_PUSH *p_caller,
        _in_ DEST_QUERY *p_query) {
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
            (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    /* pass on to destination */
    m_p_attached_dest->QueryProp(this, p_query);
    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::ReadNeeded(_in_ MS_SRC_PUSH *p_caller,
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info) {
    XDEBUG_DEFINE_FUNC_INFO("ReadNeeded");
    XDEBUG_TRACE3_0("");
    INDEXING_SYNC_EVENT event;
    event.tag = E_INDEXING_SYNC_EVENT_TAG_READ_NEEDED;
    event.data.p_read_needed = p_info;
    Fsm(&event);

    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH *p_caller) {
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH *p_caller) {
    XDEBUG_DEFINE_FUNC_INFO("CancelReadNeeded");

    XDEBUG_TRACE3_0("IN");
    INDEXING_SYNC_EVENT event;
    event.tag = E_INDEXING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED;

    /*@todo */
    /* if we have received cancelation, it means that we have received 
       at least one RN request. however, we could be waiting for MDI to return
       from negotiation. thus, we need to move to another state of wait_mdi_canceled...*/
    Fsm(&event);
}



/*---------------------------------------------------------------------------*/

void INDEXING_SYNC_FILTER::HandleMdiCoordinateFirstPacketJob(uint32_t job_id,
        JOB_OPERATION operation,
        void *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_MDI_COORDINATE_FIRST_PACKET job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_MDI_COORDINATE_FIRST_PACKET
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \- @note : these 2 job handler can't be unify into one, as they need to be in differnet location in the run graph
  \*---------------------------------------------------------------------------*/ {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleMdiCoordinateFirstPacketJob");
    INDEXING_SYNC_FILTER *p_indexing_filter = (INDEXING_SYNC_FILTER*) p_user_data;
    INDEXING_SYNC_EVENT event;

    XDEBUG_TRACE3_0("");

    MS_ASSERT(job_id == MS_JOB_ID_MDI_COORDINATE_FIRST_PACKET);

    switch (operation) {
        case E_JOB_OPERATION_DO:
            event.tag = E_INDEXING_SYNC_EVENT_TAG_COORDINATE_FIRST_PACKET;
            p_indexing_filter->Fsm(&event);
            break;
        case E_JOB_OPERATION_UNDO:
            MS_ASSERT_ZERO("This job does not require undo");
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*---------------------------------------------------------------------------*/

void INDEXING_SYNC_FILTER::HandleWriteLastCoordinateMDIPacketJob(uint32_t job_id,
        JOB_OPERATION operation,
        void *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \- @note : these 2 job handler can't be unify into one, as they need to be in differnet location in the run graph
  \*---------------------------------------------------------------------------*/ {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleWriteLastCoordinateMDIPacketJob");
    INDEXING_SYNC_FILTER *p_indexing_filter = (INDEXING_SYNC_FILTER*) p_user_data;
    INDEXING_SYNC_EVENT event;

    XDEBUG_TRACE3_0("");

    MS_ASSERT(job_id == MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET);

    switch (operation) {
        case E_JOB_OPERATION_DO:
            MS_ASSERT_ZERO("This job does not require do");
            break;
        case E_JOB_OPERATION_UNDO:
            event.tag = E_INDEXING_SYNC_EVENT_TAG_COORDINATE_LAST_PACKET;
            p_indexing_filter->Fsm(&event);
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}



/*---------------------------------------------------------------------------*/

void INDEXING_SYNC_FILTER::HandleWaitTillLastPacketWrittenJob(uint32_t job_id,
        JOB_OPERATION operation,
        void *p_user_data) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleWaitTillLastPacketWrittenJob");
    INDEXING_SYNC_FILTER *p_indexing_filter = (INDEXING_SYNC_FILTER*) p_user_data;

    XDEBUG_TRACE3_0("");

    MS_ASSERT(job_id == MS_JOB_ID_WAIT_TILL_LAST_PACKET_WRITTEN);

    switch (operation) {
        case E_JOB_OPERATION_DO:
            MS_ASSERT_ZERO("This job does not require do");
            break;
        case E_JOB_OPERATION_UNDO:
            if ((p_indexing_filter->m_last_packet_was_written) ||
                    (p_indexing_filter->m_state != E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET)) {
                p_indexing_filter->m_p_item->JobUndone(
                        (uint32_t) MS_JOB_ID_WAIT_TILL_LAST_PACKET_WRITTEN);
                p_indexing_filter->m_last_packet_was_written = false;
            } else {
                XDEBUG_TRACE1_0("setting timer");
                p_indexing_filter->m_wait_coordinated_last_packet_timer.Set(MAX_WAITING_LAST_PACKET_TIME_IN_MS);

                p_indexing_filter->m_should_notify_last_packet_was_written = true;
            }
            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::FsmChangeState(_in_ INDEXING_SYNC_STATE new_state) {
    XDEBUG_DEFINE_FUNC_INFO("FsmChangeState");
    XDEBUG_TRACE1_2("from %s, to %s",
            StateToString(m_state),
            StateToString(new_state));
    m_state = new_state;
    return;
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::Fsm(_in_ INDEXING_SYNC_EVENT *p_event) {
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    /* sanity check */
    MS_ASSERT((m_state > E_INDEXING_SYNC_STATE_INVALID) &&
            (m_state < E_INDEXING_SYNC_STATE_LAST));
    MS_ASSERT((p_event->tag > E_INDEXING_SYNC_EVENT_TAG_INVALID) &&
            (p_event->tag < E_INDEXING_SYNC_EVENT_TAG_LAST));

    /*@tbd change to trace 2 after we'll see everything is working.*/
    XDEBUG_TRACE1_3("IN this= %#x received event %s at state %s.",
            this,
            EventToString(p_event->tag),
            StateToString(m_state));
    /* dispatch to the correct handler */
    switch (p_event->tag) {
        case E_INDEXING_SYNC_EVENT_TAG_COORDINATE_FIRST_PACKET:
            HandleCoordinateFirstPacketEvent();
            break;
        case E_INDEXING_SYNC_EVENT_TAG_COORDINATE_LAST_PACKET:
            HandleCoordinateLastPacketEvent();
            break;
        case E_INDEXING_SYNC_EVENT_TAG_READ_NEEDED:
            HandleReadNeededEvent(p_event->data.p_read_needed);
            break;
        case E_INDEXING_SYNC_EVENT_TAG_DATA_WAS_READ:
            HandleDataWasReadEvent(&(p_event->data.dwr_info));
            break;
        case E_INDEXING_SYNC_EVENT_TAG_MDI_CLBK_RECEIVED:
            HandleMDICbkArrived(&(p_event->data.mdi_clbk_info.synced_packet),
                    p_event->data.mdi_clbk_info.ms_meta_status);
            break;
        case E_INDEXING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED:
            HandleCancelReadNeededEvent();
            break;
        case E_INDEXING_SYNC_EVENT_TAG_ERROR_CMD:
            HandleErrorCmdEvent();
            break;
        case E_INDEXING_SYNC_EVENT_TAG_INVALID:
        case E_INDEXING_SYNC_EVENT_TAG_LAST:
            XDEBUG_ASSERT_ZERO("received unexpected event");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::HandleCoordinateFirstPacketEvent() {
    XDEBUG_DEFINE_FUNC_INFO("HandleCoordinateFirstPacketEvent");
    SRC_PUSH_QUERY query;
    ITEM_VARIABLE item_var;
    XDEBUG_TRACE3_0("");
    /* get MD context from item */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    switch (m_state) {
        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
            /* coordinate on the first packet with MDI. for that :
               1. save m_jump_interval_packet - when we got the command (already done)
               1. Query src filter for the packet available. 
               2. move to state of waiting for MDI...
               4. Call Async to MDI ... 
               5. upon getting the cb, set to new state and replay JobDone
               Note that all of this is done during job handler, and streaming didn't start yet, so we can't get RN in the middle
             */
            MS_ASSERT(m_jump_interval_packet != 0);

            /* query src filter for the packet available */
            query.tag = E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET;
            m_p_attached_src->QueryProp(this,
                    &query);

            /* the first suggested packet retrieved from our source. */
            /* @todo is there a real need to save it as member - or just on the stack */
            XI64Set(&m_first_availble_packet_reported64,
                    &(query.data.read_needed_data.next_packet_number64));

            XDEBUG_TRACE1_2("queried src for next available packet got  = (%ld, %lu) ",
                    MSUTILS::XI64Hi(&m_first_availble_packet_reported64),
                    MSUTILS::XI64Low(&m_first_availble_packet_reported64));

            /*asking MDI to return the first packet avialable. */
            FsmChangeState(E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET);

            MDI_SERVER_CoordinateFirstAvailablePacket(
                    this,
                    MdiCoordinateFirstAvailablePacketCompleteClbk,
                    item_var.u.metadata_context.context,
                    &m_first_availble_packet_reported64,
                    m_jump_interval_packet);
            break;
        case E_INDEXING_SYNC_STATE_ERROR:
            /* raise job undone to continue the sequence - note we can't propgate the error here */
            m_p_item->JobDone((uint32_t) MS_JOB_ID_MDI_COORDINATE_FIRST_PACKET, MS_STATUS_OK);
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_PASS_THROUGH:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_DISCARD:
        case E_INDEXING_SYNC_STATE_INVALID:
        case E_INDEXING_SYNC_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::HandleCoordinateLastPacketEvent() {
    XDEBUG_DEFINE_FUNC_INFO("HandleCoordinateLastPacketEvent");
    ITEM_VARIABLE item_var;
    XDEBUG_TRACE3_0("");
    /* get MD context from item */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    switch (m_state) {
        case E_INDEXING_SYNC_STATE_PASS_THROUGH:
            /* coordinate on the last packet with MDI. for that :
               1. move to state of waiting for MDI
               2. Call Async to MDI ... 
               3. upon getting the cb, set to new state 
               4. each following RN, check if it contains the coordinate packet - if it doesn't pass entire RN to dest
               5. when RN contains this coordinated packet, split the RN, mark it with eof flag, pass only the first part of it, and save m_waiting_dwr_till_eof
               6. when getting DWR on all m_waiting_dwr_till_eof, switch state to discard and reply JobUndone
		  
               Note that all of this is done during job handler, and yet we can get RN (as we don't ask the source filter to halt streaming)
               so we have spcial state for caching RN while waiting for the cb from mdi
             */
            /*asking MDI to return the last packet avialable. */
            FsmChangeState(E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET);

            MDI_SERVER_CoordinateLastRecordedPacket(
                    MdiCoordinateLastRecordedPacketCompleteClbk,
                    item_var.u.metadata_context.context);
            break;

            /* @todo do we need also to switch state as we replay jobUndone? */
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
            FsmChangeState(E_INDEXING_SYNC_STATE_DISCARD); /* Since Stop was called, no data is expected to be written */
            NotifyLastPacketWasWritten(); /* This call will set the m_last_packet_was_written flag, making sure that 
					   the stop sequence will succeed. */
            /* MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET job was trigger before we got the first packet. */
            m_p_item->JobUndone((uint32_t) MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET);
            break;
        case E_INDEXING_SYNC_STATE_ERROR:
            NotifyLastPacketWasWritten();
            /* raise job undone to continue the sequence - note we can't propgate the error here */
            m_p_item->JobUndone((uint32_t) MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET);
            break;
        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_DISCARD:
        case E_INDEXING_SYNC_STATE_INVALID:
        case E_INDEXING_SYNC_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info) {
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");
    XDEBUG_TRACE3_0("");
    switch (m_state) {
        case E_INDEXING_SYNC_STATE_PASS_THROUGH:
            /*regular case. pass onwards. */
            XI64Sub((XI64*)&(p_info->header.first_packet_number),
                    &(p_info->header.first_packet_number),
                    &m_synced_packet);
            XI64Add((XI64*)&(p_info->header.first_packet_number),
                    &(p_info->header.first_packet_number),
                    &ms_one64);
            m_p_attached_dest->ReadNeeded(this, p_info);
            break;
        case E_INDEXING_SYNC_STATE_DISCARD:
            /* discard content - replay DWR */
            IssueDWR(DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));
            break;
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
            /* pass the relevant part */
            m_stalled_read = *p_info;
            PushMaximumDataAllowedFromPacket();
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET:
            /*we're waiting for a callback.need to stall this RN and save the info*/
            m_stalled_read = *p_info;
            FsmChangeState(E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED);
            XDEBUG_TRACE1_0("RN while waiting for MDI callback");
            break;
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
            m_stalled_read = *p_info;
            PushMaximumDataAllowedTillPacket();
            break;
        case E_INDEXING_SYNC_STATE_ERROR:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR:
            /* discard content - replay DWR */
            IssueDWR(DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));
            break;
        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
        case E_INDEXING_SYNC_STATE_INVALID:
        case E_INDEXING_SYNC_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::HandleDataWasReadEvent(_in_ DATA_WAS_READ_INFO *p_dwr_info) {
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");
    bool should_send_hit_me = false;
    bool last_packet_was_written = false;
    XDEBUG_TRACE3_0("");
    switch (m_state) {
        case E_INDEXING_SYNC_STATE_PASS_THROUGH: /*regular case. pass onwards to source. */
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET: /*regular case. pass onwards to source. */
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR: /*regular case. pass onwards to source. */
        case E_INDEXING_SYNC_STATE_ERROR: /*regular case. pass onwards to source. */
        case E_INDEXING_SYNC_STATE_DISCARD:
            m_p_attached_src->DataWasRead(this,
                    p_dwr_info->ms_status,
                    &p_dwr_info->info);
            break;
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
            if (p_dwr_info->ms_status == MS_STATUS_OK) 
	    {
                if (m_waiting_dwr_till_eof == 0) 
		{
                    XDEBUG_TRACE1_0("this dwr doesn't include the m_synced_packet, need to trigger additional hit me");
                    should_send_hit_me = true;
                } 
		else 
		{
                    XDEBUG_TRACE1_2("m_waiting_dwr_till_eof = %d, dwr bytes = %d",
				    m_waiting_dwr_till_eof,
				    p_dwr_info->info.bytes_read);
                    MS_ASSERT(m_waiting_dwr_till_eof >= p_dwr_info->info.bytes_read);
                    m_waiting_dwr_till_eof -= p_dwr_info->info.bytes_read;
		    
                    XDEBUG_TRACE1_1("after advancing, m_waiting_dwr_till_eof = %d",
				    m_waiting_dwr_till_eof);
		    
                    if (m_waiting_dwr_till_eof == 0) 
		    {
                        XDEBUG_TRACE1_0("wrote till eof, switch to discard state");
                        /* must change state before calling DWR, in case we will get new RN sync from the dwr handler*/
                        FsmChangeState(E_INDEXING_SYNC_STATE_DISCARD);
                        last_packet_was_written = true;
                    }

                    if (p_dwr_info->info.processing_done == XTRUE) 
		    {
                        XDEBUG_WARN1_2("this=%p. processing_done == XTRUE"
				       ", m_waiting_dwr_till_eof = %d."
				       " setting m_waiting_dwr_till_eof to zero",
				       this,
				       m_waiting_dwr_till_eof);
                        m_waiting_dwr_till_eof = 0;
                    } 
		    else 
		    {
                        /* Returning processing_done true any way. */
                        p_dwr_info->info.processing_done = XTRUE;
                    }
		    
                    /* we already got the m_synced_packet in the last RN, so even if we reply dwr on part of it, 
                       it the source responsiably to send it again due to processing_done = true, 
                       so there is no need to send hit me */
                    should_send_hit_me = false;		    
                }
            } 
	    else 
	    {
                XDEBUG_WARN1_1("this = %p, status != OK, setting last_packet_was_written = true", this);
                /* The DataWasRead returned with wn error. Hence, 
                   no additional ReadNeeded should be called and the 
                   module should not wait for the last packet any more */
                FsmChangeState(E_INDEXING_SYNC_STATE_DISCARD);
                last_packet_was_written = true;
            }
	    	    
            if (should_send_hit_me) 
	    {
                SendHitMeCmd();
            }
	    
            m_p_attached_src->DataWasRead(this,
                    p_dwr_info->ms_status,
                    &p_dwr_info->info);


            if (last_packet_was_written) 
	    {
                /* must raise the job done after sending dwr to source, as the next job will assume state in the source filter */
                XDEBUG_TRACE1_0("wrote till eof, raise job done");
                NotifyLastPacketWasWritten();
            }
            break;
        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_INVALID:
        case E_INDEXING_SYNC_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::HandleMDICbkArrived(_in_ XI64 *p_synced_packet, _in_ MS_META_STATUS ms_meta_status) {
    XDEBUG_DEFINE_FUNC_INFO("HandleMDICbkArrived");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_0("");

    /* save the coordinate packet number */
    m_synced_packet = *p_synced_packet;
    XDEBUG_WARN1_2("coordinate packet = (%ld, %lu) ",
            MSUTILS::XI64Hi(&m_synced_packet),
            MSUTILS::XI64Low(&m_synced_packet));

    switch (m_state) {
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
            if (ms_meta_status == MS_META_SUCCESS) {
                XDEBUG_TRACE1_1("this = %p.Callback retrieved,move to discard until packet", this);
                ms_status = MS_STATUS_OK;
                FsmChangeState(E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET);
            } else {
                XDEBUG_WARN1_1("this = %p. Failed to coordinate first packet with MDI.", this);
                ms_status = MS_STATUS_ERROR;
                FsmChangeState(E_INDEXING_SYNC_STATE_ERROR);
            }
            /* notify item that we finished */
            m_p_item->JobDone((uint32_t) MS_JOB_ID_MDI_COORDINATE_FIRST_PACKET,
                    ms_status);
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
            if (ms_meta_status == MS_META_SUCCESS) {
                ms_status = MS_STATUS_OK;
            } else {
                XDEBUG_WARN1_1("this = %p. Failed to coordinate first packet with MDI.", this);
                ms_status = MS_STATUS_ERROR;
            }
            XDEBUG_TRACE1_1("this = %p. Callback retrieved while an error was reported, move to"
                    " error state.", this);
            FsmChangeState(E_INDEXING_SYNC_STATE_ERROR);
            /* notify item that we finished */
            m_p_item->JobDone((uint32_t) MS_JOB_ID_MDI_COORDINATE_FIRST_PACKET,
                    ms_status);
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET:
            if (ms_meta_status == MS_META_SUCCESS) {
                XDEBUG_TRACE1_0("Callback retrieved,move to pass until packet, and send hit me");
                FsmChangeState(E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET);
                SendHitMeCmd();
            } else {
                XDEBUG_WARN1_0("got error from mdi - switch to error mode");
                /* switch to discard state - which will cause immdiate DWR on every following RN */
                NotifyLastPacketWasWritten();
                FsmChangeState(E_INDEXING_SYNC_STATE_ERROR);
            }
            m_p_item->JobUndone((uint32_t) MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET);
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
            if (ms_meta_status == MS_META_SUCCESS) {
                XDEBUG_TRACE1_1("this = %p. Callback retrieved,move to pass until packet, and process"
                        " stalled RN", this);
                FsmChangeState(E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET);
                /* process the stalled RN */
                PushMaximumDataAllowedTillPacket();
            } else {
                XDEBUG_WARN1_1("this = %p. got error from mdi - switch to error mode", this);
                NotifyLastPacketWasWritten();
                /* switch to error state - which will cause immdiate DWR on every following RN */
                FsmChangeState(E_INDEXING_SYNC_STATE_ERROR);
                /* in this state, there is currently RN holded by the filter - must free the source filter and reply DWR on it */
                IssueDWR(DESTINATION_HEADER_GET_TOTAL_BYTES(m_stalled_read.header));
                /* raise job undone to continue the sequence - note we can't propgate the error here */
            }
            m_p_item->JobUndone((uint32_t) MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET);
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR:
            /* raise job undone to continue the sequence - note we can't propgate the error here */
            FsmChangeState(E_INDEXING_SYNC_STATE_ERROR);
            NotifyLastPacketWasWritten();
            m_p_item->JobUndone((uint32_t) MS_JOB_ID_WRITE_LAST_COORDINATED_MDI_PACKET);
            break;

        case E_INDEXING_SYNC_STATE_ERROR:
        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
        case E_INDEXING_SYNC_STATE_PASS_THROUGH:
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_DISCARD:
        case E_INDEXING_SYNC_STATE_INVALID:
        case E_INDEXING_SYNC_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void INDEXING_SYNC_FILTER::HandleErrorCmdEvent() {
    XDEBUG_DEFINE_FUNC_INFO("HandleErrorCmdEvent");
    XDEBUG_TRACE3_0("");
    switch (m_state) {
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
            /* Switch state in irder to keep the error */
            FsmChangeState(E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR);
            break;
        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_PASS_THROUGH:
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_DISCARD:
            /* switch into error state */
            FsmChangeState(E_INDEXING_SYNC_STATE_ERROR);
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET:
            /* Switch state in irder to keep the error */
            FsmChangeState(E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR);
            break;
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
            /* Switch state in ir order to keep the error */
            FsmChangeState(E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR);
            /* Clear the cached ReadNeeded */
            IssueDWR(DESTINATION_HEADER_GET_TOTAL_BYTES(m_stalled_read.header));
            break;
        case E_INDEXING_SYNC_STATE_ERROR:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
            /* Do nothing */
            break;
        case E_INDEXING_SYNC_STATE_INVALID:
        case E_INDEXING_SYNC_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/** 
 * @brief Cancle the RN event. currnelty this is not supported as we don't expect it in record. 
 * @temporal synchronous, immediate
 */
void INDEXING_SYNC_FILTER::HandleCancelReadNeededEvent() {
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeededEvent");
    XDEBUG_TRACE3_0("");
    switch (m_state) {
        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_PASS_THROUGH:
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR:
        case E_INDEXING_SYNC_STATE_DISCARD:
        case E_INDEXING_SYNC_STATE_ERROR:
            XDEBUG_WARN1_1("got cancel event at state %s pass it to dest filter.", StateToString(m_state));
            m_p_attached_dest->CancelReadNeeded(this);
            break;
        case E_INDEXING_SYNC_STATE_INVALID:
        case E_INDEXING_SYNC_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/** 
 * @brief we have cached RN (m_stalled_read) , and coordinated first packet (m_synced_packet)
 *  the following is possilbe
 * 	      1. the RN can be fully servered
 * 	      2. the RN can be partialy served
 *	      3. the RN can not be serverd. 
 * @pre MDI calback returned. 
 * 
 * @temporal synchronous, immediate
 * @note     currenlty no garbage is sent from the src filter . however need to do the below more robust. 
 */
void INDEXING_SYNC_FILTER::PushMaximumDataAllowedFromPacket() {
    XDEBUG_DEFINE_FUNC_INFO("PushMaximumDataAllowedFromPacket");
    XI64 stalled_read_end_packet;

    CalcHeaderEndPacket(&m_stalled_read.header, &stalled_read_end_packet);

    if (XI64GR(&m_synced_packet,
            &stalled_read_end_packet) == XTRUE) /*stalled_end_packet  < synced_packet number  */ {
        /*we don't have the packet yet. reply with data was read on the entire stalled read. */
        XDEBUG_TRACE1_0("synced packet greater than end of RN , return DWR");
        IssueDWR(DESTINATION_HEADER_GET_TOTAL_BYTES(m_stalled_read.header));
    } else {
        if (XI64Equal(&m_stalled_read.header.first_packet_number, &m_synced_packet) == XFALSE) {
            XDEBUG_TRACE1_0("synced packet in the middle of RN , return DWR on this part");
            XI64 diff_in_packet64;
            XULONG diff_in_packet;
            XLONG diff_in_packet_hi;
            XULONG diff_in_bytes;

            MS_ASSERT(XI64GR(&m_synced_packet, &m_stalled_read.header.first_packet_number));
            XI64Sub(&diff_in_packet64, &m_synced_packet, &m_stalled_read.header.first_packet_number);

            XI64GetLong(&diff_in_packet64, &diff_in_packet_hi, &diff_in_packet);
            MS_ASSERT(diff_in_packet_hi == 0);

            diff_in_bytes = diff_in_packet * MPEG_PACKET_SIZE;

            /* from now on, all RN should be above the m_synced_packet */
            FsmChangeState(E_INDEXING_SYNC_STATE_PASS_THROUGH);
            IssueDWR(diff_in_bytes);
        } else {
            /* stalled_RN == MDI synced packet , forward entire to dest */
            XDEBUG_TRACE1_0("synced packet equals to RN packet. move to passthrough");
            FsmChangeState(E_INDEXING_SYNC_STATE_PASS_THROUGH);

            /*	    XI64Add(&(m_stalled_read.header.first_packet_number),
                                &(m_stalled_read.header.first_packet_number),
                                &m_synced_first_available_packet);
             */
            XI64Set(&(m_stalled_read.header.first_packet_number), &ms_one64);
            m_p_attached_dest->ReadNeeded(this, &m_stalled_read);
        }
    }
}

/** 
 * @brief we have cached RN (m_stalled_read) , and coordinated last packet (m_synced_packet)
 *  the following is possilbe
 * 	      1. the RN can be fully servered - stalled_read_end_packet =< last_synced_packet_number
 * 	      2. the RN can be partialy served - stalled_read_end_packet
 *	      3. the RN can not be serverd. - stalled_read_first_packet > last_synced_packet_number
 * @pre MDI calback returned. 
 * 
 * @temporal synchronous, immediate
 * @note     currenlty no garbage is sent from the src filter . however need to do the below more robust. 
 */
void INDEXING_SYNC_FILTER::PushMaximumDataAllowedTillPacket() {
    XDEBUG_DEFINE_FUNC_INFO("PushMaximumDataAllowedTillPacket");
    DEST_CONTENT_HEADER good_part;
    XI64 stalled_read_end_packet;
    XI64 diff_packet_from_synced64;
    XLONG diff_packet_from_synced_hi;
    XULONG diff_packet_from_synced;

    CalcHeaderEndPacket(&m_stalled_read.header, &stalled_read_end_packet);

    /* @hack due to driver bug we don't always get the entire data from the demux output buffer, 
       although we got the coordinate packet from mdi after it was rasped.
       temp solution - in case we are close enough to the coordinate packet we got from mdi, 
       reset the coordinate packet to end packet of this RN - which will make us consider this RN as the last RN to pass onward.
     */
    if (XI64GR(&m_synced_packet,
            &stalled_read_end_packet) == XTRUE) /*stalled_end_packet  < m_synced_packet number  */ {
        /* diff_packet_from_synced = m_synced_packet - stalled_read_end_packet 
           (and then convert diff_packet_from_synced from XI64 to long) */
        XI64Sub(&diff_packet_from_synced64, &m_synced_packet, &stalled_read_end_packet);
        XI64GetLong(&diff_packet_from_synced64, &diff_packet_from_synced_hi, &diff_packet_from_synced);
        MS_ASSERT(diff_packet_from_synced_hi == 0);

        if (diff_packet_from_synced < MAX_ACCEPTABLE_COORDINATE_PACKET_DIFF) {
            XDEBUG_WARN1_3("RN end is in diff %d packet from m_synced_packet, (%ld, %lu) ,"
                    "reseting m_synced_packet, as we are close enough!!",
                    diff_packet_from_synced,
                    MSUTILS::XI64Hi(&m_synced_packet),
                    MSUTILS::XI64Low(&m_synced_packet));

            XI64Sub(&m_synced_packet, &m_synced_packet, &diff_packet_from_synced64);
        } else {
            XDEBUG_WARN1_1("RN end packet is far from m_synced_packet by %d, more then acceptable diff",
                    diff_packet_from_synced);
        }
    }
    /* @hack end */

    if (XI64GR(&m_synced_packet,
            &stalled_read_end_packet) == XTRUE) /*stalled_end_packet  < last_synced_packet number  */ {
        if (DESTINATION_HEADER_GET_TOTAL_BYTES(m_stalled_read.header) < (m_jump_interval_packet * MPEG_PACKET_SIZE)) {
            /* Unexpected!! if the ReadNeeded is smaller than a quantum size and it does not contain the last packet, there a problem */
            XDEBUG_ERR1_0("Dest content header does not contain the last synched packet and is smaller than quantum size");
        }
        /* we didn't reach last packet yet, pass entire RN to dest filter 
           we should get additional RN which will include the last packet */
        XDEBUG_TRACE1_0("last synced packet greater than end of RN , pass forward");
        m_waiting_dwr_till_eof = 0;
        m_p_attached_dest->ReadNeeded(this, &m_stalled_read);
    } else {
        if (XI64GR(&m_synced_packet, &m_stalled_read.header.first_packet_number) == XTRUE) {
            /* last packet in the middle of RN, pass partial 
               (this include m_synced_packet == stalled_end_packet) */
            XDEBUG_TRACE1_0("last synced packet in the middle of RN , forward this part only");

            XI64 split_point_in_packet64;
            XULONG split_point_in_packet;
            XLONG split_point_in_packet_hi;
            XULONG split_point_in_bytes;

            /* split point  = (m_synced_packet - first_packet_number) * MPEG_PACKET_SIZE   */
            MS_ASSERT(XI64GR(&m_synced_packet, &m_stalled_read.header.first_packet_number));

            XI64Sub(&split_point_in_packet64, &m_synced_packet, &m_stalled_read.header.first_packet_number);
            XI64GetLong(&split_point_in_packet64, &split_point_in_packet_hi, &split_point_in_packet);
            MS_ASSERT(split_point_in_packet_hi == 0);

            split_point_in_bytes = split_point_in_packet * MPEG_PACKET_SIZE;

            MSUTILS::SplitHeader(&m_stalled_read.header,
                    MPEG_PACKET_SIZE,
                    split_point_in_bytes,
                    &good_part,
                    NULL);

            /* if we split, it means this RN include the m_synced_packet so its EOF for the recording */
            good_part.is_end_of_file = XTRUE;

            XDEBUG_TRACE1_1("after spliting the header sending header = %s", MSUTILS::HeaderToString(&good_part));
            m_stalled_read.header = good_part;

            XDEBUG_TRACE1_1("num bytes till the eof is %d", split_point_in_bytes);
            /* save the number of bytes till eof, so we can replay job done when we get DWR on all these bytes */
            m_waiting_dwr_till_eof = split_point_in_bytes;

            m_p_attached_dest->ReadNeeded(this, &m_stalled_read);
        } else {
            /* first_packet_number > m_synced_packet - DWR on entire RN*/
            XDEBUG_TRACE1_0("last synced packet smaller from RN packet.");
            FsmChangeState(E_INDEXING_SYNC_STATE_DISCARD);

            IssueDWR(DESTINATION_HEADER_GET_TOTAL_BYTES(m_stalled_read.header));
            NotifyLastPacketWasWritten();
        }
    }
}

/** 
 * @brief calculate the end packet for the given header
 * 
 * @param p_header dest content header to calculate
 * @param p_end_packet 
 * 
 * @temporal synchronous, immediate 
 * @note     currenlty no garbage is sent from the src filter . however need to do the below more robust. 
 */
void INDEXING_SYNC_FILTER::CalcHeaderEndPacket(_in_ DEST_CONTENT_HEADER *p_header, _out_ XI64 *p_end_packet) {
    XDEBUG_DEFINE_FUNC_INFO("CalcHeaderEndPacket");
    XULONG length_of_read_needed_req = DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header);
    XULONG length_of_read_needed_req_in_packets = length_of_read_needed_req / MPEG_PACKET_SIZE;

    XDEBUG_ASSERT(p_header->garbage_bytes_before == 0 &&
            p_header->garbage_bytes_after == 0);

    XI64SetLong(p_end_packet, 0, length_of_read_needed_req_in_packets);

    XI64Add(p_end_packet, p_end_packet, &(p_header->first_packet_number));
}

/** 
 * @brief issue DWR to source filter on amount of given num bytes
 * @pre ReadNeeded had arraived
 * 
 * @param num_bytes number of bytes to reply dwr on.
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 */
void INDEXING_SYNC_FILTER::IssueDWR(_in_ XULONG num_bytes) {
    XDEBUG_DEFINE_FUNC_INFO("IssueDWR");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    data_was_read_info.bytes_read = num_bytes;
    data_was_read_info.processing_done = XTRUE;

    XDEBUG_TRACE1_1("Issuing DWR for %d bytes", num_bytes);
    /* send DataWasRead */
    m_p_attached_src->DataWasRead(this,
            MS_STATUS_OK,
            &data_was_read_info);
}

void INDEXING_SYNC_FILTER::SendHitMeCmd() {
    XDEBUG_DEFINE_FUNC_INFO("SendHitMeCmd");
    SRC_CMD cmd;

    XDEBUG_TRACE1_0("Issuing hit me");

    cmd.tag = E_SRC_CMD_HIT_ME;
    m_p_attached_src->Command(this, &cmd);
}


/** 
 * @brief cb function from mdi server on event_mgr context
 * @pre a call to MDI_SERVER_CoordinateFirstAvailablePacket
 * 
 * @param user_data 
 * @param p_info 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */

void INDEXING_SYNC_FILTER::MdiCoordinateFirstAvailablePacketCompleteClbk(
        _in_ void *user_data,
        _in_ const MDI_SERVER_INFO *p_info) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiCoordinateFirstAvailablePacketCompleteClbk");
    INDEXING_SYNC_FILTER *p_indexing_filter = (INDEXING_SYNC_FILTER*) user_data;
    INDEXING_SYNC_EVENT event;
    XDEBUG_TRACE3_0("");

    /* send event to FSM */
    event.tag = E_INDEXING_SYNC_EVENT_TAG_MDI_CLBK_RECEIVED;
    event.data.mdi_clbk_info.synced_packet = p_info->u.synced_packet.packet;
    event.data.mdi_clbk_info.ms_meta_status = p_info->ms_meta_status;
    p_indexing_filter->Fsm(&event);
}


/** 
 * @brief cb function from MDI on their context
 * @pre called MDI_SERVER_CoordinateLastRecordedPacket
 * 
 * @param context_handle 
 * @param stop_packet_number the last packet in this record
 * @param meta_status 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */

void INDEXING_SYNC_FILTER::MdiCoordinateLastRecordedPacketCompleteClbk(
        _in_ META_CONTEXT context_handle,
        _in_ META_PACKET_NUM stop_packet_number,
        _in_ META_STATUS meta_status) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MdiCoordinateLastRecordedPacketCompleteClbk");
    MSG msg;
    XDEBUG_TRACE1_0("In");

    XDEBUG_WARN1_1("CQ1586273 - Got cb from mdi, pass to event_mgr - context = %lu", context_handle);

    /* do context switch to event manager, as we are on MDI context*/
    msg.type = E_MSG_TYPE_COORDINATED_LAST;
    msg.data.coordinated_last_packet.context_handle = context_handle;
    msg.data.coordinated_last_packet.packet = stop_packet_number;
    msg.data.coordinated_last_packet.ms_meta_status = MDI_SERVER_Convert2MsMetaStatus(meta_status);

    EVENTMGR_CallNfyFunc(EventMgrCallback,
            XNULL,
            &msg,
            sizeof (msg));

}


/*---------------------------------------------------------------------------*/

void INDEXING_SYNC_FILTER::EventMgrCallback(_in_ EVENTMGR_NFY_DATA nfy_data)
/*!<
  \Description: Receives the event manager's event that data was written to the our pipe
  \Parameters: 
  \- event : the event from event mgr
  \*---------------------------------------------------------------------------*/ {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EventMgrCallback");
    MSG *p_msg;
    INDEXING_SYNC_FILTER *p_indexing_sync_filter;
    INDEXING_SYNC_EVENT event;
    ITEM *p_item; 

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);

    p_msg = (MSG*) nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_msg->type >= E_MSG_TYPE_UNDEFINED) &&
            (p_msg->type <= E_MSG_TYPE_LAST));

    switch (p_msg->type) {
        case E_MSG_TYPE_COORDINATED_LAST:
            p_item = ITEM_MGR::GetItemByMDContext(p_msg->data.coordinated_last_packet.context_handle);
            if (p_item != XNULL) /* such an item does exist */ 
            {
                p_indexing_sync_filter = p_item->m_p_indexing_sync_filter;
                /* now that we are on event mgr context, send event to FSM */
                event.tag = E_INDEXING_SYNC_EVENT_TAG_MDI_CLBK_RECEIVED;
                event.data.mdi_clbk_info.synced_packet = p_msg->data.coordinated_last_packet.packet;
                event.data.mdi_clbk_info.ms_meta_status = p_msg->data.coordinated_last_packet.ms_meta_status;
                p_indexing_sync_filter->Fsm(&event);  
            }
            else 
            {
                MS_ASSERT_ZERO("can't find item with that context");
            }
            break;
        case E_MSG_TYPE_UNDEFINED:
        case E_MSG_TYPE_LAST:
            MS_ASSERT_ZERO("unknown p_msg->type");
            break;
    }

}

/*===========================================================================*/

void INDEXING_SYNC_FILTER::WaitCoordinateLastPacketTimerTick(
        _in_ TIMER_EVENT event,
        _in_ void *p_timer_owner) {
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WaitCoordinateLastPacketTimerTick");
    INDEXING_SYNC_FILTER *p_indexing_sync_filter = (INDEXING_SYNC_FILTER*) p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED) {
        /* if the timer tick and we are still in pass until state (meaning we didn't reply JobUndone), bail out*/
        if (p_indexing_sync_filter->m_state == E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET) {
            XDEBUG_ERR1_1("timer expired but indexing sync didn't reach the coordinate packet after %d ms "
                    "is there a problem with the drivers ??", MAX_WAITING_LAST_PACKET_TIME_IN_MS);
            /* verify we didn't just saw the coordiante packet */
            if (p_indexing_sync_filter->m_waiting_dwr_till_eof == 0) {
                XDEBUG_ERR1_0("m_waiting_dwr_till_eof is zero, so we didn't saw the last packet yet, give up on getting this packet and reply done");
                p_indexing_sync_filter->m_should_notify_last_packet_was_written = false;
                p_indexing_sync_filter->m_last_packet_was_written = false;

                /* switch to discard state - which will cause immdiate DWR on every following RN */
                p_indexing_sync_filter->FsmChangeState(E_INDEXING_SYNC_STATE_DISCARD);
                /* raise job undone to continue the sequence - note we can't propgate the error here */
                p_indexing_sync_filter->m_p_item->JobUndone((uint32_t) MS_JOB_ID_WAIT_TILL_LAST_PACKET_WRITTEN);
            }
        }
    }

    return;
}

/*===========================================================================*/
void INDEXING_SYNC_FILTER::NotifyLastPacketWasWritten() {
    XDEBUG_DEFINE_FUNC_INFO("NotifyLastPacketWasWritten");
    if (m_should_notify_last_packet_was_written) {
        /* if timer is set, cancel it */
        if (m_wait_coordinated_last_packet_timer.IsSet()) {
            XDEBUG_TRACE1_0("timer is still set, and we reply job done, cancel it");
            m_wait_coordinated_last_packet_timer.Cancel();
        }
        m_should_notify_last_packet_was_written = false;
        m_p_item->JobUndone((uint32_t) MS_JOB_ID_WAIT_TILL_LAST_PACKET_WRITTEN);
    } else {
        m_last_packet_was_written = true;
    }
}

/*===========================================================================*/
const char *INDEXING_SYNC_FILTER::StateToString(_in_ INDEXING_SYNC_STATE state) {
    XDEBUG_DEFINE_FUNC_INFO("StateToString");
    switch (state) {
        case E_INDEXING_SYNC_STATE_INVALID:
            return "E_INDEXING_SYNC_STATE_INVALID";

        case E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST:
            return "E_INDEXING_SYNC_STATE_WAIT_FOR_COORDINATE_FIRST";
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET:
            return "E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET";
        case E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR:
            return "E_INDEXING_SYNC_STATE_COORDINATING_FIRST_PACKET_CACHED_ERROR";
        case E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET:
            return "E_INDEXING_SYNC_STATE_DISCARD_UNTIL_PACKET";
        case E_INDEXING_SYNC_STATE_PASS_THROUGH:
            return "E_INDEXING_SYNC_STATE_PASS_THROUGH";
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET:
            return "E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET";
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED:
            return "E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_STALL_READ_NEEDED";
        case E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET:
            return "E_INDEXING_SYNC_STATE_PASS_UNTIL_PACKET";
        case E_INDEXING_SYNC_STATE_DISCARD:
            return "E_INDEXING_SYNC_STATE_DISCARD";
        case E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR:
            return "E_INDEXING_SYNC_STATE_COORDINATING_LAST_PACKET_CACHED_ERROR";
        case E_INDEXING_SYNC_STATE_ERROR:
            return "E_INDEXING_SYNC_STATE_ERROR";
        case E_INDEXING_SYNC_STATE_LAST:
            return "E_INDEXING_SYNC_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid INDEXING_SYNC_STATE to print");
    return "Illegal INDEXING_SYNC_STATE";
}

/*===========================================================================*/
const char *INDEXING_SYNC_FILTER::EventToString(_in_ INDEXING_SYNC_EVENT_TAG tag) {
    XDEBUG_DEFINE_FUNC_INFO("EventToString");
    switch (tag) {
        case E_INDEXING_SYNC_EVENT_TAG_INVALID:
            return "E_INDEXING_SYNC_EVENT_TAG_INVALID";
        case E_INDEXING_SYNC_EVENT_TAG_COORDINATE_FIRST_PACKET:
            return "E_INDEXING_SYNC_EVENT_TAG_COORDINATE_FIRST_PACKET";
        case E_INDEXING_SYNC_EVENT_TAG_COORDINATE_LAST_PACKET:
            return "E_INDEXING_SYNC_EVENT_TAG_COORDINATE_LAST_PACKET";
        case E_INDEXING_SYNC_EVENT_TAG_READ_NEEDED:
            return "E_INDEXING_SYNC_EVENT_TAG_READ_NEEDED";
        case E_INDEXING_SYNC_EVENT_TAG_DATA_WAS_READ:
            return "E_INDEXING_SYNC_EVENT_TAG_DATA_WAS_READ";
        case E_INDEXING_SYNC_EVENT_TAG_MDI_CLBK_RECEIVED:
            return "E_INDEXING_SYNC_EVENT_TAG_MDI_CLBK_RECEIVED";
        case E_INDEXING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED:
            return "E_INDEXING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED";
        case E_INDEXING_SYNC_EVENT_TAG_ERROR_CMD:
            return "E_INDEXING_SYNC_EVENT_TAG_ERROR_CMD";
        case E_INDEXING_SYNC_EVENT_TAG_LAST:
            return "E_INDEXING_SYNC_EVENT_TAG_LAST";
    }
    MS_ASSERT_ZERO("Invalid INDEXING_SYNC_EVENT_TAG to print");
    return "Illegal INDEXING_SYNC_EVENT_TAG";
}


