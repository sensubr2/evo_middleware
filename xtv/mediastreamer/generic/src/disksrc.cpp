/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:
  The disksrcs minimal quantum is the LCM of a
  disk sector and the XTVFS DMA  memory-alignment-boundary, only whole
  sectors can be read from disk. This does not assure that every chunk of
  data read will consist only of whole packets, if half a packet was read
  the destination shall continue reading from the same point until the whole
  packet is done.
  When a non sector-aligned read is requested, if possible the amount is
  rounded up to the next sector boundary, if there is no room in client's
  buffer the amount is cropped to the previous sector boundary.
  
  The disksrc has one mode of operation:
  The destination buffer can handle garbage bytes before (chunk input) the
  requested content. In this mode as much data as possible is copied straight
  into the destination buffer.

  The disk src decleares EOF when the last possible LCM has been read, i.e.
  there could be another sector left on disk that is not read.
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
 
  prepare stages:
  open file
  acquire packet size (calculate lcm_size which is prefered read quantum)
  
\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
extern "C" {
/* system include files */
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

/* project include files */
#include "ms_types.h"
#include "ms_port.h" /* for msync */
#include "ms_xdebug.h"
#include "graphs.h"
#include "fs_server.h"
#include "config_mgr.h"
} // extern "C"

#include "memory_mgr.hpp"  /* for memory allocation */
#include "item.hpp"
#include "disksrc.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* 
   0 - to read in chunk os quantum_size
   1 - to read in chunks of lcm(quantum_size, packet_size)
*/
#define READ_QUANTUM_SIZE_LCM  1 

/* 
   0 - seek is sector size 
   1 - seek is the quantum size according to the above option
*/
#define SEEK_QUANTUM_SIZE      1


/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_disksrc_FILE_ID, "DISKSRC");

#define FS_SUCCESS_CODE(x) (((x) == E_FSSERVER_STATUS_SUCCESS) || \
       ((x)== E_FSSERVER_STATUS_BOF) || ((x)== E_FSSERVER_STATUS_EOF))

#define FS_NETWORK_CODE(x) (((x) == E_FSSERVER_STATUS_SERVER_ACCESS_DENIED) || \
			    ((x)== E_FSSERVER_STATUS_SERVER_BUSY) || \
			    ((x)== E_FSSERVER_STATUS_SERVER_NOT_AVAILABLE)|| \
			    ((x)== E_FSSERVER_STATUS_IP_LOST_CONNECTION) || \
			    ((x)== E_FSSERVER_STATUS_IP_REQUEST_TIMEOUT)|| \
			    ((x)== E_FSSERVER_STATUS_IP_CONNECTION_FAILED))

#define READ_SUCCEEDED(response_ext_read) \
        (FS_SUCCESS_CODE((response_ext_read).seek_stat) && \
         FS_SUCCESS_CODE((response_ext_read).read_stat) && \
         FS_SUCCESS_CODE((response_ext_read).get_boundaries_stat) && \
         FS_SUCCESS_CODE((response_ext_read).read_aux_stat))

/* seek and get_boundaries errors are not recoverable. 
   read and read_aux recover any error (there is no specific error code
   in XTVFS for bad sectors). */
#define IS_CONSIDERED_BAD_SECTOR(response_ext_read) \
        (FS_SUCCESS_CODE((response_ext_read).seek_stat) && \
         FS_SUCCESS_CODE((response_ext_read).get_boundaries_stat) && \
         ((!FS_SUCCESS_CODE((response_ext_read).read_stat)) || \
          (!FS_SUCCESS_CODE((response_ext_read).read_aux_stat))))

#define REACHED_BOF(response_ext_read) \
        (((response_ext_read).seek_stat == E_FSSERVER_STATUS_BOF) || \
         ((response_ext_read).get_boundaries_stat == E_FSSERVER_STATUS_BOF))

#define REACHED_EOF(response_ext_read) \
	(((response_ext_read).read_stat == E_FSSERVER_STATUS_EOF) || \
	((response_ext_read).read_aux_stat == E_FSSERVER_STATUS_EOF) || \
	((response_ext_read).get_boundaries_stat == E_FSSERVER_STATUS_EOF) || \
	((response_ext_read.seek_stat == E_FSSERVER_STATUS_EOF)))

#define IS_CONSIDERED_NETWORK_ERROR(response_ext_read)     \
    (FS_NETWORK_CODE((response_ext_read).seek_stat) ||	     \
     FS_NETWORK_CODE((response_ext_read).read_stat) ||	     \
     FS_NETWORK_CODE((response_ext_read).read_aux_stat))
	

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Config file params */
/* Since XTVFS errors are unexpected (example is that linux does not say this 
   is a bad sector or disk disconnection), then we have a mechanism to prevent
   repeated recovery trials. 
   KTAL @todo Change heuristics to check time since last recovery. */
XULONG DISKSRC_FILTER::MaxBadSectorRecoveryTimes;
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS DISKSRC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DISKSRC_FILTER::Init");
    MS_STATUS status = MS_STATUS_OK;

    /* load config file */
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_STREAM_FILE,
				  E_MS_FILTER_TYPE_DISK_SRC,
				  HandleOpenStreamFileJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DISKSRC_GET_PACKET_SIZE,
				  E_MS_FILTER_TYPE_DISK_SRC,
				  HandleGetPacketSizeJob);    

    XDEBUG_TRACE3_0("init complete\n");

XDEBUG_EXIT_POINT:    
    return MS_STATUS_OK;
}

/*===========================================================================*/
void DISKSRC_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS DISKSRC_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
DISKSRC_FILTER::DISKSRC_FILTER(_in_ ITEM             	*p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DISKSRC_FILTER::Construct");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* init super classes */
    m_type = E_MS_FILTER_TYPE_DISK_SRC;
    m_num_items = 0;

    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
        
    m_p_item = p_item;

    m_state = E_DISK_SRC_STATE_INVALID;

    m_read_quantum_size = 0;
    m_alignment_boundary = 0;

    m_num_bad_sector_recoveries_done = 0;

    m_pending_read_info.p_dest = NULL;
    m_pending_read_info.p_dest_aux = NULL;
    m_pending_read_info.num_bytes = 0;
    m_pending_read_info.max_bytes = 0;
    m_pending_read_info.max_bytes_aux = 0;

    m_fs_info.vfs_session_handle = 0;
    m_fs_info.file_handle = 0;
   
    return;
}

/*===========================================================================*/
DISKSRC_FILTER::~DISKSRC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("DISKSRC_FILTER::Destruct");
    XDEBUG_TRACE3_1("IN this= %#x\n", this);
    return;
}


/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*===========================================================================*/
void DISKSRC_FILTER::AttachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_DEST_PULL *p_other_dest_pull;

    MS_ASSERT((type >= E_ATTACH_SOURCE_FILTER) &&
		  (type <= E_ATTACH_COPIER));

    switch (type)
    {
	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid attach filter type");
	    break;

        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
				E_ATTACH_SOURCE_PULL,
				(MS_SRC_PULL*)this);
            break;
            
        case E_ATTACH_DEST_PULL:
            p_other_dest_pull = (MS_DEST_PULL*)p_other;
            p_other_dest_pull->AttachSource(p_item,
				this);
            break;
    }
    return;
}

/*===========================================================================*/
void DISKSRC_FILTER::DetachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    MS_ASSERT((type >= E_ATTACH_SOURCE_FILTER) &&
		  (type <= E_ATTACH_COPIER));
        
    XDEBUG_TRACE3_0("");

    switch (type)
    {
	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid detach filter type");
	    break;
	    
        case E_ATTACH_DEST_FILTER:
            DetachDest(p_item);
            break;
    }
    return;
}

/*===========================================================================*/
MS_FILTER *DISKSRC_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return (MS_FILTER*)XNULL;
}

/*===========================================================================*/
MS_FILTER *DISKSRC_FILTER::GetDest(ITEM  *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
		  (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("unknown command type");
	    break;

	case E_CMD_TYPE_SOURCE:
	    Command(NULL,
			   &p_cmd->data.src_cmd);
	    break;

	case E_CMD_TYPE_DEST:
	    m_p_attached_dest->Command(this,
			     &p_cmd->data.dest_cmd);
	    break;
    }
    return;
}


/*****************************************************************************\
  \SrcPull interface implementation
\*****************************************************************************/

/*===========================================================================*/
void DISKSRC_FILTER::AttachDest(_in_ ITEM     *p_item,
			       _in_ MS_DEST_PULL *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
    return;
}

/*===========================================================================*/
void DISKSRC_FILTER::DetachDest(_in_ ITEM    *p_item)
{
    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    return;
}


/*===========================================================================*/
MS_FILTER *DISKSRC_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*===========================================================================*/
void DISKSRC_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
			    _in_ const SRC_CMD *command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");

    MS_ASSERT((command->tag >= E_SRC_CMD_UNDEF_TAG) && 
		  (command->tag <= E_SRC_CMD_LAST_TAG));

    switch (command->tag)
    {
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    MS_ASSERT_ZERO("invalid command tag");
	    break;

        case E_SRC_CMD_SET_POSITION_TAG:
            /* calculate offset in file in bytes */
            XI64Mul(&m_client_offset64,
                     &command->data.set_position_data.position,
                    &m_packet_size64);
                    	    
            XDEBUG_TRACE3_2("Set position. client_offset64= (0x%x, 0x%x)\n",
			    MSUTILS::XI64Hi(&m_client_offset64),
			    MSUTILS::XI64Low(&m_client_offset64));
            break;
	default:
	    XDEBUG_TRACE1_1("ignoring command (%d)." , command->tag);
	    break;
    }
    return;
}

/*===========================================================================*/
void DISKSRC_FILTER::QueryProp(_in_ MS_DEST_PULL       *p_caller,
			      _in_out_ SRC_PULL_QUERY *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullQueryProp");

    XDEBUG_TRACE3_3("IN p_query= %#x, p_caller= %#x, query_tag= %d \n",
                    p_query, p_caller, p_query->tag);

    MS_ASSERT((p_query->tag >= E_SRC_PULL_QUERY_TAG_INVALID) &&
		  (p_query->tag <= E_SRC_PULL_QUERY_TAG_LAST));

    switch (p_query->tag)
    { 
	case E_SRC_PULL_QUERY_TAG_INVALID:
	case E_SRC_PULL_QUERY_TAG_LAST:
	    MS_ASSERT_ZERO("Invalid query tag");
	    break;

        case E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE:
	    MS_ASSERT(m_read_quantum_size > 0);
            p_query->data.quantum_data.num_bytes = m_read_quantum_size;
            XDEBUG_TRACE3_1("OUT p_query->quantum_data.num_bytes= %d \n",
                            p_query->data.quantum_data.num_bytes);
            break;
    
	case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
	    MS_ASSERT(m_alignment_boundary > 0);
	    p_query->data.alignment_data.alignment_size =
		m_alignment_boundary;
	    break;
    }
    return;
}


/*===========================================================================*/
void DISKSRC_FILTER::Read(_in_ MS_DEST_PULL     		*p_caller,
			 _in_ const SRC_PULL_READ_INFO 	*p_params)
{
    FSM_DATA fsm_data;
    fsm_data.p_read_info = p_params;

    Fsm(E_FSM_EVENT_READ,
	&fsm_data);

    return;
}

/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::HandleReadEvent(_in_ const SRC_PULL_READ_INFO *p_params)
/*!<
  \Description: Executes the read requests - accessing the file system
  \Parameters: 
  \- p_params : The paramaters passed witht he pre-read
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");

    int        		mod_result;
    XI64       		temp64;    

    XDEBUG_TRACE3_5("IN p_dest= %#x p_dest_aux= %#x num_bytes=%d, "
		    "max_bytes=%d, max_byte_aux=%d",
                    p_params->p_dest, 
		    p_params->p_dest_aux,
		    p_params->num_bytes,
		    p_params->max_bytes,
		    p_params->max_bytes_aux);
    
    /* sanity test */
    MS_ASSERT(p_params->num_bytes <=
	      (p_params->max_bytes + p_params->max_bytes_aux));
    /*
      The disk source should not get a request to read zero bytes.
      if there is such a request, the filter issuing that request
      should be fixed
    */
    MS_ASSERT(p_params->num_bytes > 0);

    /* initialze current_header for next read */
    memset(&m_current_header, 0, sizeof(m_current_header));

    /* Calculate the file_position on disk, from the client_offset by */
    /* rounding offset down to beginning of quantum size */
    /* position = client_offset - ( client_offset % quantum_size)  */
    /* TODO: currently seek_size == quantum size, if this changes, 
       Need to reconsider all read calculations */
    XI64Div(&temp64, &m_client_offset64, &m_seek_size64);
    XI64Mul(&m_file_offset64, &temp64, &m_seek_size64);
    
    XDEBUG_TRACE3_2("m_file_offset64 = [%ld, %lu]\n",
                    MSUTILS::XI64Hi(&m_file_offset64),
		    MSUTILS::XI64Low(&m_file_offset64));
    
    /* calculate the garbage before:
       GarbageBefore = client_offset - file_offset */           
    XI64Sub(&temp64, &m_client_offset64, &m_file_offset64);
    m_current_header.garbage_bytes_before = MSUTILS::XI64Low(&temp64);
        
    /* calculate first packet number in the payload */
    /* first_packet_number = int (client_offset64 / packet_size)  */
    XI64Div(&m_current_header.first_packet_number,
	    &m_client_offset64, &m_packet_size64);

    /* Calculate offset into first packet */
    /* offset_into_first_packet =
       client_offset64 - (first_packet_num * packet_size) */
    XI64Mul(&temp64, &m_current_header.first_packet_number,
	    &m_packet_size64);
    XI64Sub(&temp64, &m_client_offset64, &temp64);
    m_current_header.offset_into_first_packet = MSUTILS::XI64Low(&temp64);

    /* set number of content bytes */
    m_current_header.packet_bytes_data = p_params->num_bytes;
    
    /* calculate garbage after: round amount UP to end of a quantum block.
       GarbageAfter = read_quantum_size - 
		       ((garbage_before + num_bytes) % read_quantum_size))
       i.e. either 0 or what's necessary to fill up to a full quantum. */
    mod_result = (m_current_header.garbage_bytes_before +
	          p_params->num_bytes)
	         % m_read_quantum_size;
    if (mod_result != 0)
    {
        /* calculate amount of garbage to add */
        /* garbage_bytes_after = read_quantum_size - mod_result */
        m_current_header.garbage_bytes_after =
	    m_read_quantum_size - mod_result;
    }
    else
    {
	m_current_header.garbage_bytes_after = 0;
    }

    XDEBUG_TRACE3_4("about to read from disk, bytes = %d, garbage_before =%d,"
		    " garbage_after = %d, is _aligned = %s",
		    m_current_header.packet_bytes_data,
		    m_current_header.garbage_bytes_before,
		    m_current_header.garbage_bytes_after,
		    XBOOL_TO_STRING(IS_ALIGNED(p_params->p_dest, 
					       m_alignment_boundary)));
		    
    ReadIntoDestinationBuffer(p_params);
       
    XDEBUG_TRACE3_2("current_header to read is %s, total_size = %d",
		    MSUTILS::HeaderToString(&m_current_header),
		    DESTINATION_HEADER_GET_TOTAL_BYTES(
			m_current_header));
    return;
}

/*===========================================================================*/
void DISKSRC_FILTER::ReadIntoDestinationBuffer(
    _in_ const SRC_PULL_READ_INFO  *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadIntoDestinationBuffer");

    /* copy the original read info to the filter's persistant data.
       This info is required after FS Server callback is returned, in order
       to calculate the pointers for bad sector recovery by null padding of
       the given buffer */
    m_pending_read_info = *p_params;

    /* since we added garbage before and after, we need to make sure that
       it still fits into the destination's buffer. If it doesn't fit we'll
       remove units of read_quantum until it does fit.
       (since we added garbage before and after, it can be at most two
       read_quantums larger than the given space) */
    if (DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_header)
	> (p_params->max_bytes + p_params->max_bytes_aux))
    {
	XDEBUG_TRACE2_2("truncate read amount %d to max bytes=%d.", 
			DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_header),
			(p_params->max_bytes + p_params->max_bytes_aux));
	TruncateHeaderToQuantums(p_params->max_bytes + p_params->max_bytes_aux);
    }

    m_pending_read_info.max_bytes_aux = 0;

    m_pending_read_info.max_bytes =
	DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_header);
    
    /* divide read into the different parts of destination buffer */
    if (m_pending_read_info.max_bytes > p_params->max_bytes)
	/* no room at first position */
    {
	m_pending_read_info.max_bytes_aux =
	    m_pending_read_info.max_bytes - p_params->max_bytes;
	m_pending_read_info.max_bytes = p_params->max_bytes;
    }

    /* assert that sizes are multiples of read_quantum_size */
    MS_ASSERT(((m_pending_read_info.max_bytes %
		m_read_quantum_size) == 0) &&
	      ((m_pending_read_info.max_bytes_aux %
		m_read_quantum_size) == 0));
	
    /* make sure we're properly aligned */
    /* NOTE: This assert will fail on appended data files 
       (disk copy chain), as we can not garanty alignment of
       second part. 
       TODO: If appended disk copy of data files needed - 
             need to make it work */
    MS_ASSERT(IS_ALIGNED(m_pending_read_info.p_dest,
			 m_alignment_boundary));
    /* make sure we're properly aligned */
    MS_ASSERT(IS_ALIGNED(m_pending_read_info.p_dest_aux,
			 m_alignment_boundary));

    /* after all calculation, update also m_current_header with pointer and length*/
    m_current_header.p_src = m_pending_read_info.p_dest;
    m_current_header.num_bytes = m_pending_read_info.max_bytes;
    m_current_header.p_src_aux = m_pending_read_info.p_dest_aux;
    m_current_header.num_bytes_aux = m_pending_read_info.max_bytes_aux;

    FS_SERVER_ExtendedRead(
	FileReadCallback,
	this,
	&(m_fs_info),
	&(m_file_offset64),
	MS_SEEK_MODE_SET,
	m_pending_read_info.p_dest,
	m_pending_read_info.max_bytes,
	m_pending_read_info.p_dest_aux,
	m_pending_read_info.max_bytes_aux,
	XTRUE);

    return;
}

/*===========================================================================*/
void DISKSRC_FILTER::TruncateHeaderToQuantums(_in_ XULONG         max_size)
{
    XULONG new_size;
    DEST_CONTENT_HEADER temp_header = m_current_header;

    /* 
       Truncating is necessary On EOF, when the last read gave less than 
       whole quantum. We cut bytes so that next read (e.g. if file will meanwhile 
       grow..) will also start at aligned address. 
    */

    new_size =
	ROUND_DOWN(max_size, m_read_quantum_size);

    /* we need to split only if we want less than the whole header */
    /* TODO: Maybe split should just return the header itself if
       there's nothing to split */
    /* TODO: Check if split header has a bug when new_size == 0 */
    if (new_size < DESTINATION_HEADER_GET_TOTAL_BYTES(temp_header))
    {
	MSUTILS::SplitHeader(
	    &temp_header,
	    MSUTILS::XI64Low(&m_packet_size64),
	    new_size,
	    &m_current_header,
	    NULL);
    }

    return;
}

/*===========================================================================*/
void DISKSRC_FILTER::CancelRead(_in_ MS_DEST_PULL  *p_caller)
{
    /* since a read from disk can't be cancelled, this event is just ignored */
    return;
}
    


/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::HandleReadDoneEvent(FSSERVER_CLIENT_RESPONSE *p_response)
/*!<
  \Description: Analyzes the response from the fs-server and posts a read-done
  \Parameters: 
  \- p_response: Pointer to the response struct of the filesystem server
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");

    XI64                        size64;
    XI64                        lowest_eof64;
    DEST_PULL_READ_DONE_INFO    read_done_info;
    unsigned int                amount_read;
    XULONG                      total_bytes_read_till_eof;
    MS_STATUS                   ms_status = MS_STATUS_OK;
    ITEM_VARIABLE               item_variable;
    DEST_CONTENT_HEADER         temp_header = m_current_header;
    XULONG 			mod_result;

    XDEBUG_TRACE3_0("IN \n");

    /* initialize struct */
    memset(&read_done_info, 0, sizeof(read_done_info));

    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable));
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);
    
    XDEBUG_TRACE3_1("is_data_file=%s",
		    XBOOL_TO_STRING(item_variable.u.is_data_file.result));
  
    /* There was an error from the file system */
    if (!READ_SUCCEEDED(p_response->response.response_ext_read))
    {
	XBOOL was_read_fixed = XFALSE;
	MS_STATUS err_stat_to_raise; 

	if (IS_CONSIDERED_NETWORK_ERROR(p_response->response.response_ext_read))
	{
	    XDEBUG_ERR1_0("Network error. Not trying to recover");
	    err_stat_to_raise=GetNetErrorMsStatusFromReadResponse(&(p_response->response.response_ext_read));
	}
	else
	{
	    err_stat_to_raise = MS_STATUS_FILE_READ_ERROR;
	    XDEBUG_ERR1_0("Trying to recover from FS error ...");
	/* Try to fix read error */
	RecoverFsReadError(&(p_response->response.response_ext_read),
			   item_variable.u.is_data_file.result,
			   &was_read_fixed);
	    XDEBUG_ERR1_1("%s", ((was_read_fixed) ? "SUCCEEDED" : "FAILED"));

	}
	if (was_read_fixed == XFALSE)
	{
	    m_current_header.garbage_bytes_before = 0;
	    m_current_header.packet_bytes_data = 0;
	    m_current_header.garbage_bytes_after = 0;
	    XERR_RAISE(ms_status, err_stat_to_raise);
	}
    }

    /* Good result from file system - go on processing */
    amount_read = p_response->response.response_ext_read.read_nbytes +
	p_response->response.response_ext_read.read_nbytes_aux;

    /* we must have recieved the amount of bytes we requested, unless EOF */
    if ((amount_read !=
	 DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_header))
	&& (!REACHED_BOF(p_response->response.response_ext_read))
	&& (!REACHED_EOF(p_response->response.response_ext_read)))
    {
	XERR_RAISE(ms_status, MS_STATUS_FILE_READ_ERROR);
    }
	
    /* not sure when we should expect a BOF, so we'll just
       "cross the bridge when we reach it", understand better */
    if (p_response->response.response_ext_read.seek_stat ==
	E_FSSERVER_STATUS_BOF)
    {
	MS_ASSERT_ZERO("Have we reached the BOF bridge already?");
    }

    /* update number of bytes read if less bytes were copied */
	
    /* check BOF */
    if (REACHED_BOF(p_response->response.response_ext_read))
    {
	/* TODO: get the highest BOF position between XTVFS and VFS.
	   However, it is not expected that we get XTVFS BOF, but only 
	   VFS EOF. So only the VFS BOF is considered for now. */
	
	/* check if VFS BOF is greater than client position (i.e. the position
	   where we planned to read from, not including going back to whole-LCM 
	   seek point) -  report BOF */
	if (XI64GR(&(p_response->response.response_ext_read.vfile_start_byte),
		   &m_client_offset64))
	{
	    XDEBUG_ERR2_0("reached V-file BOF. If we got here the positioner or"
			  " MDI are out of sync! MDI should have stopped us!");
	    
	    m_current_header.is_begin_of_file = XTRUE;
	    m_current_header.garbage_bytes_before = 0;
	    m_current_header.packet_bytes_data = 0;
	    m_current_header.garbage_bytes_after = 0;
	}
    }
    
    /* check EOF stream file */
    if ((REACHED_EOF(p_response->response.response_ext_read)) &&
	     (item_variable.u.is_data_file.result == XFALSE)) 
    {
	/* get the lowest EOF between XTVFS and VFS */

	/* calculate physical FS EOF: file offset + amount read */
	XI64SetLong(&lowest_eof64, 0, amount_read);
	XI64Add(&lowest_eof64, &lowest_eof64, &m_file_offset64);
	    
	/* if the physical EOF greater than vfile EOF:
	   set the vfile EOF as the lowest EOF */
	if (XI64GR(&lowest_eof64, 
		   &(p_response->response.response_ext_read.vfile_end_byte)))
	{
	    XI64Set(&lowest_eof64, 
		    &(p_response->response.response_ext_read.vfile_end_byte));
	}

		
	/* Case 1: client offset > EOF
	   illegal case in positioner. MDI should have stopped us
	   before this read! */
	if (XI64GR(&m_client_offset64, &lowest_eof64))
	{
	    XDEBUG_WARN2_0("reached EOF before client offset. "
			  "If we got here the positioner or MDI "
			  "are out of sync!");

	    m_current_header.is_end_of_file = XTRUE;
	    m_current_header.garbage_bytes_before = 0;
	    m_current_header.packet_bytes_data = 0;
	    m_current_header.garbage_bytes_after = 0;
	}

	/* Case 2: client offset = EOF 
	   EOF is exactly at required start position, 
	   report zero data and EOF */
	else if (XI64Equal(&m_client_offset64, &lowest_eof64))
	{
	    XDEBUG_TRACE1_2("Reached EOF exactly at beginning of chunk [%lu,%ld]"
			    ", reporting EOF and empty header",
			    MSUTILS::XI64Hi(&lowest_eof64),
			    MSUTILS::XI64Low(&lowest_eof64));
	    m_current_header.is_end_of_file = XTRUE;
	    m_current_header.garbage_bytes_before = 0;
	    m_current_header.packet_bytes_data = 0;
	    m_current_header.garbage_bytes_after = 0;
	} 

	/* Case 3: client offset < EOF
                   client offset + packet byte data >= EOF
	   This is the normal EOF case, where we attemp to read
	   "packet byte data" bytes, but got EOF in the middle 
	   (not in the middle of the garbage before!) */
	else
	{
	    /* size = client_offset + current_header.packet_bytes */
	    XI64SetLong(&size64, 0, m_current_header.packet_bytes_data);
	    XI64Add(&size64, &size64, &m_client_offset64);
		
	    m_current_header.is_end_of_file = XTRUE;
	    /* EOF is in the middle of the data we planned to read.
	       Push the data that was read, and mark as 
	       "garbage bytes after" the part read that is after EOF */
	    if (XI64GR(&size64, &lowest_eof64))
	    {		
		/* calculate EOF position in num bytes:
		   packets to eof = 
		   EOF position - file offset (start read position) */
		XI64Sub(&size64, &lowest_eof64, &m_file_offset64);
		
		/* the packets read till eof must be long, since
		   the whole amount that we have requested to read is long */
		MS_ASSERT(MSUTILS::XI64Hi(&size64) == 0);
		
		total_bytes_read_till_eof = MSUTILS::XI64Low(&size64);
		
		/* update the new amount of legal data that was read,
		   according to total bytes read without the garbage before */
		m_current_header.packet_bytes_data =
		    total_bytes_read_till_eof - 
		    m_current_header.garbage_bytes_before;
		
		/* update the garbage after to include all the bytes from 
		   vfile EOF till end */
		m_current_header.garbage_bytes_after =
		    amount_read - total_bytes_read_till_eof;
	    }
	    /* EOF is exactly at the end of the data we planned to read */
	    else
	    {
		XDEBUG_TRACE1_2("Reached EOF exactly at end of chunk, [%lu,%ld], "
				"BUT now we do reporting in header",
				MSUTILS::XI64Hi (&lowest_eof64),
				MSUTILS::XI64Low(&lowest_eof64));
	    }	    
	} 

	MS_MIL_DBG_2("-MS_EOF- Source Filter of xcon=0x%x Reached EOF. Total number of bytes in header is %d", this->m_p_item->GetXconnection(), DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_header));

    }
    /* EOF at data file */
    else if ((REACHED_EOF(p_response->response.response_ext_read)) &&
	     (item_variable.u.is_data_file.result == XTRUE))
    {
	/* 
	   Data Files: truncate header according to all the amount read
	   (data file is not expected to grow, and we shall read each byte, 
	   so read whatever is left. And we cannot go on reading at same 
	   point in file (might not be a sector?) 
	   or in memory (address might not be aligned).
	*/
	XDEBUG_TRACE3_2("Data files: read: %d expected %d", 
			amount_read, 
			m_current_header.packet_bytes_data);
	MSUTILS::SplitHeader(
	    &temp_header,
	    MSUTILS::XI64Low(&m_packet_size64),
	    amount_read,
	    &m_current_header,
	    (DEST_CONTENT_HEADER*)XNULL);
	
    } /* EOF */
    
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE; trace is out in release */
	XDEBUG_TRACE3_0("Not at BOF or EOF");
    }
   

    /* if it's stream file , verify the read is aligned to read_quantum_size and packet_size 
     if it isn't aligned increase garbage_after so it will be aligned. */
    if ( item_variable.u.is_data_file.result == XFALSE ) /* stream file*/
    {
	/* total bytes must be aligned to read_quantum_size (lcm) 
	 if it is not aligned, increase garbage_after so it will be aligned. */
	if ((DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_header) % m_read_quantum_size) != 0 )
	{ 
	    /* calculate garbage after: round amount UP to end of a quantum block. */
	    /* garbage_after += read_quantum_size - */
	    /* ((garbage_before + data_bytes + garbage_after) % read_quantum_size)) */
	    /* i.e. what's necessary to fill up to a full quantum. */
	    mod_result = DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_header)
		% m_read_quantum_size ;

	    XDEBUG_TRACE1_2("total_bytes_in_header wasn't aligned to read_quantum_size, g_after = %d,"
			    " increase g_after by %d to fix alignment",
			    m_current_header.garbage_bytes_after,
			    m_read_quantum_size - mod_result);

	    /* calculate amount of garbage to add to garbage_after */
	    /* garbage_bytes_after += read_quantum_size - mod_result */
	    m_current_header.garbage_bytes_after += (m_read_quantum_size - mod_result);

	}
	
	/* packet_bytes_data must be aligned to packet size 
	 if it is not aligned, decrease packet_bytes_data and increase garbage_after so it will be aligned */
	if ((m_current_header.packet_bytes_data % m_p_item->GetPacketSize()) != 0)
	{
	    /* calculate amount of bytes to move from packet_bytes_data to garbage_after */
	    /* so packet_bytes_data will be aligned to packet size*/
	    /* mod_result = packet_bytes_data % packet_size */
	    /* i.e. the amount of bytes to move.*/
	    mod_result = m_current_header.packet_bytes_data % m_p_item->GetPacketSize() ;

	    XDEBUG_TRACE1_2("m_current_header.packet_bytes_data wasn't aligned to packet size."
			    " packet_bytes_data = %d, reduce it by %d",
			    m_current_header.packet_bytes_data,
			    mod_result);

	    /* remove these bytes from packet_bytes_data */
	    m_current_header.packet_bytes_data -= mod_result;
	    /* add these bytes to garbage_after */
	    m_current_header.garbage_bytes_after += mod_result;

	}
    } /* end of stream file*/
    
    /* if we ended up with header with no data, there is no need for the garbage */
    if (m_current_header.packet_bytes_data == 0)
    {
        m_current_header.garbage_bytes_after = 0;
        m_current_header.garbage_bytes_before = 0;
    }
	
    /* update client position */    
    /* TODO: Check that it is ok to update the client size by 
       packet_bytes_data only  */
    XI64SetLong(&size64, 0, m_current_header.packet_bytes_data);
    XI64Add(&m_client_offset64,
	    &m_client_offset64, &size64);
    
XDEBUG_EXIT_POINT:
    
    /* set read_done header */
    read_done_info.header = m_current_header;

    XDEBUG_TRACE3_1("issue read done on %s", MSUTILS::HeaderPointersToString(&m_current_header));
    /* notify dest that read was done */
    m_p_attached_dest->ReadDone(this,
		      ms_status,
		      &read_done_info);
   
					   
    return;
}

/** 
 * @brief Recover after read error from FS. If the error is recoverable, 
 * pad the read chunk with null packets, and fix the read response.
 * @pre Read Done event from FS SERVER
 * 
 * @param p_response_ext_read read result
 * @param is_data_file whether the current file is data or stream file
 * @param p_was_read_fixed [out] whether the readed chunk was recovered or not
 * 
 * @temporal synchronous, immediate
 * @sa FS_SERVER_ExtendedRead
 */
void DISKSRC_FILTER::RecoverFsReadError(
    _in_  FSSERVER_RESPONSE_EXTENDED_READ *p_response_ext_read,
    _in_  XBOOL                            is_data_file,
    _out_ XBOOL                           *p_was_read_fixed)
{
    XDEBUG_DEFINE_FUNC_INFO("RecoverFsReadError");

    *p_was_read_fixed = XFALSE;

    /* KTAL @note 1) the null padding is going to be done on the whole read 
       request. This might be changed to:
       - Set a max bytes to pad on config file, and pad only to this amount.
       - What should be this value ? Is there such "optimal" size ? 
       - Fix HandleReadDone() to handle cases that read returns "success", but 
       the amount of bytes read are less than requested.
       @note 2) implementing this will cause another Read() request at the same position  
       that the bad sector was found, since we DO NOT KNOW where exactly in the 
       chunk we have a bad sector (could be anywhere within the first read attempt).
       Means that we could bump into the bad sector one more time. 
       --- Pros: smaller jump (as per config file desicion)
       --- Cons: bump into bad sector disk timeout again. 

       OPTIONAL: If recovery was done, add "discontinuity" in the dest header, and
       add stream_inject_discontinuity to the demux at this point. 
       Currently BCM are not doing anything with that information if not at OTF mode. */
       
    /* Perform the recovery only if:
       1. Only on Stream file ! do not recover data files.
       2. Didn't recover more than Max times, according to config file.
       (MaxBadSectorRecoveryTimes=0 means that recovery shouldn't be done).
       3. Read Error is recoverable (not recovering from Seek / VFS errors!) */
    if ((is_data_file == XFALSE) &&                                             /* 1 */
	(m_num_bad_sector_recoveries_done < MaxBadSectorRecoveryTimes) && /* 2 */
	((XBOOL)IS_CONSIDERED_BAD_SECTOR(*p_response_ext_read) == XTRUE))       /* 3 */
    {
	XDEBUG_WARN1_2("-MS_RECOVERY- Going to recover from FS BAD SECTOR error! "
		       "num_recoveries_so_far=%lu, max_recoveries=%lu.",
		       m_num_bad_sector_recoveries_done,
		       MaxBadSectorRecoveryTimes);

	/* fix read request, if needed */
	if (!FS_SUCCESS_CODE(p_response_ext_read->read_stat))
	{
	    XDEBUG_TRACE1_1("-MS_RECOVERY- Read failed: stat=%d.",
			    p_response_ext_read->read_stat);
	    
	    FixBadSectorBuffer(m_pending_read_info.max_bytes, 
			       m_pending_read_info.p_dest,
			       &(p_response_ext_read->read_nbytes),
			       &(p_response_ext_read->read_stat));
	}

	/* handle aux bytes */
	if ((m_pending_read_info.max_bytes_aux != 0) &&
	    (!FS_SUCCESS_CODE(p_response_ext_read->read_aux_stat)))
	{
	    XDEBUG_TRACE1_1("-MS_RECOVERY- Read Aux failed: stat=%d.",
			    p_response_ext_read->read_aux_stat);
	    
	    FixBadSectorBuffer(m_pending_read_info.max_bytes_aux, 
			       m_pending_read_info.p_dest_aux,
			       &(p_response_ext_read->read_nbytes_aux),
			       &(p_response_ext_read->read_aux_stat));
	    

	}

	/* increase the number of recoveries done */
	m_num_bad_sector_recoveries_done++;
	
	*p_was_read_fixed = XTRUE;
    }

    return;
}

/** 
 * @brief Fix given buffer by covering it with null padding, fix also
 *        the buffers status and num valid bytes.
 * 
 * @param num_bytes num of bytes to fix in the buffer
 * @param p_buffer pointer to the buffer
 * @param p_read_num_bytes returned fixed num bytes 
 * @param p_read_stat returned fixed read status
 * 
 * @temporal synchronous, immediate
 * @sa RecoverFsReadError
 */
void DISKSRC_FILTER::FixBadSectorBuffer(
    _in_     XULONG           num_bytes, 
    _in_out_ char            *p_buffer,
    _out_    int             *p_read_num_bytes,
    _out_    FSSERVER_STATUS *p_read_stat)
{
    XDEBUG_DEFINE_FUNC_INFO("FixBadSectorBuffer");

    XULONG        packet_size = MSUTILS::XI64Low(&m_packet_size64);

    XDEBUG_TRACE1_3("-MS_RECOVERY- Read failed: stat=%d, p_buffer=0x%x, "
		    "num_bytes=%d.",
		    *p_read_stat,
		    p_buffer,
		    num_bytes);

    MS_XERR_AB((num_bytes % packet_size) == 0);
    
    MSUTILS::PadBufferWithNullPackets(
	(char *)p_buffer,       /* buffer start */
	packet_size,            /* packet size */
	num_bytes,             /* number of bytes to add */
        true);                /* do sync */

    /* override response from fs server */
    *p_read_stat = E_FSSERVER_STATUS_SUCCESS;
    *p_read_num_bytes = num_bytes;
    
XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::Fsm(_in_ FSM_EVENT        event,
		 _in_ FSM_DATA         *p_data)
/*!<
  \Description: The finite state machine
  \Parameters: 
  \- event  : The event sent to the fsm
  \- p_data   : Pointer to the attached data sent with the event
  
  \-Notes :
        Functions that change the state :
            FilterPreapre
            
        No function checks the state.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");
    
    XDEBUG_TRACE2_3("this 0x%x Received event %s, in state %s",
		    this,
		    DiskSrcFsmEventToString(event),
		    DiskSrcFsmStateToString(m_state));

    MS_ASSERT((m_state >= E_DISK_SRC_STATE_INVALID) &&
		 (m_state <= E_DISK_SRC_STATE_LAST));

    switch (m_state)
    {
	case E_DISK_SRC_STATE_INVALID:
	case E_DISK_SRC_STATE_LAST:
	    MS_ASSERT_ZERO("Unknown state");
	    /*ignore*/
	    break;

        case E_DISK_SRC_STATE_IDLE:
	    MS_ASSERT((event >= E_FSM_EVENT_INVALID) &&
			  (event <= E_FSM_EVENT_LAST));
            switch (event)
            {                        

		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_READ_DONE:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				       "E_DISK_SRC_STATE_IDLE");
		    /*ignore*/
		    break;
          
                case E_FSM_EVENT_READ:
		    SetState(E_DISK_SRC_STATE_WAITING_READ_DONE);
		    HandleReadEvent(p_data->p_read_info);
		    break;		    
            }            
	    break;
        
        case E_DISK_SRC_STATE_WAITING_READ_DONE:
	    MS_ASSERT((event >= E_FSM_EVENT_INVALID) &&
			  (event <= E_FSM_EVENT_LAST));
            switch (event)
            {                         
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_READ:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				       "E_DISK_SRC_STATE_WAITING_READ_DONE");
		    /*ignore*/
		    break;

                case E_FSM_EVENT_READ_DONE:
                    SetState(E_DISK_SRC_STATE_IDLE);
                    HandleReadDoneEvent(p_data->p_fs_response);
                    break;                    
            }            
            break;                       
    }
    return;
}

/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::SetState(_in_ DISK_SRC_STATE state)
/*!<
  \Description: Sets the state for the finite state machine
  \Parameters: 
  \- state : The new state
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");
    
    XDEBUG_TRACE2_3("this 0x%x changing from state %s to %s",
		    this,
		    DiskSrcFsmStateToString(m_state),
		    DiskSrcFsmStateToString(state));
    m_state = state;

    return;
}


/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::FileReadCallback( _in_ FSSERVER_CLIENT_RESPONSE *p_response)
/*!<
  \Description: Called by the FS-Server on read completion
  \Parameters: 
  \- p_response: Pointer to the response structure
  \Returns: None
  \*---------------------------------------------------------------------------*/
{   
    FSM_DATA fsm_data;
    
    fsm_data.p_fs_response = p_response;
    
    ((DISKSRC_FILTER *)(p_response->p_user_data))->Fsm(E_FSM_EVENT_READ_DONE,
			   &fsm_data);

    return;
}


/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::HandleOpenStreamFileJob(
    uint32_t        job_id, 
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_STREAM_FILE job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_OPEN_STREAM_FILE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenStreamFileJob");

    const char                 *p_file_name;
    xtvfsMode                   mode;
    ITEM_VARIABLE               item_variable;
    DISKSRC_FILTER             *p_disksrc = (DISKSRC_FILTER*)p_user_data;
    
    XDEBUG_TRACE3_0("IN \n");

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_STREAM_FILE);
 
    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable)); 
    p_disksrc->m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);
    
    XDEBUG_TRACE3_1("is_data_file=%s",
		    XBOOL_TO_STRING(item_variable.u.is_data_file.result));

    /* determine file opening mode (data or stream file) */
    if (item_variable.u.is_data_file.result)
    {
	mode = (unsigned)XFS_MODE_RD_ONLY | (unsigned)XFS_MODE_DFS;
    }
    else
    {
	mode = (unsigned)XFS_MODE_RD_ONLY | (unsigned)XFS_MODE_VFS;
    }

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* get src file name */
	    p_disksrc->m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_SOURCE_FILE_NAME,
		&item_variable);
            p_file_name = item_variable.u.source_file.p_name;
  
            /* Use the FS server to open the file*/
            FS_SERVER_Open(
                FileOpenCallback,
                p_disksrc,
                (char*)p_file_name,
		&p_disksrc->m_fs_info,
                mode);
	    break;

	case E_JOB_OPERATION_UNDO:
	    /* close file */
            FS_SERVER_Close(FileCloseCallback, 
                    p_disksrc,
			      &(p_disksrc->m_fs_info));

	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::FileOpenCallback( _in_ FSSERVER_CLIENT_RESPONSE *p_response)
/*!<
  \Description: Called by the FS-Server on open completion
  \Parameters: 
  \- p_response: Pointer to the response structure
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FileOpenCallback");

    MS_STATUS ms_status = MS_STATUS_OK;
    DISKSRC_FILTER  *p_disksrc = (DISKSRC_FILTER *) (p_response->p_user_data);
    
    if (p_response->response.response_open.open_stat ==
	E_FSSERVER_STATUS_SUCCESS)
    {       
        p_disksrc->m_alignment_boundary =
	    p_response->response.response_open.disk_required_alignment;

        /* Assume alignment boundary to be equal to read_quantum_size */
        p_disksrc->m_read_quantum_size =
	    MSUTILS::Lcm(p_response->response.response_open.
			disk_required_alignment,
			p_response->response.response_open.disk_sector_size);
      
#if READ_QUANTUM_SIZE_LCM  
	/* make quantum size to be lcm(required alignment, packet size) */
        p_disksrc->m_read_quantum_size =
	    MSUTILS::Lcm(p_disksrc->m_read_quantum_size,
			MSUTILS::XI64Low(&p_disksrc->m_packet_size64));
#endif

#if SEEK_QUANTUM_SIZE
	/* store quantum size in 64 to make calculation easier */
	XI64SetLong(&p_disksrc->m_seek_size64, 0, p_disksrc->m_read_quantum_size);
#else
	/* store quantum size in 64 to make calculation easier */
	XI64SetLong(&p_disksrc->m_seek_size64,
		    0,
		    p_response->response.response_open.disk_sector_size);
#endif


	
	XDEBUG_TRACE1_3("alignment_boundary = %d, sector_size = %d,"
			" read_quantum_size = %d",
			p_disksrc->m_alignment_boundary,
			p_response->response.response_open.disk_sector_size,
			p_disksrc->m_read_quantum_size);
	
    }		         
    else
    {
	if (FS_NETWORK_CODE(p_response->response.response_open.open_stat))
	{
	    ms_status = FsNetworkStatusToMsStatus(p_response->response.response_open.open_stat);
	}
	else
	{
        ms_status = MS_STATUS_FILE_ERROR;
    }
    }
    
    p_disksrc->m_p_item->JobDone(MS_JOB_ID_OPEN_STREAM_FILE, ms_status);
    
    return;
}

/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::FileCloseCallback( _in_ FSSERVER_CLIENT_RESPONSE *p_response)
/*!<
  \Description: Called by the FS-Server on close completion
  \Parameters: 
  \- p_response: Pointer to the response structure
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FileCloseCallback");
    DISKSRC_FILTER  *p_disksrc = (DISKSRC_FILTER *) (p_response->p_user_data);
    
    MS_ASSERT(p_response->response.response_close.close_stat ==
		  E_FSSERVER_STATUS_SUCCESS);
    if(p_response->response.response_close.close_stat !=
       E_FSSERVER_STATUS_SUCCESS)
    {
	MS_ASSERT_ZERO("Failed to close stream file");
    }
    p_disksrc->m_p_item->JobUndone(MS_JOB_ID_OPEN_STREAM_FILE);

    return;
}


/*---------------------------------------------------------------------------*/
void DISKSRC_FILTER::HandleGetPacketSizeJob(
    uint32_t        job_id, 
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_DISKSRC_GET_PACKET_SIZE job
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_DISKSRC_GET_PACKET_SIZE
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleGetPacketSizeJob");

    unsigned int   packet_size;
    ITEM_VARIABLE  item_variable;
    DISKSRC_FILTER *p_disksrc = (DISKSRC_FILTER*)p_user_data;

    /* determine whether this is a data file */
    memset (&item_variable, 0, sizeof(item_variable));
    p_disksrc->m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IS_DATA_FILE,
	&item_variable);
    
    MS_ASSERT(job_id == MS_JOB_ID_DISKSRC_GET_PACKET_SIZE);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
            /* set packet size */    	    	    
	    if(item_variable.u.is_data_file.result == XFALSE)
	    {
		packet_size = p_disksrc->m_p_item->GetPacketSize();
	    }
	    else
	    {
		/* HACK: this case will happen only on a disk_copy chain.		   
		   YB TODO: proper handling should be done? */
		packet_size = 1;
	    }
            XI64SetLong(&p_disksrc->m_packet_size64, 0, (XULONG) packet_size);
                       
            p_disksrc->m_state = E_DISK_SRC_STATE_IDLE;
	    
	    p_disksrc->m_p_item->JobDone(
		MS_JOB_ID_DISKSRC_GET_PACKET_SIZE, 
		MS_STATUS_OK);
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
MS_STATUS DISKSRC_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* load MaxBadSectorRecoveryTimes */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	"MaxBadSectorRecoveryTimes",
	&MaxBadSectorRecoveryTimes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("MaxBadSectorRecoveryTimes=%lu.", 
		    MaxBadSectorRecoveryTimes);

XDEBUG_EXIT_POINT:
    return ms_status;
}

MS_STATUS DISKSRC_FILTER::FsNetworkStatusToMsStatus(FSSERVER_STATUS fs_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsNetworkStatusToMsStatus");

   switch(fs_status)
    {
	case E_FSSERVER_STATUS_SERVER_BUSY:
	    return MS_STATUS_NETWORK_IP_ERR_MAX_SESSION_REACHED;
	case E_FSSERVER_STATUS_SERVER_NOT_AVAILABLE:
	    return MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
	case E_FSSERVER_STATUS_SERVER_ACCESS_DENIED:
	    return MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
	case E_FSSERVER_STATUS_IP_REQUEST_TIMEOUT:
	    return MS_STATUS_NETWORK_TIMED_OUT;
	case E_FSSERVER_STATUS_IP_CONNECTION_FAILED:
		return MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR;
	case E_FSSERVER_STATUS_IP_LOST_CONNECTION:
	    return MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN;
	default:
	    MS_ASSERT_ZERO("unexpected reasons");
	    return MS_STATUS_ERROR;
    }
}

/* 
This function assumes that at least one of the statuses in the response is a network error
(i.e. qualifies IS_CONSIDERED_NETWORK_ERROR)
*/
MS_STATUS DISKSRC_FILTER::GetNetErrorMsStatusFromReadResponse(const FSSERVER_RESPONSE_EXTENDED_READ *p_response)
{
        
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetNetErrorMsStatusFromReadResponse");
    
    FSSERVER_STATUS error_to_convert;
    
    error_to_convert = p_response->read_stat;
    
    if (FS_SUCCESS_CODE(error_to_convert))
    {
        error_to_convert = p_response->read_aux_stat;
    }
    if (FS_SUCCESS_CODE(error_to_convert))
    {
        error_to_convert = p_response->seek_stat;
    }
    
    MS_ASSERT(FS_NETWORK_CODE(error_to_convert));

    XDEBUG_ERR1_1("fsserver_stat=%d", error_to_convert);

    return FsNetworkStatusToMsStatus(error_to_convert);
 
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *DISKSRC_FILTER::DiskSrcFsmEventToString(_in_ FSM_EVENT disk_src_fsm_event)
/*!<
  \Description: returns a string representation of a FSM_EVENT
  \Parameters:
  \- disk_src_fsm_event: a FSM_EVENT
  \Returns: a string matching the disk_src_fsm_event
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DiskSrcFsmEventToString");

    switch(disk_src_fsm_event)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
        case E_FSM_EVENT_READ:
            return "E_FSM_EVENT_READ";
        case E_FSM_EVENT_READ_DONE:
            return "E_FSM_EVENT_READ_DONE";
        case E_FSM_EVENT_LAST:
            return "E_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *DISKSRC_FILTER::DiskSrcFsmStateToString(_in_ DISK_SRC_STATE disk_src_fsm_state)
/*!<
  \Description: returns a string representation of a DISK_SRC_STATE
  \Parameters:
  \- disk_src_fsm_state : a DISK_SRC_STATE
  \Returns: a string matching the disk_src_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DiskSrcFsmStateToString");

    switch(disk_src_fsm_state)
    {
	case E_DISK_SRC_STATE_INVALID:
	    return "E_DISK_SRC_STATE_INVALID";
        case E_DISK_SRC_STATE_IDLE:
            return "E_DISK_SRC_STATE_IDLE";
        case E_DISK_SRC_STATE_WAITING_READ_DONE:
            return "E_DISK_SRC_STATE_WAITING_READ_DONE";
        case E_DISK_SRC_STATE_LAST:
            return "E_DISK_SRC_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid DISK_SRC_STATE to print");
    return "Illegal DISK_SRC_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

