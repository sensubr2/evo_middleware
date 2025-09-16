/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This filter implements Src_Push and Dest_Push
interfaces. It functions as a 1 to n filter and is connected to several dests.



===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7   */

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>

extern "C" {
/* external include files */
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_port.h" /* for gettimeinmilli() */
#include "config_mgr.h"
#include "graphs.h"
} // extern "C"

#include "ms_utils.hpp"
#include "ms_common.hpp"
#include "item.hpp"
using namespace MSCPP;
#include "hub.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
\Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_HUB_FILE_ID, "HUB");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XULONG HUB_FILTER::MaxRecommendedBytesForLiveToNet = 0U;

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MSCPP::HUB_FILTER::BUFFER_INFO::BUFFER_INFO()
{
    m_first_packet_number = ms_zero64;
}

/*===========================================================================*/
MSCPP::HUB_FILTER::BUFFER_INFO::~BUFFER_INFO()
{

}

/*===========================================================================*/
void MSCPP::HUB_FILTER::BUFFER_INFO::Print()
{
 /*    XDEBUG_DEFINE_FUNC_INFO("Print"); */
    /* @todo should every budy use this print which shell print the m_buffer info & first_packet_number ?*/
}

/*===========================================================================*/
MS_STATUS MSCPP::HUB_FILTER::BUFFER_INFO::SetBufferInfo(_in_ XULONG buffer_capacity,
							_in_ char * buffer_address)
{
    XDEBUG_DEFINE_FUNC_INFO("SetBufferInfo");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_2("set buffer capacity to %d and buffer_address to %p",
		    buffer_capacity,
		    buffer_address);

    m_first_packet_number = ms_zero64;

    m_buffer.SetBuffer(buffer_address,
		       buffer_capacity);

    return ms_status;
}

/*===========================================================================*/
XULONG MSCPP::HUB_FILTER::BUFFER_INFO::GetBufferCapacity()
{
    XDEBUG_DEFINE_FUNC_INFO("GetBufferCapacity");

    XDEBUG_TRACE1_1("get buffer capacity of %d ",
		    m_buffer.GetCapacity());
    return m_buffer.GetCapacity();
}

/*===========================================================================*/
XULONG MSCPP::HUB_FILTER::BUFFER_INFO::GetBufferSize()
{
    XDEBUG_DEFINE_FUNC_INFO("GetBufferSize");

    XDEBUG_TRACE1_1("get buffer size of %d ",
		    m_buffer.GetSize());
    return m_buffer.GetSize();
}

/*===========================================================================*/
XULONG MSCPP::HUB_FILTER::BUFFER_INFO::GetNextAlignOffset(XULONG alignment_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextAlignOffset");
    XULONG new_offset, absolut_offset;
    char * data_address;

    new_offset = GetBufferSize();
    data_address = m_buffer.GetDataStartAddress() + m_buffer.GetSize();

    absolut_offset = data_address - m_buffer.GetStartAddress();
    XDEBUG_TRACE1_4("first offset <%d>, absolut_offset = %d, which is data_address %p checking align to alignment_bytes requested by dest <%d>",
		    new_offset,
		    absolut_offset,
		    data_address,
		    alignment_bytes);

    /* now verify this begening offset is align to what this dest requested */
    if ((absolut_offset % alignment_bytes) != 0 )
    {
	XDEBUG_TRACE1_3("absolut_offset <%d> which is data_address %p isn't align to alignment_bytes requested by dest <%d>",
			absolut_offset,
			data_address,
			alignment_bytes);

	absolut_offset += alignment_bytes - (absolut_offset % alignment_bytes);
	data_address = m_buffer.GetStartAddress() + absolut_offset;

	XDEBUG_TRACE1_2("round it up to alignment_bytes, now absolut_offset is %d, and data_address = %p",
			absolut_offset,
			data_address);

	/* now need to re caclculate the offset */
	/* @todo, need to verify the round up didn't got us to invalid place */
	new_offset = data_address - m_buffer.GetDataStartAddress();
	XDEBUG_TRACE1_1("new offset = %d", new_offset);
    }
    return new_offset;
}


/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::HUB_FILTER::BUFFER_INFO::AddHeader(_in_ const DEST_CONTENT_HEADER 	*p_header)
{
   XDEBUG_DEFINE_FUNC_INFO("AddHeader");
   /* update m_buffer_info accoring to the given header */
   MS_STATUS ms_status = MS_STATUS_OK;
   XDEBUG_TRACE1_2("-MS_HUB- this= %p, got RN with header %s",
		   this,
		   MSUTILS::HeaderPointersToString(p_header));

   XDEBUG_TRACE1_1("adding to buffer mgr %d bytes", p_header->packet_bytes_data);
   m_buffer.Print();

   ms_status = m_buffer.AdvanceWritePointers(p_header->packet_bytes_data);
   MS_XERR_AB(ms_status == MS_STATUS_OK);

   m_buffer.Print();

   if (XI64Equal(&m_first_packet_number, &ms_zero64) )
   {
       XDEBUG_TRACE1_0("setting first_packet_number for the first time");
       m_first_packet_number = p_header->first_packet_number;
   }
XDEBUG_EXIT_POINT:
   return ms_status;
}

/*===========================================================================*/
MS_STATUS MSCPP::HUB_FILTER::BUFFER_INFO::Trim(_in_ XULONG bytes_read)
{
    XDEBUG_DEFINE_FUNC_INFO("Trim");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("trim buffer by %d bytes", bytes_read);
    m_buffer.Print();

    ms_status = m_buffer.AdvanceReadPointers(bytes_read);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    m_buffer.Print();
    /* advance m_first_packet_number according to the bytes_read */
    CalcFirstPacketNumberByOffset(bytes_read, &m_first_packet_number);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS MSCPP::HUB_FILTER::BUFFER_INFO::CalcFirstPacketNumberByOffset(_in_ XULONG offset, _out_ XI64 *p_first_packet_number)
{
    XDEBUG_DEFINE_FUNC_INFO("CalcFirstPacketNumberByOffset");
    MS_STATUS 		ms_status = MS_STATUS_OK;
    MS_PACKET_NUMBER 	offset_in_packets_64;
    XULONG 		offset_in_packets;

    /* @todo can I assume it always packet align?
       if not should I round up (instead of round down I have now?)
       - I think it will be better for syncing with mdi to round up - Talk with Shali.*/
	if (offset % MPEG_PACKET_SIZE != 0)
	{
		XDEBUG_WARN1_2("the given offset (%d) isn't aligned to MPEG_PACKET_SIZE (%d)",
			offset, MPEG_PACKET_SIZE);
	}
    offset_in_packets = offset / MPEG_PACKET_SIZE;
    XDEBUG_TRACE1_2("get header with offset of %d bytes (or %d packets), from base buffer",
		    offset,
		    offset_in_packets);
    XI64SetLong(&offset_in_packets_64,
		0,
		offset_in_packets);
    XDEBUG_TRACE2_2("offset_in_packets_64 = (%ld, %lu) ",
		    MSUTILS::XI64Hi(&offset_in_packets_64),
		    MSUTILS::XI64Low(&offset_in_packets_64));

    XDEBUG_TRACE2_2("m_first_packet_number = (%ld, %lu) ",
		    MSUTILS::XI64Hi(&m_first_packet_number),
		    MSUTILS::XI64Low(&m_first_packet_number));


    XI64Add(p_first_packet_number,
            &m_first_packet_number,
	    &offset_in_packets_64);

    XDEBUG_TRACE1_2("setting 1st packet  = (%ld, %lu) ",
		    MSUTILS::XI64Hi(p_first_packet_number),
		    MSUTILS::XI64Low(p_first_packet_number));

    return ms_status;
}

/*===========================================================================*/
MS_STATUS MSCPP::HUB_FILTER::BUFFER_INFO::GenerateHeaderByOffset(_in_ XULONG offset, _out_ DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("GenerateHeaderByOffset");
    MS_STATUS 		ms_status = MS_STATUS_OK;

    memset(p_header, 0, sizeof(DEST_CONTENT_HEADER));
    /* are there any other flags I need to save and pass to dest? (eof, don't write last lcm) ??????? */

    XDEBUG_TRACE1_2("get read pointers from offset = %d, max header size = %d",
		    offset,
		    m_buffer.GetSize());

    if (m_buffer.GetSize() >= offset)
    {
	ms_status = m_buffer.GetReadPointers(m_buffer.GetSize() - offset,
					     offset,
					     &p_header->p_src,
					     &p_header->num_bytes,
					     &p_header->p_src_aux,
					     &p_header->num_bytes_aux);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	/* sum the data length */
	p_header->packet_bytes_data = p_header->num_bytes + p_header->num_bytes_aux;

	/* calculate the first_packet_number match to the given offset */
	CalcFirstPacketNumberByOffset(offset, &(p_header->first_packet_number));
    }
    else
    {
	XDEBUG_TRACE1_0("can't generate header as offset is bigger then buffer size");
    }

    XDEBUG_TRACE1_2("generated header from buffer. offset = %d, header = %s",
		    offset,
		    MSUTILS::HeaderPointersToString(p_header));

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
MS_STATUS MSCPP::HUB_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HUB_Init");
    MS_STATUS 	ms_status;
    XDEBUG_TRACE2_0("");

    /* register job handlers */
    /* this filter is shared between item, so in case of adding job needs to
       add mechanisem for reffernce count on jobs */

    /* these jobs should run per dest and not once, there for there is no need for reffernce counting */
    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_ENABLE_PUMPING,
	E_MS_FILTER_TYPE_HUB,
	HandleEnablePumpingJob);

    ITEM::RegisterFilterJobHandler(
	MS_JOB_ID_PUMPING_WITHOUT_CONDITION,
	E_MS_FILTER_TYPE_HUB,
	HandlePumpingWithoutConditionJob);

    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void MSCPP::HUB_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HUB_Term");
    XDEBUG_TRACE1_0("HUB terminates ");
}

/*===========================================================================*/
MS_STATUS MSCPP::HUB_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
void HUB_FILTER::SetItemRunningJobs(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SetItemRunningJobs");

    XDEBUG_TRACE1_1("Item with xcon=%d, is now about to start doing/undoing jobs",
		    p_item->GetXconnection());

    m_p_item_running_jobs = p_item;
}

/*===========================================================================*/
MSCPP::HUB_FILTER::HUB_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("HUB_Construct");

    XDEBUG_TRACE1_1("-MS_HUB- this= %p", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_HUB;

    /* set initial state in state machine */
    m_hub_state = E_HUB_STATE_IDLE;

    /* init dest info array */
    for (int i=0; i<MAX_DEST_NUMBER; i++)
    {
	ClearDestInfo(i);
    }
    m_dest_counter = 0;
    m_did_move_from_multiple_to_single = XFALSE;
    m_did_move_from_single_to_multiple = XFALSE;
    m_p_attached_src = (MSCPP::MS_SRC_PUSH*)XNULL;
    m_p_item_running_jobs = NULL;
}

/*===========================================================================*/
MSCPP::HUB_FILTER::~HUB_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("HUB_Destruct");
    XDEBUG_TRACE1_1("-MS_HUB- this= %p", this);
}



/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::AttachFilter(_in_ ITEM        		*p_item,
				     _in_ ATTACH_FILTER_TYPE  	 type,
				     _in_ void                	*p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MSCPP::MS_FILTER 	*p_other_filter;
    MSCPP::MS_DEST_PUSH *p_other_dest_push;
    MSCPP::MS_SRC_PUSH 	*p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MSCPP::MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_SOURCE_PUSH,
		    (MSCPP::MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MSCPP::MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item,
					    this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MSCPP::MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
					 E_ATTACH_DEST_PUSH,
					 (MSCPP::MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MSCPP::MS_SRC_PUSH*)p_other;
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
void MSCPP::HUB_FILTER::DetachFilter(_in_ ITEM                *p_item,
				     _in_ ATTACH_FILTER_TYPE  type)
{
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
MSCPP::MS_FILTER *MSCPP::HUB_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::HUB_FILTER::GetDest   (ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetDest");
    MS_STATUS 		ms_status = MS_STATUS_OK;
    int 		index;
    MSCPP::MS_FILTER * 	p_filter  = NULL;

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);
    ms_status = FindDestInArray(p_item,&index);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    p_filter =  m_dest_info_array[index].p_dest->DestPushCast2Filter();

XDEBUG_EXIT_POINT:

    return p_filter;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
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

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::GetPosition(_in_ GET_POSITION_METHOD      	 method,
				    _in_ FILTER_GET_POSITION_CALLBACK   callback,
				    _in_ void                          *p_user_data)
{
 /*    XDEBUG_DEFINE_FUNC_INFO("GetPosition"); */

    return;
}


/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::AttachDest(_in_ ITEM         		*p_item,
				   _in_ MSCPP::MS_DEST_PUSH 	*p_attached_dest)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \- p_attached_dest :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");
    MS_STATUS ms_status;
    XDEBUG_TRACE1_3("IN this = %p, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    ms_status = AddDestToArray(p_item, p_attached_dest);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::DetachDest(_in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE1_1("IN , p_item = 0x%x\n",
		    p_item);

    RemoveDestFromArray(p_item);

    return;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::HUB_FILTER::SrcPushCast2Filter()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return this;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_SRC_PUSH *MSCPP::HUB_FILTER::SrcPushCast2SrcPush()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return (MSCPP::MS_SRC_PUSH *)this;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::Command(_in_ MSCPP::MS_DEST_PUSH   	*p_caller,
				_in_ const SRC_CMD  		*p_command)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    HUB_EVENT 			event;
    HUB_EVENT_DEST_COMMAND 	dest_command_event;

    XDEBUG_TRACE3_3("IN this = %p, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:

	    event.tag = E_HUB_EVENT_TAG_DEST_COMMAND;
	    dest_command_event.p_caller = p_caller;
	    dest_command_event.p_command = p_command;

	    event.u.p_dest_command =  &dest_command_event;

	    /* send event to fsm */
	    HubFsm(&event);
	    break;

	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_FRAME_DECODED:
	    /* pass commands on to source when needed */
	    m_p_attached_src->Command(this, p_command);
	    break;

	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
	    break;
        default:
            if (NULL != m_p_attached_src)
            {
                XDEBUG_TRACE1_1("passing command (%d) to src" , p_command->tag);
                m_p_attached_src->Command(this, p_command);
            }
            break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::QueryProp(_in_ MSCPP::MS_DEST_PUSH    	*p_caller,
				  _in_ SRC_PUSH_QUERY  		*p_query)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");
    int 	index;
    MS_STATUS 	ms_status;

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	    /* passing on to source */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
	    ms_status = FindDestInArray(p_caller, &index);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	    p_query->data.read_requirements.alignment = m_dest_info_array[index].alignment_bytes;
	    p_query->data.read_requirements.quantum = m_dest_info_array[index].quantum_size_bytes;
	    break;
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	    ms_status = FindDestInArray(p_caller, &index);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	    /* the currect offset for this dest was already calculated when READ_REQUIREMENTS_INFO cmd arrived */
	    m_buffer_info.CalcFirstPacketNumberByOffset(m_dest_info_array[index].offset, &p_query->data.read_needed_data.next_packet_number64);
	    if (XI64Equal(&p_query->data.read_needed_data.next_packet_number64,&ms_zero64))
	    {
		/* remux is starting to count from 1 and not zero, but we will find it out only in the first RN */
		XI64Add(&p_query->data.read_needed_data.next_packet_number64,
			&p_query->data.read_needed_data.next_packet_number64,
			&ms_one64);
	    }
	    break;
	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
/*
 * Invalid query
 */
	    MS_ASSERT_ZERO("Invalid query in HUB");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::SetThreshold(_in_ MSCPP::MS_DEST_PUSH 	*p_caller,
			      _in_ XULONG       	 num_bytes)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_num_packets :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
/* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::DataWasRead(
    _in_ MSCPP::MS_DEST_PUSH                    *p_caller,
    _in_ MS_STATUS                          	 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    HUB_EVENT 			event;
    HUB_EVENT_DATA_WAS_READ 	data_was_read_event;

    XDEBUG_TRACE3_0("");

    event.tag = E_HUB_EVENT_TAG_DATA_WAS_READ;

    data_was_read_event.p_info = p_info;
    data_was_read_event.ms_status = ms_status;
    data_was_read_event.p_caller = p_caller;

    event.u.p_data_was_read = &data_was_read_event;

    /* send event to fsm */
    HubFsm(&event);
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::EmptyBuffersDone(
    _in_ MSCPP::MS_DEST_PUSH 	*p_caller,
    _in_ MS_STATUS      	 ms_status)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushEmptyBuffersDone");
    XDEBUG_TRACE3_0("");

/* send event up stream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::AttachSource(_in_ ITEM           *p_item,
				     _in_ MSCPP::MS_SRC_PUSH    *p_attached_src)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \- p_attached_src
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE1_3("IN this = %p, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::DetachSource(_in_ ITEM            *p_item)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    m_p_attached_src = (MSCPP::MS_SRC_PUSH*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::HUB_FILTER::DestPushCast2Filter()
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return this;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::Command(_in_  MSCPP::MS_SRC_PUSH      *p_caller,
				_in_  const DEST_CMD   *p_command)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");
    int i;

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    /* TBD: do we want to pass the command on? */
    /*
      first pass the command ownwards
       better to do this before handling the command so that
       we will not get events related to the status before the command
       after we chagned our status
    */
/*     MS_ASSERT_ZERO("NOT implement - should we send to all dest?"); */
    /* @todo incase we wish to implement this,
       need to send the command to all attached dest */
    /*  m_p_attached_dest->Command(this, p_command); */

    switch (p_command->tag)
    {
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	    XDEBUG_TRACE1_1("-MS_HUB- this= %p, setting new buffer info",
			    this);
	    m_buffer_info.SetBufferInfo(p_command->data.update_buffer_info_data.size,
					p_command->data.update_buffer_info_data.p_buffer);

	    /* @todo, check all dest are in invlid state and not getting data at this moment */

	    /* No need to pass the command to other filter (until we will have two hubs)*/
	    break;
	case E_DEST_CMD_ERROR_NOTIFICATION:
	    /* pass the cmd to all dest */
	    for (i=0; i < MAX_DEST_NUMBER; i++)
	    {
		if (m_dest_info_array[i].p_dest != NULL )
		{
		    m_dest_info_array[i].p_dest->Command(this, p_command);
		}
	    }
	    break;
	case E_DEST_CMD_SET_SPEED_TAG:
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_STREAMING_MODE:
	    MS_ASSERT_ZERO("Not supported");
	    break;

	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::QueryProp(_in_ MSCPP::MS_SRC_PUSH    *p_caller,
				  _in_ DEST_QUERY     *p_query)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

/* pass on to destination */
    MS_ASSERT_ZERO("NOT implement - should we send to all dest?");
    /* @todo incase we wish to implement this,
       need to query prop all attached dest calculate min/max and reply to source*/

/*    m_p_attached_dest->QueryProp(this, p_query); */
    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::ReadNeeded(
    _in_ MSCPP::MS_SRC_PUSH                     *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    HUB_EVENT event;

    /* setup event */
    event.tag = E_HUB_EVENT_TAG_READ_NEEDED;
    event.u.p_read_needed = p_info;
    /* send event to fsm */
    HubFsm(&event);
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::CancelReadNeeded(_in_ MSCPP::MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    HUB_EVENT event;

    /* setup event */
    event.tag = E_HUB_EVENT_TAG_CANCEL_READ_NEEDED;
    /* send event to fsm */
    HubFsm(&event);
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::EmptyBuffers(_in_ MSCPP::MS_SRC_PUSH   *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* is there a meaning to empty buffer in record? */
    MS_ASSERT_ZERO("NOT implement - should we send to all dest?");
    /* @todo incase we wish to implement this,
       need to call empty buffers to all attached dest */

    /* pass the command on */
/*      m_p_attached_dest->EmptyBuffers(this); */
    return;
}

/*-------------------*/
/* Private Functions */
/*-------------------*/

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::HubFsmSetState(_in_ HUB_STATE  new_state)
/*!<
  \Description: Change the Hub fsm state
  \Parameters:
  \- new_state : state to change to
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HubFsmSetState");

    /* check if state has indeed changed */
    if (new_state != m_hub_state)
    {
	XDEBUG_TRACE1_3("this= %p, from %s, to %s",
			this,
			HubStateToString(m_hub_state),
			HubStateToString(new_state));

	m_hub_state = new_state;
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::HubFsm(_in_ HUB_EVENT 	*p_event)
/*!<
  \Description: Finite State Machine of the Hub filter
  \Parameters:
  \- p_event: event that occurred
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HubFsm");

    /* sanity check */
    MS_ASSERT((m_hub_state > E_HUB_STATE_INVALID) &&
	      (m_hub_state < E_HUB_STATE_LAST));
    MS_ASSERT((p_event->tag > E_HUB_EVENT_TAG_INVALID) &&
	      (p_event->tag < E_HUB_EVENT_TAG_LAST));

    XDEBUG_TRACE1_3("this=%p received event %s at state %s.",
		    this,
            HubEventToString(p_event->tag),
		    HubStateToString(m_hub_state));

    /* dispatch to the correct handler */
    switch (p_event->tag)
    {
	case E_HUB_EVENT_TAG_DATA_WAS_READ:
	    HandleDataWasReadEvent(p_event->u.p_data_was_read);
	    break;
	case E_HUB_EVENT_TAG_READ_NEEDED:
	    HandleReadNeededEvent(p_event->u.p_read_needed);
	    break;
	case E_HUB_EVENT_TAG_CANCEL_READ_NEEDED:
	    HandleCancelReadNeededEvent();
	    break;
	case E_HUB_EVENT_TAG_DEST_COMMAND:
	    HandleDestCommandEvent(p_event->u.p_dest_command);
	    break;
	case E_HUB_EVENT_TAG_INVALID:
	case E_HUB_EVENT_TAG_LAST:
	    MS_ASSERT_ZERO("Invalid event");
	    break;
    }
    return;
}

XCONNECTION MSCPP::HUB_FILTER::GetDestXconnection(_in_ int index)
{
    if (m_dest_info_array[index].p_item != NULL)
    {
	return m_dest_info_array[index].p_item->GetXconnection();
    }
    return XCONNECTION_INVALID;
}

/*---------------------------------------------------------------------------*/
XBOOL MSCPP::HUB_FILTER::CheckStreamThresholdCrossedPerDest (_in_ int index)
{
    XDEBUG_DEFINE_FUNC_INFO("CheckStreamThresholdCrossedPerDest");
    DEST_CONTENT_HEADER header;
    XULONG buffer_size_percentage = 0;
    XULONG buffer_size ;
    XULONG buffer_capacity;
    XBOOL  did_threshold_crossed = XFALSE;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE2_4("this=%p, dest=(%d, 0x%x) current state = %s",this, index, GetDestXconnection(index), DestStateToString(m_dest_info_array[index].state));

    /*If only one network client or recording is running without sharing, threshold crossed logic is not required. */
    MS_ASSERT(m_dest_counter > 1);

    /*Dont raise threshold crossed MSSI error if already raised.
     *Checking E_DEST_STATE_WAITING_RN state should be enough but DWR is issued always on each RN so need to cover E_DEST_STATE_WAITING_DWR*/
    switch(m_dest_info_array[index].state)
    {
	case E_DEST_STATE_WAITING_RN:
	case E_DEST_STATE_WAITING_DWR:
	case E_DEST_STATE_ERROR:
	    /*get pending bytes per dest by using offset*/
	    ms_status = m_buffer_info.GenerateHeaderByOffset(m_dest_info_array[index].offset, &header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    buffer_size = header.num_bytes + header.num_bytes_aux;
	    buffer_capacity = m_buffer_info.GetBufferCapacity();
	    buffer_size_percentage = (buffer_size*100)/buffer_capacity;

	    /* print to log, when getting close to threshold */
	    if (buffer_size_percentage > (m_dest_info_array[index].buffer_threshold_crossed_percentage - 10))
	    {
		XDEBUG_TRACE1_6("this=%p, dest=(%d, 0x%x) getting close to threshold: buffer_size_percentage=%lu configured_threshold =%lu buffer_size_bytes =%lu",
				this, index, GetDestXconnection(index),
				buffer_size_percentage,m_dest_info_array[index].buffer_threshold_crossed_percentage,buffer_size);
	    }

	    if ((buffer_size_percentage > m_dest_info_array[index].buffer_threshold_crossed_percentage)||(IsEnoughTimePassedToRaiseThresholdCrossed(index)))
	    {
		did_threshold_crossed = XTRUE;
	    }
	    break;
	case E_DEST_STATE_THRESHOLD_CROSSED_IDLE:
	case E_DEST_STATE_THRESHOLD_CROSSED_CANCELING:
	    XDEBUG_TRACE1_3("this=%p, threshold crossed error already reported for dest=(%d, 0x%x)", this, index, GetDestXconnection(index));
	    break;
	case E_DEST_STATE_INVALID:
	case E_DEST_STATE_IDLE:
	case E_DEST_STATE_CANCELING:
	    /*ignore Idle and Invalid case as enable_pumping may take time for new dest but RN can recieved due to other running clients*/
/* Need not to check threashold crossed for error or canceling state as destination going to be closed*/
	    XDEBUG_TRACE1_4("this=%p, dest=(%d, 0x%x) is in state=%s ignoring", this, index, GetDestXconnection(index),
			    DestStateToString(m_dest_info_array[index].state));
	    break;
	case E_DEST_STATE_LAST:
	    XDEBUG_TRACE1_4("this=%p, dest=(%d, 0x%x) is in unexpected state=%s ", this, index, GetDestXconnection(index),
			    DestStateToString(m_dest_info_array[index].state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");
	    break;
    }
XDEBUG_EXIT_POINT:
    return did_threshold_crossed;
}

XBOOL MSCPP::HUB_FILTER::HandleThresholdCrossedErrorPerDest(_in_ int index )
{
    XDEBUG_DEFINE_FUNC_INFO("HandleThresholdCrossedErrorPerDest");

    XBOOL  did_canceled_issued = XFALSE;
    if(E_DEST_STATE_WAITING_RN == m_dest_info_array[index].state)
    {
	DestSetState(index, E_DEST_STATE_THRESHOLD_CROSSED_IDLE);
	m_dest_info_array[index].offset = 0; /* destination ignored until stopped and run */
	XDEBUG_TRACE1_1("-MS_HUB- this= %p client threshold is crossed, raise destError",this);
	DestRaiseError(index,MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED);
    }
    else if (E_DEST_STATE_WAITING_DWR == m_dest_info_array[index].state)
    {
	DestSetState(index, E_DEST_STATE_THRESHOLD_CROSSED_CANCELING);
	XDEBUG_TRACE1_1("-MS_HUB- this= %p client threshold is crossed, trigger cancelRN",this);
	m_dest_info_array[index].p_dest->CancelReadNeeded(this);
	did_canceled_issued = XTRUE;
    }
    else
    {
	/* The dest is in error state. There's no need to reissue an error to the upper layers. */
	XDEBUG_TRACE1_1("-MS_HUB- this= %p client threshold is crossed "
			"while in error state, clearing the buffer",this);
	m_dest_info_array[index].offset = 0;
	m_dest_info_array[index].bytes_waiting_dwr = 0;
    }
    return did_canceled_issued;
}

void MSCPP::HUB_FILTER::HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Handle a ReadNeeded event
  \Parameters:
  \- p_info : pointer to the information describing the ReadNeeded.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");
    DEST_PUSH_READ_NEEDED_INFO 	read_needed_info;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    bool 			can_issue_per_dest = XFALSE;
    int 			i;
    XBOOL did_canceled_issued = XFALSE;
    XBOOL should_issue_DWR = XTRUE;

    switch (m_hub_state)
    {
	case E_HUB_STATE_SINGLE_DEST_WAITING_RN:
	    /* Add given header to buffer info */
	    m_buffer_info.AddHeader(&(p_info->header));
	    /* loop over all dests and check if can issue RN per each of them */
	    for (i=0; i < MAX_DEST_NUMBER; i++)
	    {
		if (m_dest_info_array[i].p_dest != NULL)
		{
		    if (m_did_move_from_multiple_to_single == XTRUE)
		    {
			XDEBUG_TRACE1_3("this=%p, RN received due to moving from multiple dests to single dest(%d, 0x%x)",this, i, GetDestXconnection(i));
			/*Find valid client and then set m_did_move_from_multiple_to_single to False*/
			if(!(m_dest_info_array[i].state == E_DEST_STATE_INVALID))
			{
			    m_did_move_from_multiple_to_single = XFALSE;
			    /*issueDWR to release pending data due to follwoing reasons.
			     * DWR is recieved to hub but same was not passed to remux.	or
			     * data till max offest of record destination or
			     * dwr recieved with error
			     */
			    if ((m_dest_info_array[i].state == E_DEST_STATE_WAITING_RN)||
					(m_dest_info_array[i].state == E_DEST_STATE_ERROR))
			    {
//				IssueDWR(MS_STATUS_OK);
			    }
			    else if (m_dest_info_array[i].state == E_DEST_STATE_WAITING_DWR)
			    {
				/*set hub state to waiting_DWR, in order to issueDWR to source when getting actual DWR from dest*/
				HubFsmSetState(E_HUB_STATE_SINGLE_DEST_WAITING_DWR);
				should_issue_DWR = XFALSE;
			    }
			    else
			    {
				/* just to suppress MISRA.IF.NO_ELSE warning */
			    }
			}
		    }
		    else
		    {
			can_issue_per_dest = ShouldIssueRNPerDest(i,p_info->should_consume_all_data, &read_needed_info);

			if (can_issue_per_dest)
			{
			    HubFsmSetState(E_HUB_STATE_SINGLE_DEST_WAITING_DWR);
			    should_issue_DWR = XFALSE;
			    IssueRNPerDest(i, read_needed_info);
 			}
			else
			{
			    XDEBUG_WARN1_4("this=%p, not IssueRN to single dest=(%d, 0x%x), in state %s.",
		    			this,
						i,
						GetDestXconnection(i),
						DestStateToString(m_dest_info_array[i].state));
			}
		    }
		}
	    }
	    if (should_issue_DWR)
	    {
		IssueDWR(MS_STATUS_OK);
	    }
	    break;
	case E_HUB_STATE_MULTIPLE_DEST_WAITING_RN:
	    /* Add given header to buffer info */
	    m_buffer_info.AddHeader(&(p_info->header));

	    /* loop over all dests and check if can issue RN per each of them */
	    for (i=0; i < MAX_DEST_NUMBER; i++)
	    {
		if (m_dest_info_array[i].p_dest != NULL)
		{
		    if(CheckStreamThresholdCrossedPerDest(i))
		    {


			did_canceled_issued = HandleThresholdCrossedErrorPerDest(i);
			if (did_canceled_issued)
			{
			    should_issue_DWR = XFALSE;
			}
			continue;
		    }
		    can_issue_per_dest = ShouldIssueRNPerDest(i,p_info->should_consume_all_data, &read_needed_info);


		    if (can_issue_per_dest)
		    {
			IssueRNPerDest(i, read_needed_info);
		    }
		}
	    }
	    /*Always issueDWR as a response for RN, except of cancelation due to threshold crossed*/
	    if(should_issue_DWR)
	    {
		IssueDWR(MS_STATUS_OK);
	    }
	    break;
	case E_HUB_STATE_IDLE:
	    /* If the media connection is being stopped, Hub FSM might be moved to the IDLE state
	       just as data arrives in the outputbuffer, and it calls ReadNeeded, so just respond
	       with DWR.
	     */
            XDEBUG_WARN1_2("this=%p, Event ReadNeeded occurred at %s, ok if stopping connection",
                           this,
                           HubStateToString(m_hub_state));
            data_was_read_info.bytes_read = DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header);
            data_was_read_info.processing_done = XFALSE;
            m_p_attached_src->DataWasRead(this, MS_STATUS_OK, &data_was_read_info);
            break;

        case E_HUB_STATE_SINGLE_DEST_WAITING_DWR:
	case E_HUB_STATE_INVALID:
	case E_HUB_STATE_LAST:
	    XDEBUG_ERR1_2("this=%p, Event ReadNeeded occurred at invalid state: %s",
			  this,
			  HubStateToString(m_hub_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::HandleDataWasReadEvent(_in_ HUB_EVENT_DATA_WAS_READ *p_data_was_read)
/*!<
  \Description: Handle a ReadNeeded event
  \Parameters:
  \-p_data_was_read: pointer to data was read information
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");
    int 	index;
    SRC_PUSH_DATA_WAS_READ_INFO  data_was_read_info;
    MS_STATUS 	ms_status;
	int i;
    bool did_dwr_received_for_all_canceling_clients ;
    MS_ASSERT((m_hub_state > E_HUB_STATE_INVALID) &&
	      (m_hub_state < E_HUB_STATE_LAST));


    switch (m_hub_state)
    {
	case E_HUB_STATE_SINGLE_DEST_WAITING_DWR:
	    ms_status = FindDestInArray(p_data_was_read->p_caller, &index);
	    MS_ASSERT(ms_status == MS_STATUS_OK);

		/* if DataRead event comes when already dest is in invalid state ignore FSM state change
		 * drm_push is sending dataread for already cancelled read which may be because
		 * processchunk is still ongoing so two dataread event is coming from drm push
		 */

		if(m_dest_info_array[index].state!=E_DEST_STATE_INVALID)
		{
			HubFsmSetState(E_HUB_STATE_SINGLE_DEST_WAITING_RN);
		}

	    /* In case of error Need to do the following :
	       1. raise error to session.
	       2. return status OK to the caller
	       3. If we're the only client , need to return to the remux. - confirm with Adi
	    */
	    switch(m_dest_info_array[index].state)
	    {
		case E_DEST_STATE_WAITING_DWR:
		    if(p_data_was_read->ms_status != MS_STATUS_OK)
		    {
			/* set state for dest */
			DestSetState(index, E_DEST_STATE_ERROR);
			XDEBUG_WARN1_1("this=%p, destination returned with error, let source handle", this);
            if(m_did_move_from_single_to_multiple == XTRUE)
			{
				/* Raising error from the hub as second destination construction is in progress
				 * (i.e. it is not the only destination)
				 */
				XDEBUG_TRACE1_0("m_did_move_from_single_to_multiple == XTRUE, error will be raised by hub");
				DestRaiseError(index,p_data_was_read->ms_status);

				/* if it has moved from single to multiple but still it is either in idle
				 * or invalid state need to issue DWR to attached source
				 */
				if(!IsAnyDestStateWaitingDWR())
				{
					IssueDWR(p_data_was_read->ms_status);
				}
			}
			else
			{
				/*Since this is the only destination , let source raise the error and enter error case,
				 *as we don't expect to receive any more data.
				*/
				IssueDWR(p_data_was_read->ms_status);
			}
		    }
		    else
		    {
			HandleDWRPerDest(index, p_data_was_read->p_info);
			IssueDWR(p_data_was_read->ms_status);
		    }
		    break;
		case E_DEST_STATE_CANCELING:
			    /* Handle the client */
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) got DWR after cancel, raise job done",
				    this,
				    index,
				    GetDestXconnection(index));
		    /* from now this dest cannot continue to get data */
		    DestSetState(index, E_DEST_STATE_IDLE);
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) disable pumping",
				    this,
				    index,
				    GetDestXconnection(index));

		    /* still need to let source filter know about the DWR*/
		    IssueDWR(MS_STATUS_OK);
			    m_p_item_running_jobs->JobUndone(MS_JOB_ID_ENABLE_PUMPING);
			    break;
		case E_DEST_STATE_THRESHOLD_CROSSED_CANCELING:
		case E_DEST_STATE_THRESHOLD_CROSSED_IDLE:
		case E_DEST_STATE_ERROR:
		case E_DEST_STATE_IDLE:
		case E_DEST_STATE_WAITING_RN:
		case E_DEST_STATE_INVALID:
		case E_DEST_STATE_LAST:
		    XDEBUG_WARN1_3("this=%p, got DWR event from dest %d, while in state %s",
				   this,
				   index,
				   DestStateToString(m_dest_info_array[index].state));
		    MS_ASSERT_ZERO("unexpected event");
		    break;
	    }
	    break;
	case E_HUB_STATE_SINGLE_DEST_WAITING_RN:
	    /* Recieved DWR and passed to source but immdiatliy issued a new RN to dest.
	     *source state set to idle and RN expected to HUB so hub state should remain waiting RN. or
	     *To avoid issueDWR to source when hub state moved from multple to single and destination got DWR.
	     */
	    ms_status = FindDestInArray(p_data_was_read->p_caller, &index);
	    MS_ASSERT(ms_status == MS_STATUS_OK);

	    switch(m_dest_info_array[index].state)
	    {
		case E_DEST_STATE_WAITING_DWR:
		    if(p_data_was_read->ms_status != MS_STATUS_OK)
		    {
			/* set state for dest */
			DestSetState(index, E_DEST_STATE_ERROR);
			/*raising error from the hub. */
			DestRaiseError(index,p_data_was_read->ms_status);
		    }
		    else
		    {
			/*Dont issue DWR to source as source state is in idle or
			 *DWR recieved when hub state is moved from multiple to single.
			 */
			HandleDWRPerDest(index, p_data_was_read->p_info);
		    }
		    break;
		case E_DEST_STATE_THRESHOLD_CROSSED_CANCELING:
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) got DWR after threshold crossed cancel, raise destError",
				    this,
				    index,
				    GetDestXconnection(index));

		    /* from now this dest cannot continue to get data */
		    DestSetState(index, E_DEST_STATE_THRESHOLD_CROSSED_IDLE);
		    m_dest_info_array[index].offset = 0; /* destination ignored until stopped and run */

			/* as read was cancled, bytes_read might be unaligned to packet size and contradict the assumption in
			   CalcFirstPacketNumberByOffset when trimming the buffer.
			   to avoid this and since dest is being canceled, report bytes_read 0 */
			data_was_read_info.processing_done = XTRUE;
			data_was_read_info.bytes_read = 0;

		    /* update dest's bytes_waiting_dwr */
		    AdvanceOffsetPerDest(index, &data_was_read_info);

		    /*send dwr to source to release the pending buffer*/

		    XDEBUG_TRACE1_1("-MS_HUB- this= %p, issueDWR from threshold crossed canceled client",this);
		    IssueDWR(MS_STATUS_OK);

		    if(m_dest_info_array[index].did_pumping_undone == true)
		    {
			/*undo pumping is already called, return job undone and set state to idle */
			DestSetState(index, E_DEST_STATE_IDLE);
			m_dest_info_array[index].did_pumping_undone = false;
			m_p_item_running_jobs->JobUndone(MS_JOB_ID_ENABLE_PUMPING);
		    }
		    else
		    {
			/*raise destination error to stop the item*/
			DestRaiseError(index,MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED);
		    }
		    break;
		case E_DEST_STATE_CANCELING:
		    /* Handle the client */
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) got DWR after cancel, raise job done",
				    this,
				    index,
				    GetDestXconnection(index));
		    /* from now this dest cannot continue to get data */
		    DestSetState(index, E_DEST_STATE_IDLE);
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) disable pumping",
				    this,
				    index,
				    GetDestXconnection(index));

		    m_p_item_running_jobs->JobUndone(MS_JOB_ID_ENABLE_PUMPING);
		    break;
		case E_DEST_STATE_THRESHOLD_CROSSED_IDLE:
		case E_DEST_STATE_WAITING_RN:
		case E_DEST_STATE_ERROR:
		case E_DEST_STATE_IDLE:
		case E_DEST_STATE_INVALID:
		case E_DEST_STATE_LAST:
		    XDEBUG_WARN1_3("this=%p, got DWR event from dest %d, while in state %s",
				   this,
				   index,
				   DestStateToString(m_dest_info_array[index].state));
		    MS_ASSERT_ZERO("unexpected event");
		    break;
	    }
	    break;
	case E_HUB_STATE_MULTIPLE_DEST_WAITING_RN:
	    ms_status = FindDestInArray(p_data_was_read->p_caller, &index);
	    MS_ASSERT(ms_status == MS_STATUS_OK);

	    switch(m_dest_info_array[index].state)
	    {
		case E_DEST_STATE_WAITING_DWR:
		    if(p_data_was_read->ms_status != MS_STATUS_OK)
		    {
			/* set state for dest */
			DestSetState(index, E_DEST_STATE_ERROR);
			/*raising error from the hub. */
			DestRaiseError(index,p_data_was_read->ms_status);
		    }
		    else
		    {
			HandleDWRPerDest(index, p_data_was_read->p_info);
		    }
		    break;
		case E_DEST_STATE_THRESHOLD_CROSSED_CANCELING:
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) got DWR after threshold crossed cancel, raise destError",
				    this,
				    index,
				    GetDestXconnection(index));
		    /* from now this dest cannot continue to get data */
		    DestSetState(index, E_DEST_STATE_THRESHOLD_CROSSED_IDLE);
		    m_dest_info_array[index].offset = 0; /* destination ignored until stopped and run */

			/* as read was cancled, bytes_read might be unaligned to packet size and contradict the assumption in
			   CalcFirstPacketNumberByOffset when trimming the buffer.
			   to avoid this and since dest is being canceled, report bytes_read 0 */
			data_was_read_info.processing_done = XTRUE;
			data_was_read_info.bytes_read = 0;

		    /* update dest's bytes_waiting_dwr */
		    AdvanceOffsetPerDest(index, &data_was_read_info);

		    did_dwr_received_for_all_canceling_clients = true;
		    for (i=0; i < MAX_DEST_NUMBER; i++)
		    {
			if(m_dest_info_array[index].state == E_DEST_STATE_THRESHOLD_CROSSED_CANCELING)
			{
			    did_dwr_received_for_all_canceling_clients = false;
			    break;
			}
		    }
		    /*send dwr to source to release the pending buffer*/
		    if (did_dwr_received_for_all_canceling_clients)
		    {
			XDEBUG_TRACE1_1("-MS_HUB- this= %p, one issueDWR from all threshold crossed canceled clients",this);
			IssueDWR(MS_STATUS_OK);
		    }

		    if(m_dest_info_array[index].did_pumping_undone == true)
		    {
			/*undo pumping is already called, return job undone and set state to idle */
			DestSetState(index, E_DEST_STATE_IDLE);
			m_dest_info_array[index].did_pumping_undone = false;
			m_p_item_running_jobs->JobUndone(MS_JOB_ID_ENABLE_PUMPING);
		    }
		    else
		    {
			/*raise destination error to stop the item*/
			DestRaiseError(index,MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED);
		    }
		    break;
		case E_DEST_STATE_CANCELING:
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) got DWR after cancel, raise job done",
				    this,
				    index,
				    GetDestXconnection(index));
		    /* from now this dest cannot continue to get data */
		    DestSetState(index, E_DEST_STATE_IDLE);
		    XDEBUG_TRACE1_3("-MS_HUB- this= %p, dest=(%d, 0x%x) disable pumping",
				    this,
				    index,
				    GetDestXconnection(index));
		    m_p_item_running_jobs->JobUndone(MS_JOB_ID_ENABLE_PUMPING);
		    break;
		case E_DEST_STATE_THRESHOLD_CROSSED_IDLE:
		case E_DEST_STATE_ERROR:
		case E_DEST_STATE_IDLE:
		case E_DEST_STATE_WAITING_RN:
		case E_DEST_STATE_INVALID:
		case E_DEST_STATE_LAST:
		    XDEBUG_WARN1_3("this=%p, got DWR event from dest %d, while in state %s",
				   this,
				   index,
				   DestStateToString(m_dest_info_array[index].state));
		    MS_ASSERT_ZERO("unexpected event");
		    break;
	    }
	    break;
	case E_HUB_STATE_INVALID:
	case E_HUB_STATE_IDLE:
	case E_HUB_STATE_LAST:
	    XDEBUG_ERR1_2("this=%p, Event ReadNeeded occurred at invalid state: %s",
			  this,
			  HubStateToString(m_hub_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::HandleCancelReadNeededEvent()
/*!<
  \Description: Handle an event of canceling the current read needed
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeededEvent");

    switch (m_hub_state)
    {
	case E_HUB_STATE_SINGLE_DEST_WAITING_DWR:
	    /* is there any cancelreadneeded in record ??*/
	    MS_ASSERT_ZERO("NOT implement - should we send to all dest?");
	    /* @todo incase we wish to implement this,
	       need to send the CancelReadNeeeded to all attached dest in proper state*/
	    break;

	case E_HUB_STATE_IDLE:
	    XDEBUG_TRACE1_0("CancelReadNeeded in IDLE, doing nothing");
	    break;
	case E_HUB_STATE_MULTIPLE_DEST_WAITING_RN:
	case E_HUB_STATE_SINGLE_DEST_WAITING_RN:
	case E_HUB_STATE_INVALID:
	case E_HUB_STATE_LAST:
	    XDEBUG_ERR1_2("this=%p, CancelReadNeeded occurred at invalid state: %s",
			  this,
			  HubStateToString(m_hub_state));
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::HandleDestCommandEvent(_in_ HUB_EVENT_DEST_COMMAND   *p_dest_command)
/*!<
  \Description: Handle an event of dest command
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDestCommandEvent");

    XDEBUG_TRACE1_4("this=%p, got read_requirements command. current hub state is %s, m_dest_counter = %d, should_pass_data is %d",
		    this,
		    HubStateToString(m_hub_state),
		    m_dest_counter,
		    p_dest_command->p_command->data.read_requirements_info.should_pass_data);

    switch (m_hub_state)
    {
	case E_HUB_STATE_IDLE:
	    if(p_dest_command->p_command->data.read_requirements_info.should_pass_data == XTRUE)
	    {
		MS_ASSERT(m_dest_counter == 0);
		/* activat first destination by incrementing dest counter from 0 to 1*/
		m_dest_counter++;
		HubFsmSetState(E_HUB_STATE_SINGLE_DEST_WAITING_RN);
		HandleReadRequiermentsCmd(p_dest_command->p_caller, p_dest_command->p_command);
	    }
	    else
	    {
		XDEBUG_ERR1_2("this=%p, event occurred at invalid state=%s", this, HubStateToString(m_hub_state));
		MS_ASSERT_ZERO("Event occurred at invalid state");
	    }
	    break;
	case E_HUB_STATE_SINGLE_DEST_WAITING_RN:
	    HandleReadRequiermentsCmd(p_dest_command->p_caller, p_dest_command->p_command);
	    if(p_dest_command->p_command->data.read_requirements_info.should_pass_data == XTRUE)
	    {
		/*move hub state from single to multiple by incrementing dest counter from 1 to 2 */
		m_dest_counter++;
                m_did_move_from_single_to_multiple = XFALSE;
		XDEBUG_TRACE1_0("set m_did_move_from_single_to_multiple to XFALSE");
		HubFsmSetState(E_HUB_STATE_MULTIPLE_DEST_WAITING_RN);
	    }
	    else
	    {
		HubFsmSetState(E_HUB_STATE_IDLE);
		/* move hub state from multiple to single dest by decrementing  dest counter from 2 to 1*/
		m_dest_counter--;
	    }
	    break;
	case E_HUB_STATE_SINGLE_DEST_WAITING_DWR:
	    /*HandleReadRequiermentsCmd is called after issueing dwr because source(remux) is not expecting thiscommand in waiting state*/
	    if(p_dest_command->p_command->data.read_requirements_info.should_pass_data == XTRUE)
	    {
		/*incase new dest join and hub is stuck on other dest, trigger DWR to source(remux) filter,
		  which is in waiting data was read state,so following RN will be issued.
		*/
		XDEBUG_TRACE1_1("this=%p, new dest joined while the hub is waiting for dwr from other dest, issueDWR to source filter", this);
		/*move  hub state from single to multiple by incrementing dest counter from 1 to 2 */
		m_dest_counter++;
		m_did_move_from_single_to_multiple = XFALSE;
		XDEBUG_TRACE1_0("set m_did_move_from_single_to_multiple to XFALSE");
		IssueDWR(MS_STATUS_OK);
		HandleReadRequiermentsCmd(p_dest_command->p_caller, p_dest_command->p_command);
		HubFsmSetState(E_HUB_STATE_MULTIPLE_DEST_WAITING_RN);
	    }
	    else
	    {
		/*its not possible to reach here without getting DWR first*/
		XDEBUG_ERR1_2("this=%p, event occurred at invalid state=%s", this, HubStateToString(m_hub_state));
		MS_ASSERT_ZERO("Event occurred at invalid state");
	    }
	    break;
	case E_HUB_STATE_MULTIPLE_DEST_WAITING_RN:
	    HandleReadRequiermentsCmd(p_dest_command->p_caller, p_dest_command->p_command);
	    if(p_dest_command->p_command->data.read_requirements_info.should_pass_data != XTRUE)
	    {
		/* maintain hub state to multiple until dest coutner value reached to 2*/
		if(2 == m_dest_counter)
		{
		    /*set hub state to single_waiting_RN_state to manage following cases.
		     * 1. To allow hub to process further RN from source.
		     * 2. if another dest state is waiting DWR then avoid issuing DWR to source by setting hub state to waitng RN as Source does not expect DWR in idle state.
		     */
		    HubFsmSetState(E_HUB_STATE_SINGLE_DEST_WAITING_RN);
		    m_dest_counter--;

		    if(IsAnyDestStateWaitingDWR())
		    {
			m_did_move_from_multiple_to_single = XTRUE;
			XDEBUG_TRACE1_1("this=%p, hub is moving multiple to single dest and hub is waiting for dwr from other dest", this);
			SendHitMeCmd();
		    }
		}
		else
		{
		    /*decrement dest counter by 1 on each dest removed*/
		    m_dest_counter--;
		}
	    }
	    else
	    {
	       /*increment dest counter by 1 on each dest added*/
		m_dest_counter++;
	    }
	    break;
	case E_HUB_STATE_INVALID:
	case E_HUB_STATE_LAST:
	    XDEBUG_ERR1_2("this=%p, Event dest command occurred at invalid state: %s",
			  this,
			  HubStateToString(m_hub_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*------------------*/
/* Helper Functions */
/*------------------*/
/*---------------------------------------------------------------------------*/
XBOOL MSCPP::HUB_FILTER::IsAnyDestStateWaitingDWR()
{
	int i;
	XBOOL dest_state_waiting = XFALSE;
	for (i=0; i < MAX_DEST_NUMBER; i++ )
	{
		if(m_dest_info_array[i].state == E_DEST_STATE_WAITING_DWR )
		{
			dest_state_waiting = XTRUE;
		}
	}
	return dest_state_waiting;
}
/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::IssueDWR(_in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("IssueDWR");
    SRC_PUSH_DATA_WAS_READ_INFO dwr_info;
    XULONG 			min_offset;
    int 			i;
    XBOOL processing_done;
    /* go over the array and check what is the minimum current offset held by the dests,
       incase the minimum is above the current, advance the buffer info and issue DWR on that part */

    CalcMinOffset(&min_offset);
    XDEBUG_TRACE1_2("this=%p, minimum offset is %d bytes",
		    this,
		    min_offset);

    if (min_offset > m_buffer_info.GetBufferSize())
    {
	XDEBUG_TRACE1_1("this=%p, min offset is bigger then entire buffer, how come? for now, adjust the min_buffer to buffer size", this);
	min_offset = m_buffer_info.GetBufferSize();
    }

    /* trim the buffer to this min offset, advancing p_src by min_offset */
    m_buffer_info.Trim(min_offset);

    /* always use processing_done XFALSE as the hub has this info inside the buffer_info */
    processing_done = XFALSE;

    /* reduce all offset by the advanced value */
    for(i=0; i < MAX_DEST_NUMBER; i++)
    {
        if (m_dest_info_array[i].offset != 0)
        {
            XDEBUG_TRACE1_5("this=%p, reducing offset for dest(%d, 0x%x), from %d to %d",
                    this,
                    i,
                    GetDestXconnection(i),
                    m_dest_info_array[i].offset,
                    m_dest_info_array[i].offset - min_offset);
            m_dest_info_array[i].offset -= min_offset;
        }


/* 	/\* @todo do we need m_bytes_waiting_dwr per dest, and check here if != 0? *\/ */
/* 	if ((m_dest_info_array[i].offset != 0) || ( m_dest_info_array[i].state == E_DEST_STATE_WAITING_DWR)) */
/* 	{ */
/* 	    /\* some client still hold some data *\/ */
/* 	    XDEBUG_TRACE1_3("setting processing_done to false because dest %d " */
/* 			    "offset = %d , state = %s",  */
/* 			    i, */
/* 			    m_dest_info_array[i].offset, */
/* 			    DestStateToString(m_dest_info_array[i].state)); */
/* 	    processing_done = XFALSE; */
/* 	} */
    }

    /* generate DWR info and send it to caller */
    memset(&dwr_info, 0, sizeof(SRC_PUSH_DATA_WAS_READ_INFO));
    dwr_info.bytes_read = min_offset;
    dwr_info.processing_done = processing_done;
    XDEBUG_TRACE1_3("-MS_HUB- this= %p, issueing DWR for %d bytes, and proccessing_done = %s",
		    this,
		    dwr_info.bytes_read,
		    XBOOL_TO_STRING(dwr_info.processing_done));

    m_p_attached_src->DataWasRead(this, ms_status, &dwr_info);
}


/*---------------------------------------------------------------------------*/
bool MSCPP::HUB_FILTER::IsEnoughTimePassed(_in_ int index)
{
    XDEBUG_DEFINE_FUNC_INFO("IsEnoughTimePassed");
    bool result = false;
    /* @tbd improve this function so it won't call MS_PORT_GetTimeInMilli every time,
       as this call can take some time */
    uint32_t current_time = MS_PORT_GetTimeInMilli();
    uint32_t time_passed;

    time_passed = current_time - m_dest_info_array[index].time_rn_was_issued;
    if (time_passed > m_dest_info_array[index].read_timeout)
    {
	result = true;
    }

    XDEBUG_TRACE1_6("this=%p, dest(%d, 0x%x), time_passed = %d, read_timeout = %d "
		    "result = %s",
		    this,
		    index,
		    GetDestXconnection(index),
		    time_passed,
		    m_dest_info_array[index].read_timeout,
		    XBOOL_TO_STRING(result));

    return result;
}

bool MSCPP::HUB_FILTER::IsEnoughTimePassedToRaiseThresholdCrossed(_in_ int index)
{
    XDEBUG_DEFINE_FUNC_INFO("IsEnoughTimePassedToRaiseThresholdCrossed");
    bool result = false;
    uint32_t current_time = MS_PORT_GetTimeInMilli();
    uint32_t time_passed;

    if (current_time >= m_dest_info_array[index].time_rn_was_issued)
    {
	time_passed = current_time - m_dest_info_array[index].time_rn_was_issued;
    }
    else
    {
	/* avoid wrap-around issue */
	time_passed = current_time;
    }

    /* we want to check this time-criterion only for dests that are waiting for DWR (i.e. stuck due to network connection) and not for dests that are waiting for RN (i.e. stuck due to signal-loss). In addition -
       time factor check is not valid for record connnection means time factor need to be checked only for live to net*/
    if ((m_dest_info_array[index].state != E_DEST_STATE_WAITING_DWR) ||
	(0 == m_dest_info_array[index].buffer_threshold_crossed_time_factor))
    {
	result = false;
    }
    else if (time_passed > (m_dest_info_array[index].read_timeout * m_dest_info_array[index].buffer_threshold_crossed_time_factor))
    {
	result = true;
    }
    else
    {
	/* just to suppress MISRA.IF.NO_ELSE warning */
    }

    XDEBUG_TRACE1_4("index %d, time_passed = %d, read_timeout = %d "
		    "result = %s",
		    index,
		    time_passed,
		    m_dest_info_array[index].read_timeout,
		    XBOOL_TO_STRING(result));

    return result;
}

/*---------------------------------------------------------------------------*/
bool MSCPP::HUB_FILTER::IsStillEnoughDataToPush(_in_ int arr_index)
{
    XDEBUG_DEFINE_FUNC_INFO("IsStillEnoughDataToPush");
    bool result = false;

    DEST_CONTENT_HEADER temp_header;
    MS_STATUS ms_status;

    if (m_dest_info_array[arr_index].min_push_bytes > 0) /* 0 means that there is no size limit on push */
    {
	/*get pending bytes per dest, according to its offset*/
	ms_status = m_buffer_info.GenerateHeaderByOffset(m_dest_info_array[arr_index].offset, &temp_header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);

	if (temp_header.packet_bytes_data >= m_dest_info_array[arr_index].min_push_bytes)
	{
	    /* another RN can be issued to this dest right away, as there is enough data to fill its buffer */
	    result = true;
	    XDEBUG_TRACE1_6("this=%p, dest(%d, 0x%x), pending data size = %d, min_push_bytes = %d. result = %s",
			    this,
			    arr_index,
			    GetDestXconnection(arr_index),
			    temp_header.packet_bytes_data,
			    m_dest_info_array[arr_index].min_push_bytes,
			    XBOOL_TO_STRING(result));
	}
    }

XDEBUG_EXIT_POINT:
    return result;

}

/*===========================================================================*/
MS_STATUS MSCPP::HUB_FILTER::TrimHeaderToPushQuantomSize(_in_out_ DEST_CONTENT_HEADER 	*p_header,
							 _in_ XULONG 			 quantom_size_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("TrimHeaderToPushQuantomSize");

    /* make the given header align to given quantom size.
       1. check if it align
       2. if yes, return as is,
       3, if not, calculate how much should be trim in order to align and adpat the header data for it.
       in case after trim it result in zero, memset entire header.
    */
    if (p_header->num_bytes < quantom_size_bytes)
    {
	XDEBUG_TRACE1_3("this=%p, num bytes to send is less then quantom_size_bytes, memset the header. num_bytes = %d , quantom_size_bytes = %d",
			this,
			p_header->num_bytes,
			quantom_size_bytes);
	memset(p_header, 0 , sizeof(DEST_CONTENT_HEADER));
    }
    else if ((p_header->num_bytes % quantom_size_bytes) != 0)
    {
	XDEBUG_TRACE1_3("this=%p, num_bytes %d, isn't align to quantom_size_bytes %d",
			this,
			p_header->num_bytes,
			quantom_size_bytes);

	p_header->num_bytes -= p_header->num_bytes % quantom_size_bytes;
	XDEBUG_TRACE1_2("this=%p, adjusted num_bytes to %d",
			this,
			p_header->num_bytes);

	/* if we trimed the num_bytes, and we also have aux it is problematic - it mean we can never push the end of the buffer,
	   as the buffer itself isn't align */
	MS_ASSERT(p_header->num_bytes_aux == 0);

	/* in case we trim the entire num bytes, memset the header*/
	if(p_header->num_bytes == 0)
	{
	    memset(p_header, 0 , sizeof(DEST_CONTENT_HEADER));
	}
	else
	{
	    /* otherwise update the packet_bytes_data*/
	    p_header->packet_bytes_data = p_header->num_bytes + p_header->num_bytes_aux;
	}

    }
    else if ((p_header->num_bytes_aux % quantom_size_bytes) != 0)
    {
	XDEBUG_TRACE1_3("this=%p, num_bytes_aux %d, isn't align to quantom_size_bytes %d",
			this,
			p_header->num_bytes_aux,
			quantom_size_bytes);

	p_header->num_bytes_aux -= p_header->num_bytes_aux % quantom_size_bytes;
	XDEBUG_TRACE1_2("this=%p, adjusted num_bytes_aux to %d",
			this,
			p_header->num_bytes_aux);

	/* update the packet_bytes_data*/
	p_header->packet_bytes_data = p_header->num_bytes + p_header->num_bytes_aux;
    }
    else
    {
	/* just to suppress MISRA.IF.NO_ELSE warning */
    }

    return MS_STATUS_OK;
}

/*===========================================================================*/
void MSCPP::HUB_FILTER::TrimHeaderToMaxPushBytes(_in_out_ DEST_CONTENT_HEADER *p_header,
                                                                        _in_ int index)
{
    XDEBUG_DEFINE_FUNC_INFO("TrimHeaderToMaxPushBytes");

    /* If there is a PUSH limit (max_push_bytes non-zero) for this destination, then trim header if bigger than limit */
    /* For RECORD, max_push_bytes is the destination buffer_size (size of smallest buffer in all the destination buffers or 0 if no buffer limit) */
    /* For LIVE_TO_HTTP, max_push_bytes is minimum of MaxRecommendedBytesForLiveToNet and destination buffer_size or 0 if no buffer limit */
    if(m_dest_info_array[index].max_push_bytes != 0)
    {
        if(DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header) > m_dest_info_array[index].max_push_bytes)
        {
            /* Note that SplitHeader asserts if we try to split in garbage_bytes_after */
            /* But currently hub does not add any garbage bytes so we need not worry about it */
            XDEBUG_TRACE1_2("header to send is too big, split the header. header size = %d, max_push_bytes = %d",
               DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header),
               m_dest_info_array[index].max_push_bytes);
            /* split the header according to m_max_chunk_size*/
            MSUTILS::SplitHeader(p_header,
                 MPEG_PACKET_SIZE,
                 m_dest_info_array[index].max_push_bytes,
                 p_header,
                 NULL);
        }
    }

    return;
}

/*===========================================================================*/
void MSCPP::HUB_FILTER::CalcMinOffset(_out_ XULONG *p_min_offset)
{
    XDEBUG_DEFINE_FUNC_INFO("CalcMinOffset");
    int i=0;

    *p_min_offset = UINT32_MAX;
    for (i=0; i < MAX_DEST_NUMBER; i++ )
    {
	if (!(m_dest_info_array[i].state == E_DEST_STATE_INVALID )
	    && (m_dest_info_array[i].state != E_DEST_STATE_THRESHOLD_CROSSED_IDLE)
	    && (m_dest_info_array[i].offset < *p_min_offset))
	{
	    *p_min_offset = m_dest_info_array[i].offset;
	    XDEBUG_TRACE1_5("this=%p, setting p_min_quantum to %d, from dest(%d, 0x%x), it state is %s",
			    this,
			    *p_min_offset,
			    i,
			    GetDestXconnection(i),
			    DestStateToString(m_dest_info_array[i].state));
	}
	else
	{
	    if (m_dest_info_array[i].p_dest != NULL)
	    {
		XDEBUG_TRACE1_5("this=%p, ignoring dest(%d, 0x%x), as its state is %s and offset %lu",
				this,
				i,
				GetDestXconnection(i),
				DestStateToString(m_dest_info_array[i].state),
				m_dest_info_array[i].offset);
	    }
	}
    }

    /* couldn't find any dest with smaller value diff from zero*/
    if (*p_min_offset == UINT32_MAX)
    {
	*p_min_offset = 0;
    }

}

/*===========================================================================*/
void MSCPP::HUB_FILTER::CalcMinPushingParams(_out_ XULONG *p_min_quantum, _out_ XULONG *p_min_read_timeout)
{
    XDEBUG_DEFINE_FUNC_INFO("CalcMinPushingParams");
    int i=0;

    /* AKATZ @todo , need to consider only valid dest */

    *p_min_quantum = UINT32_MAX;
    for (i=0; i < MAX_DEST_NUMBER; i++ )
    {

	if ((m_dest_info_array[i].state !=  E_DEST_STATE_INVALID )&&
	    (m_dest_info_array[i].quantum_size_bytes !=0) &&
	    (m_dest_info_array[i].quantum_size_bytes < *p_min_quantum))
	{
	    *p_min_quantum = m_dest_info_array[i].quantum_size_bytes;
	    XDEBUG_TRACE1_4("this=%p, setting p_min_quantum to %d, from dest(%d, 0x%x)",
			    this,
			    *p_min_quantum,
			    i,
			    GetDestXconnection(i));
	}
    }

    *p_min_read_timeout = UINT32_MAX;
    for (i=0; i < MAX_DEST_NUMBER; i++ )
    {
	if ((m_dest_info_array[i].state !=  E_DEST_STATE_INVALID ) &&
	    (m_dest_info_array[i].read_timeout !=0) &&
	    (m_dest_info_array[i].read_timeout < *p_min_read_timeout))
	{
	    *p_min_read_timeout = m_dest_info_array[i].read_timeout;
	    XDEBUG_TRACE1_4("this=%p, setting p_min_read_timeout to %d, from dest(%d, 0x%x)",
			    this,
			    *p_min_read_timeout,
			    i,
			    GetDestXconnection(i));
	}
    }

    /* couldn't find any dest with smaller value diff from zero*/
    if (*p_min_read_timeout == UINT32_MAX)
    {
	*p_min_read_timeout = 0;
    }

}
/*---------------------------------------------------------------------------*/
void HUB_FILTER::SendHitMeCmd()
{
    XDEBUG_DEFINE_FUNC_INFO("SendHitMeCmd");
    SRC_CMD cmd;

    XDEBUG_TRACE1_1("this=%p, Issuing hit me", this);

    cmd.tag = E_SRC_CMD_HIT_ME;
    m_p_attached_src->Command(this,&cmd);
}
/*---------------------------------------------------------------------------*/
void HUB_FILTER::HandleEnablePumpingJob(uint32_t        job_id,
					JOB_OPERATION   operation,
					void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_ENABLE_PUMPING job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_ENABBLE_PUMPING
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleEnablePumpingJob");
    HUB_FILTER 	*p_hub = (HUB_FILTER*)p_user_data;
    int 	 index;
    MS_STATUS 	 ms_status;
    XDEBUG_TRACE3_0("");

    MS_ASSERT(job_id == MS_JOB_ID_ENABLE_PUMPING);
    ms_status = p_hub->FindDestInArray(p_hub->m_p_item_running_jobs, &index);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* @todo, maybe this should be an event into the dest FSM and it will set state according? */
	    MS_ASSERT(p_hub->m_dest_info_array[index].state == E_DEST_STATE_IDLE);
	    /* from now this dest can start getting data */
	    p_hub->DestSetState(index, E_DEST_STATE_WAITING_RN);
	    XDEBUG_TRACE1_3("-MS_HUB- this=%p, dest=(%d, 0x%x) enable pumping",
			    p_hub,
			    index,
			    p_hub->GetDestXconnection(index));
	    p_hub->m_p_item_running_jobs->JobDone(job_id, ms_status);
	    break;
	case E_JOB_OPERATION_UNDO:
	    switch(p_hub->m_dest_info_array[index].state)
	    {
		case E_DEST_STATE_WAITING_DWR:
			XDEBUG_TRACE1_3("-MS_HUB- this=%p, dest=(%d, 0x%x) wish to disable pumping, but dest still processing data. cancel it",
				p_hub,
				index,
				p_hub->GetDestXconnection(index));
			p_hub->DestSetState(index, E_DEST_STATE_CANCELING);
			p_hub->m_dest_info_array[index].p_dest->CancelReadNeeded(p_hub);
			break;

		case E_DEST_STATE_WAITING_RN:
		case E_DEST_STATE_ERROR:
		case E_DEST_STATE_THRESHOLD_CROSSED_IDLE:
		    /* from now this dest cannot continue to get data */
		    p_hub->DestSetState(index, E_DEST_STATE_IDLE);
		    XDEBUG_TRACE1_3("-MS_HUB- this=%p, dest=(%d, 0x%x) pumping disabled",
				    p_hub,
				    index,
				    p_hub->GetDestXconnection(index));
		    p_hub->m_p_item_running_jobs->JobUndone(job_id);
		    break;
		case E_DEST_STATE_THRESHOLD_CROSSED_CANCELING:
		    XDEBUG_TRACE1_3("-MS_HUB- this=%p, dest=(%d, 0x%x) wish to disable pumping, but dest still processing cancelling",
				    p_hub,
				    index,
				    p_hub->GetDestXconnection(index));
		    p_hub->m_dest_info_array[index].did_pumping_undone = true;
		    break;
		case E_DEST_STATE_IDLE:
		case E_DEST_STATE_CANCELING:
		case E_DEST_STATE_INVALID:
		case E_DEST_STATE_LAST:
		    XDEBUG_WARN1_4("this=%p, got disable pumping event from dest(%d, 0x%x), while in state %s",
				   p_hub,
				   index,
				   p_hub->GetDestXconnection(index),
				   p_hub->DestStateToString(p_hub->m_dest_info_array[index].state));
		    MS_ASSERT_ZERO("unexpected event");
		    break;
	    }
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS HUB_FILTER::LoadConfiguration(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");
    MS_STATUS 	ms_status;
    XLONG 		num_live;

    /* read the number of support live to net from the config file*/
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLiveToNetwork",
					       &num_live);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /*
       make sure the number of dest support by the hub is more/equal to number define in config file
       in case we wish the array size to be according to the config file the array will need to be dynamically allocated
       we comapre aginst num_live+1 as we might have up to addtional 1 record on the same demux output sharing.
    */
    if(MAX_DEST_NUMBER < (num_live +1))
    {
	XDEBUG_WARN1_2("The hub filter support only %d dest, while the config file support up to %d live to net",
		       MAX_DEST_NUMBER,
		       num_live);
	ms_status = MS_STATUS_ERROR;
    }

    ms_status = CONFIG_MGR_GetValueUnsignedInt32("MaxRecommendedBytesForLiveToNet",
                             &MaxRecommendedBytesForLiveToNet);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Info logged as WARN so that this info could be useful for debugging in logs from default release_dbg builds */
    /* Since LoadConfiguration is done only once, should be seen only once during bootup */
    XDEBUG_WARN1_1("-MS_HUB- MaxRecommendedBytesForLiveToNet=%lu",
                MaxRecommendedBytesForLiveToNet);

XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/
void HUB_FILTER::HandlePumpingWithoutConditionJob(uint32_t        job_id,
						  JOB_OPERATION   operation,
						  void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_PUMPING_WITHOUT_CONDITION job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_PUMPING_WITHOUT_CONDITION
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePumpingWithoutConditionJob");
    HUB_FILTER 	*p_hub = (HUB_FILTER*)p_user_data;
    int 	 index;
    MS_STATUS 	 ms_status;
    XDEBUG_TRACE3_0("");

    MS_ASSERT(job_id == MS_JOB_ID_PUMPING_WITHOUT_CONDITION);
    ms_status = p_hub->FindDestInArray(p_hub->m_p_item_running_jobs, &index);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    MS_ASSERT_ZERO("this job id undo only");
	    break;
	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE1_3("-MS_HUB- this=%p, dest=(%d, 0x%x) should ignore condition",
			    p_hub,
			    index,
			    p_hub->GetDestXconnection(index));
	    p_hub->m_dest_info_array[index].should_ignore_condition = true;
	    p_hub->m_p_item_running_jobs->JobUndone(job_id);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------*/
/* Helper Functions per dest */
/*---------------------------*/

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::DestSetState(_in_ int index, _in_ DEST_STATE  new_state)
/*!<
  \Description: Change the dest fsm state
  \Parameters:
  \- new_state : state to change to
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestSetState");

    /* check if state has indeed changed */
    if (new_state != m_dest_info_array[index].state)
    {
	XDEBUG_TRACE1_5("this=%p, dest=(%i, 0x%x) from %s, to %s",
			this,
			index,
			GetDestXconnection(index),
			DestStateToString(m_dest_info_array[index].state),
			DestStateToString(new_state));

	m_dest_info_array[index].state = new_state;
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::DestRaiseError(_in_ int index, _in_ MS_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("DestRaiseError");

    if (m_dest_info_array[index].p_item != NULL)
    {
	XDEBUG_TRACE1_1("this=%p, Reporting fatal error to dest's Item", this);
	m_dest_info_array[index].p_item->FatalError(status);
    }
    else
    {
	MS_ASSERT_ZERO("p_item of this dest is NULL. Can't report fatal-error");
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::HandleDWRPerDest(_in_ int index, _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_info)
{
   XDEBUG_DEFINE_FUNC_INFO("HandleDWRPerDest");
   DEST_PUSH_READ_NEEDED_INFO 	read_needed_info;
   bool 			can_issue;

   XDEBUG_TRACE1_5("-MS_HUB- this=%p, dest=(%d, 0x%x) got DWR for %d bytes processing_done = %s",
		   this,
		   index,
		   GetDestXconnection(index),
		   p_info->bytes_read,
		   XBOOL_TO_STRING(p_info->processing_done));

   /* advance the offset information for this dest */
   AdvanceOffsetPerDest(index, p_info);

   if (m_dest_info_array[index].state != E_DEST_STATE_IDLE)
   {
	   DestSetState(index, E_DEST_STATE_WAITING_RN);

       /* check if can issue additional read needed for this dest */
	   can_issue = ShouldIssueRNPerDest(index,XFALSE, &read_needed_info);

       if (can_issue)
       {
	       IssueRNPerDest(index, read_needed_info);
       }
   }
   else
   {
       /* dest is currently in IDLE state. This means that nothing should be sent to it, so stay in IDLE */
       XDEBUG_TRACE1_1("this=%p, Dest is in IDLE state. staying in IDLE and not issuing RN", this);
   }
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::IssueRNPerDest(_in_ int index, _in_ DEST_PUSH_READ_NEEDED_INFO read_needed_info)
{
    XDEBUG_DEFINE_FUNC_INFO("IssueRNPerDest");
    /* set state for this dest */
    DestSetState(index, E_DEST_STATE_WAITING_DWR);

    /* save current time, as last time of issueing read needed */
    m_dest_info_array[index].time_rn_was_issued = MS_PORT_GetTimeInMilli();
    m_dest_info_array[index].bytes_waiting_dwr += DESTINATION_HEADER_GET_TOTAL_BYTES(read_needed_info.header);

    /* @todo: erez */
/*    XI64Sub(
	(XI64*)&(read_needed_info.header.first_packet_number),
	(XI64*)&(read_needed_info.header.first_packet_number),
	(XI64*)&(m_dest_info_array[index].initial_packet_offset));
*/

    XDEBUG_TRACE1_5("-MS_HUB- this=%p, dest=(%d, 0x%x) hub issueing RN bytes_waiting_dwr = %d with header %s",
		    this,
		    index,
		    GetDestXconnection(index),
		    m_dest_info_array[index].bytes_waiting_dwr,
		    MSUTILS::HeaderPointersToString(&read_needed_info.header));

    /* issue read needed request to this dest */
    m_dest_info_array[index].p_dest->ReadNeeded(this,
						&read_needed_info);
}


/*---------------------------------------------------------------------------*/
bool MSCPP::HUB_FILTER::ShouldIssueRNPerDest(_in_ int index, _in_ XBOOL should_consume_all_data ,_out_ DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ShouldIssueRNPerDest");
    bool can_issue_rn = false;

	/*check following to issueRN to dest.
	 * if dest state is waitng RN and
	 * hit me issued to sync last chunk (should_ignore_condition)||
	 * is dest timpstamp expired ||
	 * pending data for this this dest is bigger than the dest's buffer-zise
	 *             (so probably data should be pushed in number of iterations, based on the dest's buffer-size - see CQ1580459)
	 */
    if((m_dest_info_array[index].state == E_DEST_STATE_WAITING_RN) &&
	((m_dest_info_array[index].should_ignore_condition == true) ||
	 (IsEnoughTimePassed(index))||(XTRUE == should_consume_all_data)||(IsStillEnoughDataToPush(index))))
    {
	GenerateHeaderToPush(index, &p_read_needed_info->header);
	/* if there is data to send */
	if (p_read_needed_info->header.packet_bytes_data != 0)
	{
	    can_issue_rn = true;
	}
	else
	{
	    XDEBUG_TRACE1_3("this=%p, tried to issue RN to dest(%d, 0x%x) but header result in 0 bytes", this, index, GetDestXconnection(index));
	}
    }
    else
    {
	XDEBUG_TRACE1_3("this=%p, tried to issue RN to dest(%d, 0x%x) but can't (or wrong state or not enought time)", this, index, GetDestXconnection(index));
    }


    return can_issue_rn;
}


/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::HUB_FILTER::GenerateHeaderToPush(_in_ int index, _out_ DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("GenerateHeaderToPush");
    /* get the next header to push to this dest, according to the alinemnt and dest buffer offset */

    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = m_buffer_info.GenerateHeaderByOffset(m_dest_info_array[index].offset, p_header);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Trim header if header total size exceeds recommended maximum bytes configured */
    TrimHeaderToMaxPushBytes(p_header, index);

    if (m_dest_info_array[index].should_ignore_condition == false)
    {
	/* trim the header to requested quantom size */
	TrimHeaderToPushQuantomSize(p_header, m_dest_info_array[index].quantum_size_bytes);
    }

    /* print the header*/
    XDEBUG_TRACE1_4("this=%p, return header for dest(%d, 0x%x) : %s",
		    this,
		    index,
		    GetDestXconnection(index),
		    MSUTILS::HeaderPointersToString(p_header));
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::HUB_FILTER::AdvanceOffsetPerDest(_in_ int index, _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_info)
{
   XDEBUG_DEFINE_FUNC_INFO("AdvanceOffsetPerDest");
   MS_STATUS 	ms_status = MS_STATUS_OK;

   if (p_info == NULL)
   {
       XDEBUG_WARN1_1("this=%p, p_info == NULL", this);
       m_dest_info_array[index].bytes_waiting_dwr = 0;
   }
   else
   {

       XDEBUG_TRACE1_5("this=%p, dest(%d, 0x%x), advance offset: current offset =%d with %d bytes",
		       this,
		       index,
		       GetDestXconnection(index),
		       m_dest_info_array[index].offset,
		       p_info->bytes_read);


       /* @todo should handle proccessing_done flag and status from dest */
       if(p_info->processing_done == XTRUE)
       {
	   m_dest_info_array[index].bytes_waiting_dwr = 0;
       }
       else
       {
	   MS_ASSERT(m_dest_info_array[index].bytes_waiting_dwr >= p_info->bytes_read);
	   m_dest_info_array[index].bytes_waiting_dwr -= p_info->bytes_read;
       }

       /* advance pointer and wrap around if needed */
       m_dest_info_array[index].offset += p_info->bytes_read;
       if (m_dest_info_array[index].offset > m_buffer_info.GetBufferCapacity() )
       {
	   m_dest_info_array[index].offset -= m_buffer_info.GetBufferCapacity();
       }

       XDEBUG_TRACE1_2("this=%p, after advancing offset =%d",
		       this,
		       m_dest_info_array[index].offset);
   }

   return ms_status;
}

/**
 * @brief handle the given command;
 *   1. update info in the array for this caller with the info from the command
 *   2. check if the minimum value has change, if yes - send command to src filter with the minimum values.
 *
 * @param p_caller
 * @param p_command
 *
 * @temporal synchronous/asynchronous, immediate/long
 */
void MSCPP::HUB_FILTER::HandleReadRequiermentsCmd(_in_ MSCPP::MS_DEST_PUSH   	*p_caller,
						  _in_ const SRC_CMD  		*p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadRequiermentsCmd");
    int 	index;
    MS_STATUS 	ms_status 	    = MS_STATUS_OK;
    XULONG 	current_min_quantum, new_min_quantum;
    XULONG 	current_min_read_timeout, new_min_read_timeout;
    SRC_CMD 	new_command;

    /* update the values per this dest ,
       check if need to update current min, and send it to remux*/
    ms_status = FindDestInArray(p_caller, &index);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* calc the current minimum - without the newly dest */
    CalcMinPushingParams(&current_min_quantum, &current_min_read_timeout);

    /* set the given value to this dest*/
    m_dest_info_array[index].quantum_size_bytes = p_command->data.read_requirements_info.quantum_size_bytes;
    m_dest_info_array[index].alignment_bytes = p_command->data.read_requirements_info.alignment_bytes;
    m_dest_info_array[index].read_timeout = p_command->data.read_requirements_info.read_timeout;
    m_dest_info_array[index].buffer_threshold_crossed_percentage = p_command->data.read_requirements_info.buffer_threshold_crossed_percentage;
    m_dest_info_array[index].buffer_threshold_crossed_time_factor = p_command->data.read_requirements_info.buffer_threshold_crossed_time_factor;
    m_dest_info_array[index].max_push_bytes = p_command->data.read_requirements_info.max_buffer_size;
    m_dest_info_array[index].min_push_bytes = p_command->data.read_requirements_info.max_buffer_size;

    if(m_dest_info_array[index].p_item->GetXconType() == MS_XCON_TYPE_LIVE_TO_NET)
    {
        /* If LIVE_TO_NET and configured with MaxRecommendedBytesForLiveToNet, update max_push_bytes if MaxRecommendedBytesForLiveToNet is less */
        /* For LIVE_TO_NET (network based chain using hub), we do not want to send big chunks */
        /* to avoid too much TCP blocking with bigger chunks. preferable to keep below tcp recv window size */
        /* Note that very small chunks could mean we may not be able to DRM process and send data quick enough */
        if((MaxRecommendedBytesForLiveToNet != 0)
            && ((m_dest_info_array[index].max_push_bytes == 0)
                || (MaxRecommendedBytesForLiveToNet < m_dest_info_array[index].max_push_bytes)))
        {
            XDEBUG_TRACE1_2("-MS_HUB- Received max_buffer_size = %lu but MaxRecommendedBytesForLiveToNet (%lu) is lesser",
                m_dest_info_array[index].max_push_bytes,
                MaxRecommendedBytesForLiveToNet);

            m_dest_info_array[index].max_push_bytes = MaxRecommendedBytesForLiveToNet;
        }

        /* For Network Connections (LIVE_TO_NET), we should push as much data as feasible */
        /* so set min_push_bytes to be equal to quantum_size_bytes */
        m_dest_info_array[index].min_push_bytes = m_dest_info_array[index].quantum_size_bytes;
    }

    XDEBUG_TRACE1_10("-MS_HUB- this= %p, dest=(%d, 0x%x) setting read_requirements_info for dest: quantum_size_bytes = %d, "
		    "alignment_bytes = %d, read_timeout = %d, should_pass_data = %s, buffer_threshold_crossed_percentage = %lu"
		    "buffer_threshold_crossed_time_factor = %lu, max_push_bytes = %lu",
		    this,
		    index,
		    GetDestXconnection(index),
		    m_dest_info_array[index].quantum_size_bytes,
		    m_dest_info_array[index].alignment_bytes,
		    m_dest_info_array[index].read_timeout,
		    XBOOL_TO_STRING(p_command->data.read_requirements_info.should_pass_data),
		    m_dest_info_array[index].buffer_threshold_crossed_percentage,
		    m_dest_info_array[index].buffer_threshold_crossed_time_factor,
	            m_dest_info_array[index].max_push_bytes);

    XDEBUG_TRACE1_3("this=%p, before updating , current min quantum is %d , current min read timeout = %d",
		    this, current_min_quantum , current_min_read_timeout);
    if (p_command->data.read_requirements_info.should_pass_data == XTRUE)
    {
		DestSetState(index, E_DEST_STATE_IDLE);
		/* reset all dest parameters */
		m_dest_info_array[index].time_rn_was_issued = MS_PORT_GetTimeInMilli();
		m_dest_info_array[index].offset = m_buffer_info.GetNextAlignOffset(m_dest_info_array[index].quantum_size_bytes);
		m_dest_info_array[index].bytes_waiting_dwr = 0;
		m_dest_info_array[index].should_ignore_condition = false;
		m_buffer_info.CalcFirstPacketNumberByOffset(m_dest_info_array[index].offset, &(m_dest_info_array[index].initial_packet_offset));
	/*
		if (XI64Equal(&(m_dest_info_array[index].initial_packet_offset) ,&ms_zero64))
		{
	    	XI64Add(&(m_dest_info_array[index].initial_packet_offset),
		    &(m_dest_info_array[index].initial_packet_offset),
		    &ms_one64);
		}
	*/
    }
    else
    {
	XDEBUG_TRACE1_1("this=%p, No need to send remux new value as it's zero", this);
		m_dest_info_array[index].offset = 0;
		DestSetState(index, E_DEST_STATE_INVALID);
    }

    /* calc the new minimum - with the newly dest (as we set it params and state) */
    CalcMinPushingParams(&new_min_quantum, &new_min_read_timeout);
    XDEBUG_TRACE1_3("this=%p, AFTER updating , new  min quantum is %d ,new min read timeout = %d",
		    this, new_min_quantum , new_min_read_timeout);

    /* in case the min value changed and diff from zero , send to remux filter */
    if (((new_min_quantum != current_min_quantum) || (new_min_read_timeout != current_min_read_timeout)) &&
	(new_min_read_timeout != 0))
    {
	/* copy the given command*/
	new_command = *p_command;

	/* change the params*/
	new_command.data.read_requirements_info.quantum_size_bytes = new_min_quantum;
	new_command.data.read_requirements_info.read_timeout = new_min_read_timeout;
	XDEBUG_TRACE1_3("this=%p, minimum values changed, send command to remux with values: "
			"quantum_size_bytes = %d, read_timeout = %d",
			this,
			new_command.data.read_requirements_info.quantum_size_bytes,
			new_command.data.read_requirements_info.read_timeout );
	/* send the command */
	m_p_attached_src->Command(this, &new_command);
    }
}

/*---------------------------------------*/
/* Helper Functions to handle dest array */
/*---------------------------------------*/


/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::HUB_FILTER::AddDestToArray(_in_ ITEM *p_item, _in_ MS_DEST_PUSH *p_attached_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("AddDestToArray");
    MS_STATUS ms_status = MS_STATUS_OK;
    int i=0;

    /*first, use this opportunity to print the dests in the array to the log
      (cannot be combined with the next for-loop because of the 'break') */
    for (i=0; i<MAX_DEST_NUMBER; i++)
    {
	if (m_dest_info_array[i].p_dest != NULL)
	{
	    XDEBUG_TRACE1_3("this=%p, currently in array: dest(%d, 0x%x)", this, i, GetDestXconnection(i));
	}
    }

    for (i=0; i<MAX_DEST_NUMBER; i++)
    {
	if (m_dest_info_array[i].p_dest == NULL)
	{
	    /* found empty slot*/
	    XDEBUG_TRACE1_2("this=%p, found empty slot at index %d", this, i);
	    m_dest_info_array[i].p_dest = p_attached_dest;
	    m_dest_info_array[i].p_item = p_item;

	    /* all entry should be cleared, as we clear in remove. */
	    break;
	}
    }

    if(i == MAX_DEST_NUMBER)
    {
	XDEBUG_WARN1_1("this=%p, didn't find empty slot", this);
	ms_status = MS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_2("this=%p, m_dest_counter is %d", this, m_dest_counter);
        if(m_dest_counter == 1)
        {
            m_did_move_from_single_to_multiple = XTRUE;
            XDEBUG_TRACE1_0("set m_did_move_from_single_to_multiple to XTRUE");
        }
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::HUB_FILTER::RemoveDestFromArray(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveDestFromArray");
    MS_STATUS ms_status;
    int index;
    int i = 0;
    /* do we want to loop here, or add anther FindDestInArray according to item? */

    ms_status = FindDestInArray(p_item,&index);

    MS_XERR_AB(ms_status == MS_STATUS_OK);
    ClearDestInfo(index);

    if((m_dest_counter <= 1) && (m_did_move_from_single_to_multiple == XTRUE))
    {
        m_did_move_from_single_to_multiple = XFALSE;
        XDEBUG_TRACE1_0("set m_did_move_from_single_to_multiple to XFALSE");
    }

    XDEBUG_TRACE1_2("this=%p, m_dest_counter is  %d", this, m_dest_counter);

    /*use this opportunity to print the dests in the array to the log
      (cannot be combined with the next for-loop because of the 'break') */
    for (i=0; i<MAX_DEST_NUMBER; i++)
    {
	if (m_dest_info_array[i].p_dest != NULL)
	{
	    XDEBUG_TRACE1_3("this=%p, currently in array: dest(%d, 0x%x)", this, i, GetDestXconnection(i));
	}
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::HUB_FILTER::FindDestInArray(_in_ MS_DEST_PUSH *p_attached_dest, _out_ int *p_index)
{
    XDEBUG_DEFINE_FUNC_INFO("FindDestInArray");
    MS_STATUS ms_status;

    int i=0;
    for (i=0; i < MAX_DEST_NUMBER; i++)
    {
	if(m_dest_info_array[i].p_dest == p_attached_dest)
	{
	    XDEBUG_TRACE1_3("this=%p, found dest (%d, 0x%x)", this, i, GetDestXconnection(i));
	    ms_status = MS_STATUS_OK;
	    break;
	}
    }

    if (i == MAX_DEST_NUMBER)
    {
	XDEBUG_WARN1_2("this=%p, didn't find dest = %#x in array", this, p_attached_dest);
	i = -1;
	ms_status = MS_STATUS_ERROR;
    }

    *p_index = i;
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::HUB_FILTER::FindDestInArray(_in_ ITEM *p_item, _out_ int *p_index)
{
    XDEBUG_DEFINE_FUNC_INFO("FindDestInArray");
    MS_STATUS ms_status;

    int i=0;
    for (i=0; i < MAX_DEST_NUMBER; i++)
    {
	if(m_dest_info_array[i].p_item == p_item)
	{
	    XDEBUG_TRACE1_2("this=%p, found item at index %d", this, i);
	    ms_status = MS_STATUS_OK;
	    break;
	}
    }

    if (i == MAX_DEST_NUMBER)
    {
	XDEBUG_WARN1_2("this=%p, didn't find item = %#x in array", this, p_item);
	i = -1;
	ms_status = MS_STATUS_ERROR;
    }

    *p_index = i;
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void MSCPP::HUB_FILTER::ClearDestInfo(_in_ int index)
{
    XDEBUG_DEFINE_FUNC_INFO("ClearDestInfo");

    /* AKATZ , maybe memset is enough? */
    XDEBUG_TRACE1_2("this=%p, clearing info at index %d",this, index);

    m_dest_info_array[index].quantum_size_bytes = 0;
    m_dest_info_array[index].alignment_bytes = 0;
    m_dest_info_array[index].read_timeout = 0;
    m_dest_info_array[index].should_ignore_condition = false;
    m_dest_info_array[index].did_pumping_undone = false;

    DestSetState(index, E_DEST_STATE_INVALID);

    m_dest_info_array[index].time_rn_was_issued = 0;
    m_dest_info_array[index].offset = 0;
    m_dest_info_array[index].bytes_waiting_dwr = 0;
    XI64Set(&(m_dest_info_array[index].initial_packet_offset), &ms_minus_one64);
    m_dest_info_array[index].p_dest = NULL;
    m_dest_info_array[index].p_item = NULL;
    m_dest_info_array[index].max_push_bytes = 0;
    m_dest_info_array[index].min_push_bytes = 0;


}


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/*---------------------------------------------------------------------------*/
const char *MSCPP::HUB_FILTER::DestStateToString(_in_ DEST_STATE dest_state)
/*!<
  \Description: returns a string representation of the HUB_STATE
  \Parameters:
  \- dest_state: a DEST_STATE
  \Returns: a string matching the dest_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestStateToString");
    switch(dest_state)
    {
	case E_DEST_STATE_INVALID:
	    return "E_DEST_STATE_INVALID";
	case E_DEST_STATE_IDLE:
	    return "E_DEST_STATE_IDLE";
	case E_DEST_STATE_WAITING_RN:
	    return "E_DEST_STATE_WAITING_RN";
	case E_DEST_STATE_WAITING_DWR:
	    return "E_DEST_STATE_WAITING_DWR";
	case E_DEST_STATE_ERROR:
	    return "E_DEST_STATE_ERROR";
	case E_DEST_STATE_CANCELING:
	    return "E_DEST_STATE_CANCELING";
	case E_DEST_STATE_THRESHOLD_CROSSED_CANCELING:
		 return "E_DEST_STATE_THRESHOLD_CROSSED_CANCELING";
	case E_DEST_STATE_THRESHOLD_CROSSED_IDLE:
		 return "E_DEST_STATE_THRESHOLD_CROSSED_IDLE";
	case E_DEST_STATE_LAST:
	    return "E_DEST_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid DEST_STATE to print");
    return "Illegal DEST_STATE";
}


/*---------------------------------------------------------------------------*/
const char *MSCPP::HUB_FILTER::HubStateToString(_in_ HUB_STATE hub_state)
/*!<
  \Description: returns a string representation of the HUB_STATE
  \Parameters:
  \- hub_state: a HUB_STATE
  \Returns: a string matching the hub_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HubStateToString");
    switch(hub_state)
    {
	case E_HUB_STATE_INVALID:
	    return "E_HUB_STATE_INVALID";
	case E_HUB_STATE_IDLE:
	    return "E_HUB_STATE_IDLE";
	case E_HUB_STATE_SINGLE_DEST_WAITING_RN:
	    return "E_HUB_STATE_SINGLE_DEST_WAITING_RN";
	case E_HUB_STATE_SINGLE_DEST_WAITING_DWR:
		return "E_HUB_STATE_SINGLE_DEST_WAITING_DWR";
	case E_HUB_STATE_MULTIPLE_DEST_WAITING_RN:
	    return "E_HUB_STATE_MULTIPLE_DEST_WAITING_RN";
	case E_HUB_STATE_LAST:
	    return "E_HUB_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid HUB_STATE to print");
    return "Illegal HUB_STATE";
}

const char *MSCPP::HUB_FILTER::HubEventToString(_in_ HUB_EVENT_TAG hub_event_tag)
/*!<
  \Description: returns a string representation of the HUB_EVENT_TAG
  \Parameters:
  \- hub_event_tag: a HUB_EVENT_TAG
  \Returns: a string matching the hub_event_tag
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HubEventToString");

    switch(hub_event_tag)
    {
	case E_HUB_EVENT_TAG_INVALID:
	    return "E_HUB_EVENT_TAG_INVALID";
	case E_HUB_EVENT_TAG_DATA_WAS_READ:
	    return "E_HUB_EVENT_TAG_DATA_WAS_READ";
	case E_HUB_EVENT_TAG_READ_NEEDED:
	    return "E_HUB_EVENT_TAG_READ_NEEDED";
	case E_HUB_EVENT_TAG_CANCEL_READ_NEEDED:
	    return "E_HUB_EVENT_TAG_CANCEL_READ_NEEDED";
	case E_HUB_EVENT_TAG_DEST_COMMAND:
	    return "E_HUB_EVENT_TAG_DEST_COMMAND";
	case E_HUB_EVENT_TAG_LAST:
	    return "E_HUB_EVENT_TAG_LAST";
    }
    MS_ASSERT_ZERO("Invalid HUB_EVENT_TAG to print");
    return "Illegal HUB_EVENT_TAG";
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
