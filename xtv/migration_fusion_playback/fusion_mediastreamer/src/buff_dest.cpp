/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile:buff_dest.c $    $Revision: 1$
  VSS last change:    $Author: akatz$    $Date: 17-January-2010$    $Modtime: $ 

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for memset */
#include <stddef.h> /* for offsetof */

#include "ms_common.hpp"
#include "ms_utils.hpp"
#include "item.hpp"
#include "memory_mgr.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "buff_dest.hpp"
#include "filter.hpp"

/* project include files */
extern "C" {
#include "ms_xdebug.h" 
#include "ms_port_vfs.h"
#include "graphs.h"
#include "config_mgr.h"
#if defined MS_STREAM_EXPORT_FUSION || defined MS_STREAM_EXPORT_MOR
#include "ms_export.h"
#include "ms_export_internal.h"
#endif
}


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

using namespace MSCPP;
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_BUFF_DEST_FILE_ID, "BUFF_DEST");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/

/* alignment is calculated at init and used at preparation jobs */
XULONG   BUFF_DEST_FILTER::UserSpaceBufferAlignment;
/* 
   the size of the userspace buffer is calculated at init time
   and used in preparation jobs. The value is a function of values from
   the config mgr and the UserSpaceBufferAlignment 
 */
XULONG 	BUFF_DEST_FILTER::CalculatedMaxBufferSizeStreamExport = 0u;

XLONG 	BUFF_DEST_FILTER::MaxServersStreamExport;
XULONG  BUFF_DEST_FILTER::UserSpaceBufferSizeStreamExport;



/*****************************************************************************\
  \Public Methods
\*****************************************************************************/


MS_STATUS BUFF_DEST_FILTER::Init(void)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("BUFF_DEST_Init");

    MS_STATUS status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In");

    /* load globals from the configuration manager and return the result */
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* init the userspace buffers */
    status = InitUserSpaceBuffers(); 
    MS_XERR_AB(status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REGISTER_AT_MS_EXPORT,
            E_MS_FILTER_TYPE_BUFF_DEST,
            HandleRegisterAtMsExportJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_PREPARE_BUFFER_FOR_STREAM_EXPORT,
            E_MS_FILTER_TYPE_BUFF_DEST,
            HandlePrepareBufferForStreamExportJob);

    ITEM::RegisterFilterJobHandler((uint32_t)MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE,
            E_MS_FILTER_TYPE_BUFF_DEST,
            HandleQuerySrcFilterQuantumJob);

    XDEBUG_EXIT_POINT:
    return status;

}

MS_STATUS BUFF_DEST_FILTER::DeclareMemory(int num_of_instacnes)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BUFF_DEST_FILTER::DeclareMemory");
    XDEBUG_TRACE1_0("Nothing to declare on, returning MS_STATUS_OK");
    return MS_STATUS_OK;
}


void BUFF_DEST_FILTER::Term()
{
    /*empty implementation  */
}



/*===========================================================================*/
BUFF_DEST_FILTER::BUFF_DEST_FILTER(_in_ ITEM   	*p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFF_DEST_Construct");

    XDEBUG_TRACE1_0("In");

    /* construct super classes */
    m_type = E_MS_FILTER_TYPE_BUFF_DEST;

    /* store pointer to item */
    m_p_item = p_item;
    m_reading_fsm_state = E_BUFF_DEST_READ_ST_IDLE;
    m_buffer_id = 0;
    m_read_done_cb = NULL;
    m_bytes_waiting_released = 0;
    m_p_attached_src = (MS_SRC_PULL*)XNULL;
    m_source_quantum_size = 0;
    m_p_allocated_memory = NULL;

    /* sanity check - can't consturct buff_dest filter if there is no support on StreamExport */
    MS_ASSERT(MaxServersStreamExport > 0);
}

/*===========================================================================*/
BUFF_DEST_FILTER::~BUFF_DEST_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFF_DEST_Destruct");

    XDEBUG_TRACE3_0("In");

    return;
}


/*****************************************************************************\
  \Private Methods
\*****************************************************************************/


/*===========================================================================*/
void BUFF_DEST_FILTER::ReadNullPacketsOp(
        MS_EXPORT_LENGTH     amount,
        MS_EXPORT_READ_DONE  cb)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadNullPacketsOp");
    BUFF_DEST_READING_FSM_EVENT  event;
    XDEBUG_TRACE3_0("In");

    /* save the cb */
    if (m_read_done_cb != XNULL )
    {
        XDEBUG_WARN1_0("some one is already register to read done cb !!");
    }
    m_read_done_cb = cb;

    /* generate the read request and fire it to the fsm  */
    event.type = E_BUFF_DEST_READ_EV_READ_NULL_PACKETS;
    event.u.read_null_packets.amount = amount;
    ReadingFsm(&event);

    return;
}


/*===========================================================================*/
void BUFF_DEST_FILTER::ReadOp(
        MS_EXPORT_OFFSET     offset,
        MS_EXPORT_LENGTH     amount,
        MS_EXPORT_READ_DONE	 cb)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadOp");
    BUFF_DEST_READING_FSM_EVENT  event;
    XDEBUG_TRACE3_0("In");

    /* save the cb */
    if (m_read_done_cb != XNULL )
    {
        XDEBUG_WARN1_0("some one is already register to read done cb !!");
    }
    m_read_done_cb = cb;

    /* generate the read request and fire it to the fsm  */
    event.type = E_BUFF_DEST_READ_EV_READ;
    event.u.read_info.offset = offset;
    event.u.read_info.amount = amount;
    ReadingFsm(&event);    

    return;
}


/*===========================================================================*/
void BUFF_DEST_FILTER::ReleaseBufferOp(uint32_t 	 buffer_id)
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseBufferOp");
    BUFF_DEST_READING_FSM_EVENT event;
    XDEBUG_TRACE3_0("In");

    /* generate the release buffer request and fire it to the fsm  */
    event.type = E_BUFF_DEST_READ_EV_RELEASE_BUFFER;
    event.u.release_buffer.buffer_id = buffer_id;
    ReadingFsm(&event);    

    return;
}





/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::AttachFilter(  _in_ ITEM    			*p_item,
        _in_ ATTACH_FILTER_TYPE  	 type,
        _in_ void        		*p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    XDEBUG_TRACE1_0("In");

    MS_FILTER	*p_other_filter;
    MS_SRC_PULL 	*p_other_src_pull;    

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(
                    p_item,
                    E_ATTACH_DEST_PULL,
                    (MS_DEST_PULL*)this);
            break;
        case E_ATTACH_SOURCE_PULL:
            p_other_src_pull = (MS_SRC_PULL*)p_other;
            p_other_src_pull->AttachDest(
                    p_item,
                    this);
            break;
        case E_ATTACH_DEST_PULL:
        case E_ATTACH_DEST_FILTER:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::DetachFilter(_in_ ITEM   			*p_item,
        _in_ ATTACH_FILTER_TYPE  	 type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
        case E_ATTACH_DEST_FILTER:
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
MS_FILTER *BUFF_DEST_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BUFF_DEST_FILTER::GetDest(_in_ ITEM       *p_item)
{
    return 0;
}


/*===========================================================================*/
MS_FILTER *BUFF_DEST_FILTER::DestPullCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
            (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
        case E_CMD_TYPE_SOURCE:
            m_p_attached_src->Command(this,&p_cmd->data.src_cmd);
            break;
        case E_CMD_TYPE_DEST:
            Command(NULL, &p_cmd->data.dest_cmd);
            break;
        case E_CMD_TYPE_INVALID:
        case E_CMD_TYPE_LAST:
            MS_ASSERT_ZERO("invalid command type");
            break;
    }

    return;
}



/*****************************************************************************\
  \DestPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::AttachSource(_in_ ITEM     		*p_item,
        _in_ MS_SRC_PULL 	*p_attached_src)
{
    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::DetachSource(_in_ ITEM     		*p_item)
{
    m_p_attached_src = 0;

    return;
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::Command(_in_ MS_SRC_PULL 		*p_caller,
        _in_ const DEST_CMD     	*p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
            (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case  E_DEST_CMD_SET_SPEED_TAG:
            /*
	      command not supposed to arrive to this filter.
             */
            MS_ASSERT_ZERO("Command not expected");
            break;
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
            /*
	      command not supposed to arrive to this filter.
             */
            MS_ASSERT_ZERO("Command not expected");
            break;
        case E_DEST_CMD_SEND_PMT_DATA:
            /*
	      command not supposed to arrive to this filter.
             */
            MS_ASSERT_ZERO("Command not expected");
            break;
        case E_DEST_CMD_SEEK_WRITE_TAG:
            /*
	      command not supposed to arrive to this filter.
             */
            MS_ASSERT_ZERO("Command not expected");
            break;
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
            /*
	            command not supposed to arrive to this filter.
	    */
            MS_ASSERT_ZERO("Command not expected");
            break;
        case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_STREAMING_MODE:
            /*
	      command not supposed to arrive to this filter.
             */
            MS_ASSERT_ZERO("Command not expected");
            break;

        case E_DEST_CMD_UNDEF_TAG:
        case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("Illegal Command in Stream Export");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::QueryProp(_in_ MS_SRC_PULL       *p_caller,
        _in_out_   DEST_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
            (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_FILE_SIZE:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_INVALID:
        case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Illegal Query in Stream Export");
            break;
    }

    return;
}



/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::ReadDone(
        _in_ MS_SRC_PULL            		*p_caller,
        _in_ MS_STATUS                 	 	 ms_status,
        _in_  const  DEST_PULL_READ_DONE_INFO 	*p_info)
{
    BUFF_DEST_READING_FSM_EVENT event;

    /* Wrap the read done response and fire it to the fsm  */
    event.type = E_BUFF_DEST_READ_EV_READ_DONE;
    event.u.read_done.ms_status = ms_status;
    event.u.read_done.p_info = p_info;
    ReadingFsm(&event);    
}

/*===========================================================================*/
/* Reading FSM */
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::ReadingFsm(const BUFF_DEST_READING_FSM_EVENT  	*p_event)
/*!<
  \Description: The fsm is reponsible of handling all events involved 
  in the reading process
  \Parameters: 
  \- p_event : Pointer to the event that occured.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadingFsm");

    /* sanity check */
    MS_ASSERT((m_reading_fsm_state > E_BUFF_DEST_READ_ST_INVALID) &&
            (m_reading_fsm_state < E_BUFF_DEST_READ_ST_LAST));
    MS_ASSERT((p_event->type > E_BUFF_DEST_READ_EV_INVALID) && 
            (p_event->type < E_BUFF_DEST_READ_EV_LAST));

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s", this,
            BuffDestReadingFsmEventToString(p_event->type),
            BuffDestReadingFsmStateToString(m_reading_fsm_state));

    /* dispatch to the correct handler */
    switch (p_event->type)
    {
        case E_BUFF_DEST_READ_EV_READ:
            HandleReadEvent(&p_event->u.read_info);
            break;
        case E_BUFF_DEST_READ_EV_READ_DONE:
            HandleReadDoneEvent(p_event->u.read_done.ms_status,
                    p_event->u.read_done.p_info);
            break;
        case E_BUFF_DEST_READ_EV_READ_NULL_PACKETS:
            HandleReadNullPacketsEvent(&p_event->u.read_null_packets);
            break;
        case E_BUFF_DEST_READ_EV_RELEASE_BUFFER:
            HandleReleaseBufferEvent(&p_event->u.release_buffer);
            break;
        case E_BUFF_DEST_READ_EV_INVALID:
        case E_BUFF_DEST_READ_EV_LAST:
            MS_ASSERT_ZERO("Invalid event");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::ReadingFsmSetState(BUFF_DEST_READING_FSM_STATE  new_state)
/*!<
  \Description: Changes state in the reading fsm.
  \Parameters: 
  \- new_state : the state to switch to. 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadingFsmSetState");

    XDEBUG_TRACE2_2("Changing state in reading FSM from %s to %s",
            BuffDestReadingFsmStateToString(m_reading_fsm_state),
            BuffDestReadingFsmStateToString(new_state));

    m_reading_fsm_state = new_state;
}


/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::HandleReadEvent(
        const BUFF_DEST_READING_FSM_READ 	*p_read_info)
/*!<
  \Description: 
  \Parameters: 
  \- p_read_info : Pointer to the read request.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");
    MS_EXPORT_READ_DONE	 callback;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_3("p_read_info->offset=(%ld,%lu) p_read_info->amount=%d,",
            XI64Hi(p_read_info->offset),
            XI64Low(p_read_info->offset),
            p_read_info->amount);
    /*
      no sense to read 0 bytes. If destination reqesuted
      zero bytes, then the fix should probably be there
     */
    MS_ASSERT(XI64GR(&(p_read_info->amount), &ms_zero64));

    /* Store the read request  */
    m_pending_request_info = *p_read_info;

    switch (m_reading_fsm_state)
    {
        case E_BUFF_DEST_READ_ST_IDLE:
            /* Change state */
            ReadingFsmSetState(E_BUFF_DEST_READ_ST_WAIT_READ_DONE);
            /* request the need read */
            IssueReadRequest();
            break;

        case E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE:
        case E_BUFF_DEST_READ_ST_WAIT_READ_DONE:
            MS_ASSERT_ZERO("Read at unexpected state - return error");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;

        case E_BUFF_DEST_READ_ST_INVALID:
        case E_BUFF_DEST_READ_ST_LAST:
            MS_ASSERT_ZERO("unknown state");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }

    XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
        /* notify ms_export on error state */
        callback = m_read_done_cb;
        m_read_done_cb = 0;
        callback(m_p_item,
                NULL,
                ms_zero64,
                NULL,
                ms_zero64,
                m_buffer_id,
                MS_EXPORT_READ_STATUS_ERROR);
    }
}


/*---------------------------------------------------------------------------*/
void  BUFF_DEST_FILTER::HandleReadNullPacketsEvent(
        _in_ const BUFF_DEST_READING_FSM_READ_NULL_PACKETS *p_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNullPacketsEvent");
    MS_EXPORT_READ_DONE  callback;
    MS_EXPORT_READ_STATUS status = MS_EXPORT_READ_STATUS_OK;
    XULONG num_bytes = 0;

    XI64 bytes64 = {{0, 0}}, bytes_aux64 = {{0, 0}};
    XULONG            max_bytes;
    XULONG bytes = 0, actual_bytes = 0;
    char              *p_dest = NULL ;
    XULONG            max_bytes_aux;
    XULONG bytes_aux = 0, actual_bytes_aux = 0;
    char              *p_dest_aux = NULL;
    
    XDEBUG_TRACE1_2("p_read_info->amount={%d, %d},",
		    MSUTILS::XI64Hi(&p_read_info->amount),
		    MSUTILS::XI64Low(&p_read_info->amount));
    /*
      no sense to read 0 bytes. If destination reqesuted
      zero bytes, then the fix should probably be there
    */
    MS_ASSERT(XI64GR(&(p_read_info->amount), &ms_zero64));
    
    num_bytes = MSUTILS::XI64Low(&p_read_info->amount);
    switch (m_reading_fsm_state)
    {
        case E_BUFF_DEST_READ_ST_IDLE:
	    
            ReadingFsmSetState(E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE);
	    
            /* request the need read */
	    m_buffer.GetWritePointers(
		&max_bytes,
		&p_dest,
		&max_bytes_aux,
		&p_dest_aux);
            XDEBUG_TRACE1_4("max_bytes=%d, p_dest=%p, max_bytes_aux=%d, p_dest_aux=%p",
			    max_bytes,
			    p_dest,
			    max_bytes_aux,
			    p_dest_aux);


            /* Note: MS_UTILS_PadBufferWithNullPackets requires that the given length will be a
             * multiplication of the given packet size. This means that we should make sure that we pass
             * it the proper length on each call*/
            if (max_bytes >= num_bytes) /* if the buffer is big enough */
            {
                bytes = num_bytes + (m_source_quantum_size - (num_bytes%m_source_quantum_size)); /* advance the read pointers in quantoms of m_source_quantum_size*/

                actual_bytes = num_bytes;
                actual_bytes_aux = 0;
		MSUTILS::PadBufferWithNullPackets(p_dest, 188, actual_bytes, true);
            }
            else /* if the buffer is too small (which means that we shall use the aux buffer as well)*/
            {
                if ((max_bytes%188) == 0) /* if the buffer is a multiplication of 188 */
                {
                    bytes = max_bytes;
                    actual_bytes = bytes;
		    MSUTILS::PadBufferWithNullPackets(p_dest, 188, actual_bytes, true);
                    num_bytes -= max_bytes;

                    if (num_bytes > max_bytes_aux)
                    {
                        bytes_aux = max_bytes_aux;
                        actual_bytes_aux = max_bytes_aux - (max_bytes_aux%188);
                    }
                    else
                    {
                        actual_bytes_aux = num_bytes;
                        bytes_aux = num_bytes + (m_source_quantum_size - (num_bytes%m_source_quantum_size)); /* advance the read pointers in quantoms of m_source_quantum_size*/

                    }
		    MSUTILS::PadBufferWithNullPackets(p_dest_aux, 188, actual_bytes_aux, true);

                }
                else /* if the buffer is not a multiplication of 188 */
                {
                    if (max_bytes < max_bytes_aux) /* if the buffer is smaller than the aux buffer, then we shall use the aux buffer */
                    {
                        bytes = max_bytes;
                        actual_bytes = 0;

                        if (num_bytes > max_bytes_aux)
                        {
                            /* No need to align the pointers to the quantum size, we do need to align the packet padding */
                            bytes_aux = max_bytes_aux;
                            actual_bytes_aux = max_bytes_aux - (max_bytes_aux%188);
                        }
                        else
                        {
                            /* No need to align the packet padding to the packet size, we do need to align the pointers to the quantum size */
                            actual_bytes_aux = num_bytes;
                            bytes_aux = num_bytes + (m_source_quantum_size - (num_bytes%m_source_quantum_size)); /* advance the read pointers in quantoms of m_source_quantum_size*/

                        }
			MSUTILS::PadBufferWithNullPackets(p_dest_aux, 188, actual_bytes_aux, true);
                    }
                    else /* else, the buffer is GE to the aux buffer, then we shall use the buffer */
                    {
                        bytes = max_bytes;
                        actual_bytes = max_bytes - (max_bytes%188);


			MSUTILS::PadBufferWithNullPackets(p_dest, 188, actual_bytes, true);

                        bytes_aux = 0;
                        actual_bytes_aux = 0;
                    }
                }

            }
            XDEBUG_TRACE1_4("bytes=%d, actual_bytes=%d, bytes_aux=%d, actual_bytes_aux=%d",
                    bytes, actual_bytes,
                    bytes_aux, actual_bytes_aux);

            m_buffer.AdvanceWritePointers((bytes + bytes_aux));
            XI64SetLong(&bytes64, 0, actual_bytes);
            XI64SetLong(&bytes_aux64, 0, actual_bytes_aux);

            /* if every thing works ok - increment buffer id */
            m_buffer_id++;

            m_bytes_waiting_released += (bytes + bytes_aux);
            break;

        case E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE:
        case E_BUFF_DEST_READ_ST_WAIT_READ_DONE:
            MS_ASSERT_ZERO("Read at unexpected state - return error");
            XERR_RAISE(status, MS_EXPORT_READ_STATUS_ERROR);
            break;

        case E_BUFF_DEST_READ_ST_INVALID:
        case E_BUFF_DEST_READ_ST_LAST:
            MS_ASSERT_ZERO("unknown state");
            XERR_RAISE(status, MS_EXPORT_READ_STATUS_ERROR);
            break;
    }

    XDEBUG_EXIT_POINT:
    /* notify ms_export on error state */
    callback = m_read_done_cb;
    m_read_done_cb = 0;
    callback(m_p_item,
            p_dest,
            bytes64,
            p_dest_aux,
            bytes_aux64,
            m_buffer_id,
            status);
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::IssueReadRequest()
/*!<
  \Description: Intiates a read cycle into the buffer according to 
  read request stored at m_pending_request_info.
  1. send set position command
  2. check how much empty space in buffer
  3. issue read to src filter
  \Parameters: 
  \Returns: 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IssueReadRequest");

    SRC_PULL_READ_INFO 	read_info;
    SRC_CMD 		set_pos_cmd;
    XULONG num_bytes_t;
    /* 1. send set position command to start of chunk */
    /* @todo can add huristic method when to call it, instead of calling each time */
    set_pos_cmd.tag = E_SRC_CMD_SET_POSITION_TAG;
    set_pos_cmd.data.set_position_data.position = m_pending_request_info.offset;

    XDEBUG_TRACE1_2("send set position tag command with pos=(%ld, %ld)",
		    MSUTILS::XI64Hi(&set_pos_cmd.data.set_position_data.position),
		    MSUTILS::XI64Low(&set_pos_cmd.data.set_position_data.position));

    m_p_attached_src->Command(this,
            &set_pos_cmd);


    /* 2. figure the read length */

    /* Get the free space in the buffer */
    m_buffer.GetWritePointers( 
	&read_info.max_bytes,
	&read_info.p_dest,
	&read_info.max_bytes_aux,
	&read_info.p_dest_aux);
    XDEBUG_TRACE1_4("free space is %d at %p and %d at %p",
		    read_info.max_bytes,
		    read_info.p_dest,
		    read_info.max_bytes_aux,
		    read_info.p_dest_aux);

    /* request to read as the minimum between reuested bytes & empty place in the buffer */
    XI64 max_bytes64, max_bytes_aux64, total64;
    XI64SetLong(&max_bytes64, 0, read_info.max_bytes);
    XI64SetLong(&max_bytes_aux64, 0, read_info.max_bytes_aux);
    XI64Add(&total64, &max_bytes64, &max_bytes_aux64);
    XLONG amount_high;
    XULONG amount_low;
    XI64GetLong(&(m_pending_request_info.amount), &amount_high, &amount_low);
    if (XI64GE(&total64, &(m_pending_request_info.amount)))
    {
        read_info.num_bytes = amount_low;
    }
    else
    {
        read_info.num_bytes = read_info.max_bytes + read_info.max_bytes_aux;
    }

    MS_ASSERT(m_source_quantum_size != 0u);
    XDEBUG_TRACE1_3("num_bytes=%d, m_pending_request_info.amount={%d, %d}",
		    read_info.num_bytes,
		    MSUTILS::XI64Hi(&m_pending_request_info.amount),
		    MSUTILS::XI64Low(&m_pending_request_info.amount));

    /* limit to the source quantum size */
    num_bytes_t = read_info.num_bytes % m_source_quantum_size;
    if (num_bytes_t < read_info.num_bytes)
    {
        read_info.num_bytes -= num_bytes_t;
    }
    else
    {
        XDEBUG_WARN1_1("num bytes < m_source_quantum_size. num_bytes=%d", read_info.num_bytes);
    }
    XDEBUG_TRACE1_1("new total request %d",
            read_info.num_bytes);
    /* 3. Issue the request */           
    m_p_attached_src->Read(this, 
            &read_info);

    XDEBUG_TRACE1_0("Read request issued");
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::HandleReleaseBufferEvent(
        const BUFF_DEST_READING_FSM_RELEASE_BUFFER 	*p_release_buffer)
/*!<
  \Description: 

  \Parameters: 
  \- p_read_info : Pointer to the read request.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReleaseBufferEvent");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_1("p_release_buffer->buffer_id=%d,",
            p_release_buffer->buffer_id);

    switch (m_reading_fsm_state)
    {
        case E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE:
            if (p_release_buffer->buffer_id == m_buffer_id)
            {
                /*
		   1. advance the buffer pointer
		   2. update m_bytes_waiting_released
		   3. change state to idle
                 */
                XDEBUG_TRACE1_2("releasing buffer with id = %d, and bytes = %d",
                        p_release_buffer->buffer_id,
                        m_bytes_waiting_released);
                /* remove the content that was read from the buffer */
                ms_status = m_buffer.AdvanceReadPointers(
		    m_bytes_waiting_released);
                MS_ASSERT(ms_status == MS_STATUS_OK);
		
                m_bytes_waiting_released = 0;
                ReadingFsmSetState(E_BUFF_DEST_READ_ST_IDLE);
            }
            else
            {
                MS_ASSERT_ZERO("releasing incorrect buffer id");
            }
            break;

        case E_BUFF_DEST_READ_ST_IDLE:
        case E_BUFF_DEST_READ_ST_WAIT_READ_DONE:
            MS_ASSERT_ZERO("Release buffer at unexpected state - return error");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;

        case E_BUFF_DEST_READ_ST_INVALID:
        case E_BUFF_DEST_READ_ST_LAST:
            MS_ASSERT_ZERO("unknown state");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }

    XDEBUG_EXIT_POINT:

    return;
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::HandleReadDoneEvent(    
        MS_STATUS         			 ms_status,
        const DEST_PULL_READ_DONE_INFO 	*p_read_done_info)
/*!<
  \Description: 
  process the RaedDone info, update it and pass it downstream.

  \Parameters: 
  \- ms_status : Status of ReadDone (so far).
  \- p_read_done_info: the ReadDone info
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");
    MS_EXPORT_READ_DONE	 callback;

    XDEBUG_TRACE1_2("IN this= %#x, ms_status = %s", this, MS_COMMON::StatusToString(ms_status));

    switch (m_reading_fsm_state)
    {
        case E_BUFF_DEST_READ_ST_WAIT_READ_DONE:
            /* process the request */
            ReadingFsmSetState(E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE);
            ProcessReadDone(ms_status, p_read_done_info);
            break;

        case E_BUFF_DEST_READ_ST_IDLE:
        case E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE:
            /* notify ms_export on error state */
            MS_ASSERT_ZERO("Got read done in illegal state");
            callback = m_read_done_cb;
            m_read_done_cb = NULL;
            callback(m_p_item,
                    NULL,
                    ms_zero64,
                    NULL,
                    ms_zero64,
                    m_buffer_id,
                    MS_EXPORT_READ_STATUS_ERROR);
            break;

        case E_BUFF_DEST_READ_ST_INVALID:
        case E_BUFF_DEST_READ_ST_LAST:
            MS_ASSERT_ZERO("Invalid  state");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::ProcessReadDone(
        _in_ MS_STATUS         		 ms_status,
        _in_ const DEST_PULL_READ_DONE_INFO *p_read_done_info)
/*!<
  \Description: performs the following:
   1. check return status
   2. advance buffer pointer
   3. generate status from returned num_bytes_read & pending_request_info
   4. advance bufferId
   5. raise cb to ms_export
  \Parameters: 
  \- ms_status : Status of ReadDone event.
  \- p_read_done_info: pointer to read done info
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessReadDone");

    DEST_CONTENT_HEADER 	 header;
    MS_EXPORT_READ_DONE		 callback;
    MS_EXPORT_READ_STATUS 	 ms_export_read_status = MS_EXPORT_READ_STATUS_OK;
    char                	*p_src= NULL; /* pointer to location of the start of
				   the content block to read */
    XULONG               	 num_bytes = 0; /* amount of data available at
				       the start position */
    char                	*p_src_aux = NULL; /* pointer to location of auxiliary
				       data to read (used for wrap around) */
    XULONG               	 num_bytes_aux = 0;	/* amount of auxiliary data available
					   at the auxiliary location */
    XLONG amount_high;
    XULONG amount_low;

    header = p_read_done_info->header;

    /*
      we should not get garbage only 
      A few words about my point of view regarding garbage only:
      If we decided we should handle headers with garbage only, 
      then we should add special handling here to not add the
      garbage to the buffer manager and update the header 
      to remove the garbage. Otherwise we will eventually try 
      to push garbage only upstream and this not good.
     */
    MS_ASSERT((header.packet_bytes_data > 0) || 
            (DESTINATION_HEADER_GET_TOTAL_BYTES(header) == 0));

    XDEBUG_TRACE1_1("ms_status = %s", MS_COMMON::StatusToString(ms_status));
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_7("First packet (%ld,%lu), garbage before %d, bytes %d, "
            "garbage after %d, is end of key frame %s, "
            "is dvb %s",
            MSUTILS::XI64Hi(&header.first_packet_number),
            MSUTILS::XI64Low(&header.first_packet_number),
            header.garbage_bytes_before,
            header.packet_bytes_data,
            header.garbage_bytes_after,
            XBOOL_TO_STRING(header.is_end_of_key_frame),
            XBOOL_TO_STRING(header.is_dvb_i_frame));

    /* Advance buffer pointers */

    ms_status = m_buffer.AdvanceWritePointers(
	DESTINATION_HEADER_GET_TOTAL_BYTES(header));



    XERR_GO(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_3(
	"-MS_BUFFER- buffer level is %d (%lu percent),"
	" bytes pushed are %lu",
	m_buffer.GetSize(),
	m_buffer.GetSize()*100/
	m_buffer.GetCapacity(),
	m_bytes_waiting_released);
    
    /* generate return value */
    
    /* request a chunk of the bytes to raise from the buffer */
    ms_status = m_buffer.GetReadPointers( 
	header.packet_bytes_data, /* size */
	m_bytes_waiting_released + header.garbage_bytes_before, /* from */
	&p_src,
	&num_bytes,
	&p_src_aux,
	&num_bytes_aux);
    /* We should not get an error unless we are out of sync */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    m_bytes_waiting_released += DESTINATION_HEADER_GET_TOTAL_BYTES(header);



    XDEBUG_TRACE1_5("raising up : %d from %x and (aux) %d from %x, "
            " already pushed %d",
            num_bytes,
            p_src,
            num_bytes_aux,
            p_src_aux,
            m_bytes_waiting_released);


    if (DESTINATION_HEADER_IS_FILE_DONE(header))
    {
        /* need to know how to handle all request after that */
        XDEBUG_TRACE1_0("saw edge of file");
    }

    /* generate the ms_export_read_status */
    /* check if read less than the requested amount.
       if amount_high > 0 then we abviously read less (we can read only XULONG number).
       Otherwise (amount is only XULONG number) - compare to amount_low */
    XI64GetLong(&(m_pending_request_info.amount), &amount_high, &amount_low); 
    if ((amount_high > 0) || 
            (((num_bytes + num_bytes_aux) < amount_low ) &&
                    !DESTINATION_HEADER_IS_FILE_DONE(header)) )
    {
        /* at this case should return some status */
        XDEBUG_TRACE1_4("ask to read %d bytes, but return only %d bytes (num_bytes = %d , num_bytes_aux = %d), and not in EOF",
                m_pending_request_info.amount,
                num_bytes + num_bytes_aux,
                num_bytes,
                num_bytes_aux);

        XDEBUG_TRACE1_0("set status to continue");
        ms_export_read_status = MS_EXPORT_READ_STATUS_CONTINUE;
    }

    /* if every thing works ok - increment buffer id */
    m_buffer_id++; 

    XDEBUG_EXIT_POINT:

    if (ms_status == MS_STATUS_FILE_READ_ERROR)
    {
        ms_export_read_status = MS_EXPORT_READ_STATUS_ERROR_IO;
    }
    else if (ms_status != MS_STATUS_OK)
    {
        /* set error status */
        ms_export_read_status = MS_EXPORT_READ_STATUS_ERROR;
    }
    else
    {
        /* do nothing, just to pass misra */
    }

    /* raise cb to ms_export */
    XI64 num_bytes64, num_bytes_aux64;
    XI64SetLong(&num_bytes64, 0, num_bytes);
    XI64SetLong(&num_bytes_aux64, 0, num_bytes_aux);
    callback = m_read_done_cb;
    m_read_done_cb = NULL;
    callback(m_p_item,
            p_src,
            num_bytes64,
            p_src_aux,
            num_bytes_aux64,
            m_buffer_id,
            ms_export_read_status);

    return;
}


/*---------------------------------------------------------------------------*/
MS_STATUS BUFF_DEST_FILTER::InitUserSpaceBuffers(void)
/*!<
  \Description: Init the user space buffers needed for stream export  
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InitUserSpaceBuffers");

    MS_STATUS      	ms_status = MS_STATUS_OK;
    XULONG         	sector_size;	/* used only as parameter to function */
    MS_PORT_VFS_STATUS 	vfs_stat; 

    XDEBUG_TRACE1_0("IN InitUserSpaceBuffers");

    /* check if user-space buffers are needed */
    if (MaxServersStreamExport > 0) 
    {	
        /* get XTVFS alignment */
        vfs_stat = MS_PORT_VFS_GetDiskProperties(&UserSpaceBufferAlignment, &sector_size) ;


        MS_XERR_AB(vfs_stat == E_MS_PORT_VFS_STATUS_SUCCESS);

        /* adding alignment size to buffer size
	   Shali : move CalculatedMaxBufferSizeStreamExport into UXLONG*/
        CalculatedMaxBufferSizeStreamExport = (UserSpaceBufferSizeStreamExport +
                UserSpaceBufferAlignment);

        /* declare needed memory for stream export server */
        ms_status = MEMORY_MGR::DeclareNeededMemory(
	    CalculatedMaxBufferSizeStreamExport,
	    (int)MaxServersStreamExport);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::HandlePrepareBufferForStreamExportJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_BUFF_DEST_PREPARE_FOR_SERVER_EXPORT job
  \Parameters:
  \- job_id : must be MS_JOB_ID_BUFFER_PUMP_PREPARE_FOR_FILE_XFER
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareBufferForServerExportJob");

    BUFF_DEST_FILTER *p_buff_dest = (BUFF_DEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == 
            (uint32_t) MS_JOB_ID_PREPARE_BUFFER_FOR_STREAM_EXPORT);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            p_buff_dest->DoPrepareBufferForStreamExportJob();
            break;

        case E_JOB_OPERATION_UNDO:
            p_buff_dest->UndoPrepareBufferForStreamExportJob();
            break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::DoPrepareBufferForStreamExportJob()
/*!<
  \Description: do all the necessary prepartion for using buffer for stream export 
  1. memory allocation for the buffer
  2. verify alignment
  3. construct buffer manager 

  \Parameters: 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoPrepareBufferForStreamExportJob");

    MS_STATUS 		 ms_status = MS_STATUS_OK;
    char          	*p_buffer;
    ITEM_VARIABLE 	 item_var;

    XDEBUG_TRACE1_0("In");

    /* Sanity check:
       get buffer params and check buffer wasn't allocated */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_BUFFER, &item_var);
    MS_ASSERT(item_var.u.buffer.address == XNULL);

    XDEBUG_TRACE1_3("Stream Export Buffer: Allocate: %u. Use: %d. Alignment %d",
            CalculatedMaxBufferSizeStreamExport,
            UserSpaceBufferSizeStreamExport,
            UserSpaceBufferAlignment);

    /* Allocating buffer */
    m_p_allocated_memory = 
	(char*) MEMORY_MGR::malloc (CalculatedMaxBufferSizeStreamExport);

    if(m_p_allocated_memory == XNULL)
    {
        MS_ASSERT_ZERO("Memory allocation failed for user space buffer.");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* Align buffer to XTVFS alignment boundary */
    /* the calculation is: (p_buffer + alignment_size) - 
                           (p_buffer + alignment_size) % alignment_size
     */
    p_buffer = (char*)(((XULONG)m_p_allocated_memory + UserSpaceBufferAlignment) &
            ALIGNMENT_MASK(UserSpaceBufferAlignment));

    /* Construct Buffer manager */
    m_buffer.SetBuffer(
	p_buffer,
	UserSpaceBufferSizeStreamExport);

    /* 
       set the buffer in the item.
       This is really not required since the buff dest is the 
       only one using the buffer.
       In normal playback where the display filter allocates the buffer 
       using CDI, the buffer pump gets the buffer from the item.
       Therefore for symmetry, we set the buffer in the item also here.
     */
    item_var.type = E_ITEM_VAR_TYPE_BUFFER;
    item_var.u.buffer.address = p_buffer;
    item_var.u.buffer.size = UserSpaceBufferSizeStreamExport;
    m_p_item->SetVariable(&item_var);

    XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        if (m_p_allocated_memory != XNULL)
        {
            /* in case of failure, free allocated memory */
	    MEMORY_MGR::free(m_p_allocated_memory);
            m_p_allocated_memory = NULL;
        }
    }

    m_p_item->JobDone(
	(uint32_t)MS_JOB_ID_PREPARE_BUFFER_FOR_STREAM_EXPORT,
	ms_status);
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::UndoPrepareBufferForStreamExportJob()
/*!<
  \Description: frees memory allocated for the buffer and destruct the buffer mgr
  \Parameters: 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UndoPrepareBufferForStreamExportJob");
    ITEM_VARIABLE item_var;

    XDEBUG_TRACE3_0("In");

    /* destruct buffer manager */
    (&m_buffer)->~BUFFER_MGR();

    /* buffer is removed - set it to null in the item. */
    item_var.type = E_ITEM_VAR_TYPE_BUFFER;
    item_var.u.buffer.address = 0;
    item_var.u.buffer.size = 0u;
    m_p_item->SetVariable(&item_var);


    MEMORY_MGR::free(m_p_allocated_memory);
    m_p_allocated_memory = NULL;

    m_p_item->JobUndone(
	(uint32_t)MS_JOB_ID_PREPARE_BUFFER_FOR_STREAM_EXPORT);
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::HandleQuerySrcFilterQuantumJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleQuerySrcFilterQuantumJob");

    BUFF_DEST_FILTER *p_buff_dest = (BUFF_DEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == (uint32_t)MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            p_buff_dest->DoQuerySrcFilterQuantumJob();
            break;

        case E_JOB_OPERATION_UNDO:
	    p_buff_dest->m_p_item->JobUndone((uint32_t)MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE);
            break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}
/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::DoQuerySrcFilterQuantumJob()
/*!<
  \Description: Handles the preparation of this job
  \Parameters: 
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DoQuerySrcFilterQuantumJob");

    SRC_PULL_QUERY query;

    XDEBUG_TRACE3_0("In");

    /* get quantum size and make sure it can work with the given buffer. */
    query.tag = E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE;
    m_p_attached_src->QueryProp(this, &query);

    m_source_quantum_size = query.data.quantum_data.num_bytes;


    m_p_item->JobDone(
            (uint32_t)MS_JOB_ID_QUERY_SRC_FILTER_QUANTUM_SIZE,
            MS_STATUS_OK);
}


/*---------------------------------------------------------------------------*/
MS_STATUS BUFF_DEST_FILTER::LoadConfiguration()
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Parameters: none
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status;

    /* load MaxServerStreamExport */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
            "MaxServersStreamExport",
            &MaxServersStreamExport);

    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* value must be positive */
    MS_ASSERT(MaxServersStreamExport >= 0);
    XDEBUG_TRACE1_1("MaxServersStreamExport = %d", MaxServersStreamExport);

    /* load UserSpaceBufferSizeStreamExport */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
            "UserSpaceBufferSizeStreamExport",
            &UserSpaceBufferSizeStreamExport);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("UserSpaceBufferSizeStreamExport = %d", UserSpaceBufferSizeStreamExport);

    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::HandleRegisterAtMsExportJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleRegisterAtMsExportJob");

    BUFF_DEST_FILTER 	*p_buff_dest    = (BUFF_DEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_REGISTER_AT_MS_EXPORT);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            XDEBUG_TRACE1_0("buff_dest register at ms_export");
            /* register at ms_export */
            MS_EXPORT_RegisterHandlerFilter(p_buff_dest->m_p_item,
					    (MS_FILTER*)p_buff_dest,
					    (MS_EXPORT_READ_FUNC)Read,
					    (MS_EXPORT_READ_NULL_PACKETS_FUNC)ReadNullPackets,
					    (MS_EXPORT_RELEASE_BUFFER_FUNC )ReleaseBuffer);
	    
            p_buff_dest->m_p_item->JobDone(
		(uint32_t)MS_JOB_ID_REGISTER_AT_MS_EXPORT,
		MS_STATUS_OK);
            break;
	    
        case E_JOB_OPERATION_UNDO:
            /* sanity check to verfiy the filter isn't in the middle of procceing information */
            MS_ASSERT(p_buff_dest->m_reading_fsm_state == E_BUFF_DEST_READ_ST_IDLE);
	    
            XDEBUG_TRACE1_0("buff_dest UN register at ms_export");
            /* unregister at ms_export */
            MS_EXPORT_UnregisterHandlerFilter(p_buff_dest->m_p_item);
            p_buff_dest->m_p_item->JobUndone(
		(uint32_t)MS_JOB_ID_REGISTER_AT_MS_EXPORT);
            break;
	    
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            XDEBUG_ERR1_0("Invalid type of operation");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void BUFF_DEST_FILTER::Read(
    MS_FILTER        *p_filter,
    MS_EXPORT_OFFSET     offset,
    MS_EXPORT_LENGTH     amount,
    MS_EXPORT_READ_DONE  cb)
{
    ((BUFF_DEST_FILTER*)p_filter)->ReadOp(offset, amount, cb);
}
/*---------------------------------------------------------------------------*/

void BUFF_DEST_FILTER::ReadNullPackets(
    MS_FILTER        *p_filter,
    MS_EXPORT_LENGTH     amount,
    MS_EXPORT_READ_DONE  cb)
{
    ((BUFF_DEST_FILTER*)p_filter)->ReadNullPacketsOp(amount, cb);
}
/*---------------------------------------------------------------------------*/

void BUFF_DEST_FILTER::ReleaseBuffer(
    BUFF_DEST_FILTER    *p_this,
    uint32_t              buffer_id)
{
    ((BUFF_DEST_FILTER*)p_this)->ReleaseBufferOp(buffer_id);
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *BUFF_DEST_FILTER::BuffDestReadingFsmEventToString(
        _in_ BUFF_DEST_READING_FSM_EVENT_TYPE buff_dest_reading_fsm_event_type)
/*!<
  \Description: returns a string representation of a 
                BUFF_DEST_READING_FSM_EVENT_TYPE
  \Parameters:
  \- buff_dest_reading_fsm_event_type : a BUFF_DEST_READING_FSM_EVENT_TYPE 
  \Returns: a string matching the buff_dest_reading_fsm_event_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BuffDestReadingFsmEventToString");

    switch(buff_dest_reading_fsm_event_type) 
    {
        case E_BUFF_DEST_READ_EV_INVALID:
            return "E_BUFF_DEST_READ_EV_INVALID";
        case E_BUFF_DEST_READ_EV_READ:
            return "E_BUFF_DEST_READ_EV_READ";
        case E_BUFF_DEST_READ_EV_READ_DONE:
        case E_BUFF_DEST_READ_EV_READ_NULL_PACKETS:
            return "E_BUFF_DEST_READ_EV_READ_NULL_PACKETS";
            return "E_BUFF_DEST_READ_EV_READ_DONE";
        case E_BUFF_DEST_READ_EV_RELEASE_BUFFER:
            return "E_BUFF_DEST_READ_EV_RELEASE_BUFFER";
        case E_BUFF_DEST_READ_EV_LAST:
            return "E_BUFF_DEST_READ_EV_LAST";
    }


    MS_ASSERT_ZERO("Invalid BUFF_DEST_READING_FSM_EVENT_TYPE to print");
    return "Illegal BUFF_DEST_READING_FSM_EVENT_TYPE";
}


/*---------------------------------------------------------------------------*/
const char *BUFF_DEST_FILTER::BuffDestReadingFsmStateToString(
        _in_ BUFF_DEST_READING_FSM_STATE buff_dest_reading_fsm_state)
/*!<
  \Description: returns a string representation of a BUFF_DEST_READING_FSM_STATE
  \Parameters:
  \- buff_dest_reading_fsm_state : a BUFF_DEST_READING_FSM_STATE 
  \Returns: a string matching the buff_dest_reading_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BuffDestReadingFsmStateToString");

    switch(buff_dest_reading_fsm_state) 
    {
        case E_BUFF_DEST_READ_ST_INVALID:
            return "E_BUFF_DEST_READ_ST_INVALID";
        case E_BUFF_DEST_READ_ST_IDLE:
            return "E_BUFF_DEST_READ_ST_IDLE";
        case E_BUFF_DEST_READ_ST_WAIT_READ_DONE:
            return "E_BUFF_DEST_READ_ST_WAIT_READ_DONE";
        case E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE:
            return "E_BUFF_DEST_READ_ST_WAIT_BUFFER_RELEASE";
        case E_BUFF_DEST_READ_ST_LAST:
            return "E_BUFF_DEST_READ_ST_LAST";
    }


    MS_ASSERT_ZERO("Invalid BUFF_DEST_READING_FSM_STATE to print");
    return "Illegal BUFF_DEST_READING_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

