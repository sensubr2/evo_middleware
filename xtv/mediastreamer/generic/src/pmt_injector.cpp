/*****************************************************************************	\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*
   design remarks:
   Reasons for pmt_injector to be separated from the pre/next filters:
     1. this filter will be used in different horizontal client projects with 
		different filter chains (e.g. transcofing, DLNA).
     2. mix filter responsibilities 

   Resonse for the pmtinjector to be a filter and not an object
     as PAT/PMT need to be injected as part of the stream it is resonable to handle
	 it in the chain.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h> /* memset */
#include <stddef.h> /* for offsetof */
#include <sys/time.h> /* gettimeofday */ /* TODO: remove after the GetTime server is ready */

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_port.h"
#include "graphs.h"
#include "config_mgr.h"
}

#include "item.hpp"
#include "pmt_injector.hpp"
#include "ms_utils.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PMTINJECTOR_FILE_ID, "PMTINJECTOR_FILTER");

/*****************************************************************************\
  \Static Variables
\*****************************************************************************/

XBOOL   PMTINJECTOR_FILTER::UsePatPmt = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Internal private functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS PMTINJECTOR_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PMTINJECTOR_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("");
	/* new job */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CONFIGURE_PMT_INJECTOR,
				   E_MS_FILTER_TYPE_PMTINJECTOR,
				   HandleConfigurePmtInjectorJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_PMT_INJECTOR,
                                   E_MS_FILTER_TYPE_PMTINJECTOR,
                                   HandlePreparePmtInjectorJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_ACQUIRE_PAT_PMT_BUFFER,
				   E_MS_FILTER_TYPE_PMTINJECTOR,
				   HandleAcquirePatPmtBufferJob);
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD		
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_QUERY_DEST_REQUIREMENT_INFO,
                                   E_MS_FILTER_TYPE_PMTINJECTOR,
                                   HandleQueryDestRequirementInfoJob);
#endif
    ms_status = LoadConfiguration();
    
    return ms_status;
}

/*===========================================================================*/
void PMTINJECTOR_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS PMTINJECTOR_FILTER::DeclareMemory(int num_instances)
{
    return MS_STATUS_OK;
}

/*===========================================================================*/
PMTINJECTOR_FILTER::PMTINJECTOR_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("PMTINJECTOR_Construct");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* initialize fields */

    /* set pointer to item */
    m_p_item = p_item;

	m_p_attached_src = NULL;
    m_p_attached_dest = NULL;

    /* init base filter */
    m_type = E_MS_FILTER_TYPE_PMTINJECTOR;
    m_num_items = 0;

    /* set start state */
    m_state = E_PMTINJECTOR_FSM_STATE_INVALID;
    
    /* set default configuration */
    m_is_enable_pmt_insertion = false;
    m_is_enable_pmt_change = false;
   
    /* init pmt buffer params */
    memset(&m_pat_pmt_data_array, 0, sizeof(m_pat_pmt_data_array));
    m_pat_pmt_data_size = 0;
	/* we set alignment with max size and not the actual size, 
		as real size is set dynamicly on run time and might change on pmt change.
		note we need to consider dest aligment (E_SRC_CMD_READ_REQUERIMENT_INFO_TAG) */
    m_aligned_pat_pmt_data_size = MAX_PAT_PMT_LENGTH;
    
    memset(&m_stalled_rd, 0, sizeof(STALLED_RN_INFO));

    m_stalled_rd.data_buffer_size = MAX_SAVED_RN_DATA_LENGTH;
    m_stalled_rd.p_copied_data_buffer = &m_copied_read_needed_data_array[0];
    m_is_intermediate_buffer_set = false;
}

/*===========================================================================*/
PMTINJECTOR_FILTER::~PMTINJECTOR_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("PMTINJECTOR_Destruct");
    XDEBUG_TRACE3_1("this= %#x\n", this);
}

/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::AttachFilter(_in_ ITEM        *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void                *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item, E_ATTACH_SOURCE_PUSH,
		    (MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item, this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item, E_ATTACH_DEST_PUSH,
		    (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    p_other_src_push->AttachDest(p_item, this);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::DetachFilter(_in_ ITEM                *p_item,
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
	    MS_ASSERT_ZERO("asfasfasfe");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleConfigurePmtInjectorJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)

/*!<
  \Description: Handles the MS_JOB_ID_CONFIGURE_PMT_INJECTOR job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleConfigurePmtInjectorJob");
    PMTINJECTOR_FILTER *p_pmt_injector = (PMTINJECTOR_FILTER*)p_user_data;

	MS_ASSERT(job_id == MS_JOB_ID_CONFIGURE_PMT_INJECTOR);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
		p_pmt_injector->ConfigPmtInjector();
		p_pmt_injector->m_p_item->JobDone(
		MS_JOB_ID_CONFIGURE_PMT_INJECTOR,
		MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("MS_JOB_ID_CONFIGURE_PMT_INJECTOR does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandlePreparePmtInjectorJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)

/*!<
  \Description: Handles the MS_JOB_ID_PREPARE_PMT_INJECTOR job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePreparePmtInjectorJob");
    PMTINJECTOR_FILTER *p_pmt_injector = (PMTINJECTOR_FILTER*)p_user_data;
    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_PMT_INJECTOR);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_pmt_injector->PreparePatPmtData();  
	    p_pmt_injector->m_p_item->JobDone(
		MS_JOB_ID_PREPARE_PMT_INJECTOR,
		MS_STATUS_OK);
	    break;
	    
	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("MS_JOB_ID_PREPARE_PMT_INJECTOR does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}
#ifdef ENABLE_CONTENT_STREAMING_PASSTHROUGH_CD
/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleQueryDestRequirementInfoJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_QUERY_DEST_REQUIREMENT_INFO
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_QUERY_DEST_REQUIREMENT_INFO
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleQueryDestRequirementInfoJob");

    PMTINJECTOR_FILTER *p_pmt_injector = (PMTINJECTOR_FILTER*)p_user_data;
    DEST_QUERY dest_query;
    unsigned int     remainder;
    unsigned int     required_quantum_size;
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(job_id == MS_JOB_ID_QUERY_DEST_REQUIREMENT_INFO);

    switch (operation)
    {
		case E_JOB_OPERATION_DO:
	    /* get the destination required alignment */
	    memset(&dest_query, 0, sizeof(DEST_QUERY));
	    dest_query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;
	    p_pmt_injector->m_p_attached_dest->QueryProp(p_pmt_injector, &dest_query);

	    if((dest_query.data.read_requirements_data.alignment_bytes == 0u) &&
	       (dest_query.data.read_requirements_data.quantum_size_bytes == 0u))
	    {
		/* make sure we are calculating the dest alignment only after
		   it was updated in dest. (e.g. in open recording file callback) */
		MS_ASSERT_ZERO("alignment and quantum size of src weren't set");
	    }

	    /*
	       since the destination also needs to receive whole packets
	       the required alignment for each push is actually the lcm of the
	       required alignment in bytes and the packet size in bytes
	    */
	   
		required_quantum_size = MSUTILS::Lcm((unsigned int)dest_query.data.read_requirements_data.quantum_size_bytes, MPEG_PACKET_SIZE);
		remainder = p_pmt_injector->m_aligned_pat_pmt_data_size % required_quantum_size;
		if (remainder != 0)
		{
			XDEBUG_WARN1_2("Dest filter alignment is more strict. dest alignment is %d while pmt injector alignment is %d. update alignment",
				   required_quantum_size, p_pmt_injector->m_aligned_pat_pmt_data_size);
			p_pmt_injector->m_aligned_pat_pmt_data_size += (required_quantum_size - remainder); /* round up*/
		} /* else - use the initial value of m_aligned_pat_pmt_data_size (set on Ctor) */
		
		p_pmt_injector->m_p_item->JobDone(job_id,
						 ms_status);
	    break;
		case E_JOB_OPERATION_UNDO:
		    MS_ASSERT_ZERO("MS_JOB_ID_QUERY_DEST_REQUIERMENT_INFO does not need to undo");
		    break;
		case E_JOB_OPERATION_INVALID:
		case E_JOB_OPERATION_LAST:
		    MS_ASSERT_ZERO("Invalid type of operation");
		    break;
    	}
}
#endif
#undef STAT
#define  STAT Static
/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleAcquirePatPmtBufferJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)

/*!<
  \Description: Handles the MS_JOB_ID_ACQUIRE_PAT_PMT_BUFFER job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAcquirePatPmtBufferJob");
    PMTINJECTOR_FILTER *p_pmt_injector = (PMTINJECTOR_FILTER*)p_user_data;
    ITEM_VARIABLE               item_var;
	DEST_QUERY                  intermediate_buffer_params;
    MS_ASSERT(job_id == MS_JOB_ID_ACQUIRE_PAT_PMT_BUFFER);

    switch (operation)
    {
    case E_JOB_OPERATION_DO:
        memset(&intermediate_buffer_params, 0, sizeof(DEST_QUERY));
        intermediate_buffer_params.tag = E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS;
        p_pmt_injector->m_p_attached_dest->QueryProp(p_pmt_injector, &intermediate_buffer_params);
        MS_ASSERT(    (intermediate_buffer_params.data.buffer_params.buffer_size != 0)
                   && (intermediate_buffer_params.data.buffer_params.p_buffer != NULL));
        p_pmt_injector->m_is_intermediate_buffer_set = true;
        p_pmt_injector->m_stalled_rd.data_buffer_size = intermediate_buffer_params.data.buffer_params.buffer_size;
        p_pmt_injector->m_stalled_rd.p_copied_data_buffer = intermediate_buffer_params.data.buffer_params.p_buffer;

        XDEBUG_TRACE1_2("got PAT PMT buffer, size=%d, p_buffer=%#x",
            intermediate_buffer_params.data.buffer_params.buffer_size,
            intermediate_buffer_params.data.buffer_params.p_buffer);

        p_pmt_injector->m_p_item->JobDone(
        MS_JOB_ID_ACQUIRE_PAT_PMT_BUFFER,
        MS_STATUS_OK);
        break;
	    
    case E_JOB_OPERATION_UNDO:
        MS_ASSERT_ZERO("MS_JOB_ID_ACQUIRE_PAT_PMT_BUFFER does not need to undo");
        break;
    case E_JOB_OPERATION_INVALID:
    case E_JOB_OPERATION_LAST:
        MS_ASSERT_ZERO("Invalid type of operation");
        break;
    }
}
#undef STAT
#define  STAT

/*---------------------------------------------------------------------------*/

MS_FILTER* PMTINJECTOR_FILTER::GetSource(_in_ ITEM         *p_item)
{
    if (m_p_attached_src == XNULL)
    {
	return (MS_FILTER*)XNULL;
    }
    
    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER* PMTINJECTOR_FILTER::GetDest(ITEM         *p_item)
{
    if (m_p_attached_dest == XNULL)
    {
	return (MS_FILTER*)XNULL;
    }
    
    return m_p_attached_dest->DestPushCast2Filter();
}

/***************************************************************************** \
  \SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::AttachDest(_in_ ITEM     *p_item,
			       _in_ MS_DEST_PUSH *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER* PMTINJECTOR_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::Command(_in_ MS_DEST_PUSH *p_caller,
			    _in_ const SRC_CMD *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    unsigned int     remainder;
    unsigned int     required_quantum_size;
    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));
    
	/* calc the data size we need to insert while considering dest required alignment */
    if (E_SRC_CMD_READ_REQUERIMENT_INFO_TAG == p_command->tag)
    {
        if(m_is_intermediate_buffer_set == true)
        {
            m_aligned_pat_pmt_data_size = m_stalled_rd.data_buffer_size;
            /* If intermediate buffer has been set, it couldn't be expanded
               just raise an assert if it's not aligned to required quantum*/
            required_quantum_size = MSUTILS::Lcm(p_command->data.read_requirements_info.quantum_size_bytes, MPEG_PACKET_SIZE);
            MS_ASSERT((m_stalled_rd.data_buffer_size % required_quantum_size) == 0);
        }
        else
        {
	required_quantum_size = MSUTILS::Lcm(p_command->data.read_requirements_info.quantum_size_bytes, MPEG_PACKET_SIZE);
	remainder = m_aligned_pat_pmt_data_size % required_quantum_size;
	if (remainder != 0)
	{
		XDEBUG_WARN1_2("Dest filter alignment is more strict. dest alignment is %d while pmt injector alignment is %d. update alignment", 
			   required_quantum_size, m_aligned_pat_pmt_data_size);
		m_aligned_pat_pmt_data_size += (required_quantum_size - remainder); /* round up*/
	} /* else - use the initial value of m_aligned_pat_pmt_data_size (set on Ctor) */
        }
	XDEBUG_TRACE1_1("m_aligned_pat_pmt_data_size is %d", m_aligned_pat_pmt_data_size);
    }
    else if (E_SRC_CMD_RANGE_INFO == p_command->tag)
    {
	XDEBUG_TRACE1_0("new request on persistent connection, prepare pat and pmt information");
	PreparePatPmtData();
    }
    m_p_attached_src->Command(this, p_command);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
				   _in_ SRC_PUSH_QUERY    *p_query)
{
    m_p_attached_src->QueryProp(this, p_query);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::SetThreshold(_in_ MS_DEST_PUSH 	*p_caller,
				      _in_ XULONG 		 size)
{
    m_p_attached_src->SetThreshold(this, size);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH 				*p_caller,
    _in_ MS_STATUS     				 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
{
    PMTINJECTOR_FSM_EVENT event;
    
    /* fire a data was read event to the fsm */
    event.type = E_PMTINJECTOR_FSM_EVENT_TYPE_DATA_WAS_READ;
    event.ms_status = ms_status;
    event.data.p_data_was_read_info = p_info;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::EmptyBuffersDone(
    _in_ MS_DEST_PUSH 	*p_caller,
    _in_ MS_STATUS  	 ms_status)
{
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/***************************************************************************** \
  \DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::AttachSource(ITEM  *p_item,
				    MS_SRC_PUSH    *p_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_0("");

    /* make sure no filter is currently attached */
    MS_ASSERT(m_p_attached_src == 0);
    
    m_p_attached_src = p_src;
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::DetachSource(ITEM    *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER* PMTINJECTOR_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::Command(MS_SRC_PUSH  *p_caller,
				 const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");
    
    XDEBUG_TRACE3_0("");
    
    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));
    
    /* forward command */
    m_p_attached_dest->Command(this, p_command);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::QueryProp(MS_SRC_PUSH     *p_caller,
				DEST_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");
    XDEBUG_TRACE3_0("");
    /* TODO: implement */
    
    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));
    
    /* forward the query */
    m_p_attached_dest->QueryProp(this, p_query);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::ReadNeeded(
    MS_SRC_PUSH  			*p_caller,
    const DEST_PUSH_READ_NEEDED_INFO 	*p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");
    
    PMTINJECTOR_FSM_EVENT event;

    XDEBUG_TRACE3_7("first packet (%d,%d) start time (%d,%d) "
		    "end time (%d,%d), num bytes %d",
		    XI64Hi(&p_info->header.first_packet_number),
		    XI64Low(&p_info->header.first_packet_number),
		    XI64Hi(&p_info->header.first_packet_time_stamp),
		    XI64Low(&p_info->header.first_packet_time_stamp),
		    XI64Hi(&p_info->header.last_packet_time_stamp),
		    XI64Low(&p_info->header.last_packet_time_stamp),
		    DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));

    /* fire the read needed event to the fsm */
    event.type = E_PMTINJECTOR_FSM_EVENT_TYPE_READ_NEEDED;
    event.data.p_read_needed_info = p_info;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    PMTINJECTOR_FSM_EVENT event;

    /* fire the cancel read needed event to the fsm */
    event.type = E_PMTINJECTOR_FSM_EVENT_TYPE_CANCEL_READ_NEEDED;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    /* forward request to empty buffers */
    m_p_attached_dest->EmptyBuffers(this);
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::UpdatePatPmtData(const char *p_pat_section, XULONG pat_section_size,
			const char *p_pmt_section, XULONG pmt_section_size)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdatePatPmtData");
    PMTINJECTOR_FSM_EVENT	event;
    MSUTILS::PAT_PMT_INFO	pmt_info;


    pmt_info.p_pat_section = p_pat_section;
    pmt_info.pat_section_size = pat_section_size;
    pmt_info.p_pmt_section = p_pmt_section;
    pmt_info.pmt_section_size = pmt_section_size;
    
    XDEBUG_TRACE1_4("pat(buff= %p, size=%d) , pmt(buff= %p, size=%d)", p_pat_section, pat_section_size, p_pmt_section, pmt_section_size);
    
    event.type = E_PMTINJECTOR_FSM_EVENT_TYPE_UPDATE_PMT_DATA;
    event.data.p_pmt_info = &pmt_info;
    
    Fsm(event);
	
    return;
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::PreparePatPmtData()
{
    PMTINJECTOR_FSM_EVENT event;
    
    event.type = E_PMTINJECTOR_FSM_EVENT_TYPE_PREPARE_PMT_DATA;

    Fsm(event);
    
    return;
}

/*****************************************************************************\
  \private internal functions implementation
\*****************************************************************************/


/*===========================================================================*/
/* FSM */
/*===========================================================================*/

/** 
 * @brief FSM of the pmt injector filter
 * @pre 
 * 
 * @param event the event that occured
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void PMTINJECTOR_FILTER::Fsm(_in_ PMTINJECTOR_FSM_EVENT event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE2_4("IN this= %#x received event %s at state %s at time %d",
		    this,PmtInjectorFsmEventToString(event.type),
		    PmtInjectorFsmStateToString(m_state),
		    MS_PORT_GetTimeInMilli());

    MS_ASSERT((event.type >= E_PMTINJECTOR_FSM_EVENT_TYPE_INVALID) &&
		  (event.type <= E_PMTINJECTOR_FSM_EVENT_TYPE_LAST));
    switch (event.type)
    {
	case E_PMTINJECTOR_FSM_EVENT_TYPE_UPDATE_PMT_DATA:
	    HandleEventUpdatePatPmtData(event.data.p_pmt_info);
	    break;
	case E_PMTINJECTOR_FSM_EVENT_TYPE_PREPARE_PMT_DATA:
	    HandleEventPreparePatPmtData();
	    break;
        case E_PMTINJECTOR_FSM_EVENT_TYPE_READ_NEEDED:
            HandleEventReadNeeded(event.data.p_read_needed_info);
            break;
	case E_PMTINJECTOR_FSM_EVENT_TYPE_DATA_WAS_READ:
	    HandleEventDataWasRead(event.ms_status,
				   event.data.p_data_was_read_info);
	    break;
	case E_PMTINJECTOR_FSM_EVENT_TYPE_CANCEL_READ_NEEDED:
	    HandleEventCancelReadNeeded();
	    break;    
        case E_PMTINJECTOR_FSM_EVENT_TYPE_INVALID:
	case E_PMTINJECTOR_FSM_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event");
            /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::SetState(
    PMTINJECTOR_FSM_STATE new_state)
/*!<
  \Description: Changes state in the fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");
    
    XDEBUG_TRACE1_3("Changing state from %s to %s at time %d",
                    PmtInjectorFsmStateToString(m_state),
                    PmtInjectorFsmStateToString(new_state),
		    MS_PORT_GetTimeInMilli());
    m_state = new_state;
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleEventReadNeeded(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
/*!<
  \Description:
  \Parameters:
  \- p_read_needed_info : info describing pushed data.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventReadNeeded");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    MS_STATUS			ms_status;
    XDEBUG_TRACE2_0("IN");
    
    MS_ASSERT((m_state >= E_PMTINJECTOR_FSM_STATE_INVALID) &&
		  (m_state <= E_PMTINJECTOR_FSM_STATE_LAST));
    
    switch (m_state)
    {
	case E_PMTINJECTOR_FSM_STATE_PASS_THROUGH:
	    m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
	    break;
	    
	case E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA:
	    if ((m_aligned_pat_pmt_data_size > p_read_needed_info->header.num_bytes)
		&&(p_read_needed_info->header.num_bytes_aux == 0))
	    {
		XDEBUG_TRACE2_0("there is no enoght buffer to insert pat pmt data, issue DWR 0 so buffer will increase");
		data_was_read_info.bytes_read = 0;
		data_was_read_info.processing_done = XTRUE;	    
		m_p_attached_src->DataWasRead(this, MS_STATUS_OK, &data_was_read_info);
	    }
	    else
	    {
	    SetState(E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA);
	    ms_status = StallReadNeededAndInsertPatPmtdata(p_read_needed_info);
	    if (MS_STATUS_OK != ms_status)
	    {
		XDEBUG_ERR1_0("fail to issue RN with PMT data");
		    SetState(E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA); 
		data_was_read_info.bytes_read = 0;
		data_was_read_info.processing_done = XTRUE;	    
		m_p_attached_src->DataWasRead(this, ms_status, &data_was_read_info);
		}
	    }
	    break;
	case E_PMTINJECTOR_FSM_STATE_INVALID:
	case E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT:
	case E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA:
	case E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA:
	case E_PMTINJECTOR_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleEventDataWasRead(
    _in_ MS_STATUS          			 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info)
/*!<
  \Description:
  \Parameters:
  \- ms_status : status of the data that was read.
  \- p_data_was_read_info : info describing data that was read..
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventDataWasRead");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    /* When we are passing error status DWR info may be NULL */
    if (NULL != p_data_was_read_info)
      {
	XDEBUG_TRACE2_2("bytes_read %d, processing_done %s",
			p_data_was_read_info->bytes_read,
			XBOOL_TO_STRING(p_data_was_read_info->processing_done));
      }
    
    MS_ASSERT((m_state >= E_PMTINJECTOR_FSM_STATE_INVALID) &&
	      (m_state <= E_PMTINJECTOR_FSM_STATE_LAST));
    
    switch (m_state)
    {
	case E_PMTINJECTOR_FSM_STATE_PASS_THROUGH:
	case E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA:
	    
	    m_p_attached_src->DataWasRead(this,
					  ms_status,
					  p_data_was_read_info);
	    break;
	    
 	case E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA:

	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_ERR1_1("fail to insert PMT data: ms_status = %s", MS_COMMON::StatusToString(ms_status));
		SetState(E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA);
		m_p_attached_src->DataWasRead(this, ms_status, p_data_was_read_info);
	    }
	    else if (p_data_was_read_info->bytes_read != m_aligned_pat_pmt_data_size)  /* assuming all data should be insert in one RN */
	    {
		XDEBUG_WARN1_3("PMT data was partial inserted: processing_done = %d, bytes_read = %d, m_aligned_pat_pmt_data_size = %d. issue back DWR 0",
			       p_data_was_read_info->processing_done, p_data_was_read_info->bytes_read, m_aligned_pat_pmt_data_size);
		SetState(E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA);  
		data_was_read_info.bytes_read = 0;
		data_was_read_info.processing_done = XTRUE;	    
		m_p_attached_src->DataWasRead(this, ms_status, &data_was_read_info);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("inserting of PMT data completed, call RN with the stalled data");
		SetState(E_PMTINJECTOR_FSM_STATE_PASS_THROUGH);
		memcpy(m_stalled_rd.info.header.p_src, m_stalled_rd.p_copied_data_buffer,
		       m_stalled_rd.copied_data_size);
		m_p_attached_dest->ReadNeeded(this, &m_stalled_rd.info);
		/* clead stall data, but don't lose the ptr to the buffer to copy the data to or it's length  */
		memset(&m_stalled_rd, 0, sizeof(STALLED_RN_INFO));

		/* Don't reset the data m_stalled_rd.data_buffer_size if we are using the intermediate buffer. 
		   This is because this value will be set when we acquired the intermediate buffer which is a prepare activity 
		   not a run time activity. 
		   NOTE: This is the case for transcoding to disk. In transcoding to network, there is no intermediate buffer. */
		if(m_is_intermediate_buffer_set == false)
		{
			m_stalled_rd.data_buffer_size = MAX_SAVED_RN_DATA_LENGTH;
		}
		m_stalled_rd.p_copied_data_buffer = &m_copied_read_needed_data_array[0];

	    }	    
	    break;
	    
	case E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA: 
	    /* in case streaming will resume - PAT and PMT should be Prepared to be inserted */
	    SetState(E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA); 
	    
	    data_was_read_info.bytes_read      = 0;
	    data_was_read_info.processing_done = XTRUE;
	    m_p_attached_src->DataWasRead(this,
					  MS_STATUS_OK,
					  &data_was_read_info);
	    break;

	case E_PMTINJECTOR_FSM_STATE_INVALID:
	case E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT:
	case E_PMTINJECTOR_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleEventCancelReadNeeded()
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventCancelReadNeeded");
    XDEBUG_TRACE2_0("");

    MS_ASSERT((m_state >= E_PMTINJECTOR_FSM_STATE_INVALID) &&
	      (m_state <= E_PMTINJECTOR_FSM_STATE_LAST));
    
    switch (m_state)
    {
	case E_PMTINJECTOR_FSM_STATE_PASS_THROUGH:	   
	    /* in case streaming will resume - PAT and PMT should be Prepare to be inserted */
	    if (m_is_enable_pmt_insertion == true)
	    {
		SetState(E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA);  
	    }
	    m_p_attached_dest->CancelReadNeeded(this);
	    break;
	    
	case E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA:
	SetState(E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA);
	m_p_attached_dest->CancelReadNeeded(this);
	break;
	
	case E_PMTINJECTOR_FSM_STATE_INVALID:
	case E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT:
	case E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA:
	case E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA:
	case E_PMTINJECTOR_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleEventUpdatePatPmtData(_in_ const MSUTILS::PAT_PMT_INFO *p_pmt_info)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventUpdatePatPmtData");   
    XDEBUG_TRACE2_0("IN");

    MS_ASSERT((m_state >= E_PMTINJECTOR_FSM_STATE_INVALID) &&
	      (m_state <= E_PMTINJECTOR_FSM_STATE_LAST));
    
    if (m_is_enable_pmt_insertion == false)
    {
	XDEBUG_TRACE1_0("pmt insertion is not enabled. do nothing");
	return;
    } 
    
    switch (m_state)
    {
	case E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT:
	    GenerateNewPatPmtPackets(p_pmt_info);
		break;
		
	case E_PMTINJECTOR_FSM_STATE_PASS_THROUGH:
	case E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA:
	    if (m_is_enable_pmt_change == false)
	    {
		MS_ASSERT_ZERO("pmt change is not enabled. do nothing");
		return;
	    }
	    GenerateNewPatPmtPackets(p_pmt_info);
	    break;
	    
	case E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA:
	    MS_ASSERT_ZERO("handling new psi object while waiting DWR_FOR_PMT_DATA isn't supported yet");
	    break;
	    
	case E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA:
	case E_PMTINJECTOR_FSM_STATE_INVALID:
	case E_PMTINJECTOR_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::HandleEventPreparePatPmtData()
/*!<
  \Description: expected to be called on speed/position change, when pmt data already exist
				and streaming is halted
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventPreparePatPmtData");
    
    XDEBUG_TRACE1_0("IN");

    MS_ASSERT((m_state >= E_PMTINJECTOR_FSM_STATE_INVALID) &&
	      (m_state <= E_PMTINJECTOR_FSM_STATE_LAST));
    
    if (m_is_enable_pmt_insertion == false)
    {
	XDEBUG_TRACE1_0("pmt insertion is not enabled. do nothing");
	return;
    }
    
    switch (m_state)
    {
	case E_PMTINJECTOR_FSM_STATE_PASS_THROUGH:
	case E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA:
	    SetState(E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA);  
	    break;
		
	case E_PMTINJECTOR_FSM_STATE_INVALID:
	case E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT:
	case E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA:
	case E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA:  
	case E_PMTINJECTOR_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state. Pmt injector is not prepared to insert PAT/PMT information");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::ConfigPmtInjector()
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigPmtInjector");
    ITEM_VARIABLE 		item_var;
    ITEM_VARIABLE 		item_var_for_pmt_injection_check;

    XDEBUG_TRACE3_0("IN");
    if (m_state == E_PMTINJECTOR_FSM_STATE_INVALID)
    {
		m_p_item->GetVariable(
			E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT,
			&item_var);

		/*for transcoding to disk this variable will be set and "is horizontal client" variable will not be set */
		m_p_item->GetVariable(
			E_ITEM_VAR_TYPE_IS_PMT_INJECTION_REQUIRED,
			&item_var_for_pmt_injection_check);

		if (((item_var.u.is_horizontal_client.value == true)  ||
			 (item_var_for_pmt_injection_check.u.is_pmt_injection_required.value == true)) 
			&& (UsePatPmt == XTRUE))
		{
			XDEBUG_TRACE1_0("using pat and pmt");

			m_is_enable_pmt_insertion = true;
			m_is_enable_pmt_change = false;
			m_state = E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT;
		} 
		else
		{
			/* default values */
			XDEBUG_TRACE1_0("not using pat and pmt");
			m_is_enable_pmt_insertion = false;
			m_is_enable_pmt_change = false;
			m_state = E_PMTINJECTOR_FSM_STATE_PASS_THROUGH;
		}
    }
    else
    {
	MS_ASSERT_ZERO("try to config filter at unexpected state. do nothing");
    }
    XDEBUG_TRACE1_3("config PMTINJECTOR_FILTER: state = %d, m_is_enable_pmt_insertion = %d, m_is_enable_pmt_change = %d", 
		    m_state, m_is_enable_pmt_insertion, m_is_enable_pmt_change);
}


/*---------------------------------------------------------------------------*/
void PMTINJECTOR_FILTER::GenerateNewPatPmtPackets(_in_ const MSUTILS::PAT_PMT_INFO *p_pmt_info)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GenerateNewPatPmtPackets");
    XDEBUG_TRACE1_0("In");
    MS_STATUS ms_status;

    m_pat_pmt_data_size = MAX_PAT_PMT_LENGTH;
    /* update the return value from UpdatePatPmtData API */ 
    ms_status = MSUTILS::GeneratePatPmtPackets(p_pmt_info, m_pat_pmt_data_array, &m_pat_pmt_data_size);
    if ( MS_STATUS_OK == ms_status)
    {
        SetState(E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA); 
    }
    else
    {
	XDEBUG_ERR1_1("failed to Generate pat and pmt packets (ms_status = %d)", MS_COMMON::StatusToString(ms_status));
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS PMTINJECTOR_FILTER::StallReadNeededAndInsertPatPmtdata(
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    MS_STATUS				ms_status = MS_STATUS_ERROR;
    DEST_PUSH_READ_NEEDED_INFO		pmt_read_needed_info;
    XDEBUG_DEFINE_FUNC_INFO("StallReadNeededAndInsertPatPmtdata");

    XDEBUG_TRACE1_0("stall RN data and insert the PMT packets");
    
    /* update stalled RN struct */
    m_stalled_rd.info = *p_read_needed_info;
    /* we copy some of the RN data as we use the same buffer for inserting the pat/pmt packets */
	if(m_is_intermediate_buffer_set == true)
    {
		MS_XERR_AB(m_aligned_pat_pmt_data_size <= m_stalled_rd.data_buffer_size);
	}
	else
	{
		MS_XERR_AB(m_aligned_pat_pmt_data_size <= MAX_SAVED_RN_DATA_LENGTH);  /* m_stalled_rd.copied_data_array buff is big enough */
	}
    MS_XERR_AB(m_aligned_pat_pmt_data_size <= p_read_needed_info->header.num_bytes); /* header.p_src buff is big enough */

    memcpy(m_stalled_rd.p_copied_data_buffer, p_read_needed_info->header.p_src, m_aligned_pat_pmt_data_size);
    m_stalled_rd.copied_data_size = m_aligned_pat_pmt_data_size;
    
    /* build READ_NEEDED_INFO for the pat pmt data */ 
    memset(&pmt_read_needed_info, 0, sizeof(DEST_PUSH_READ_NEEDED_INFO));
    /* we set RN buffer with pat pmt data */
    MS_XERR_AB(m_pat_pmt_data_size > 0); 
    MS_XERR_AB(m_pat_pmt_data_size <= MAX_PAT_PMT_LENGTH); 
    MS_XERR_AB(m_pat_pmt_data_size <= m_aligned_pat_pmt_data_size);
    MS_XERR_AB(m_pat_pmt_data_size % MPEG_PACKET_SIZE == 0);
    /* set null packtes according to aligned size */ 
    MSUTILS::PadBufferWithNullPackets(p_read_needed_info->header.p_src, MPEG_PACKET_SIZE, m_aligned_pat_pmt_data_size, false);  
    /* set pat pmt data */ 
    memcpy(p_read_needed_info->header.p_src, &m_pat_pmt_data_array[0], m_pat_pmt_data_size); 
    
    pmt_read_needed_info.header.p_src = p_read_needed_info->header.p_src;       
    pmt_read_needed_info.header.num_bytes = m_aligned_pat_pmt_data_size;
    pmt_read_needed_info.header.p_src_aux     	      = 0;
    pmt_read_needed_info.header.num_bytes_aux 	      = 0;
    pmt_read_needed_info.header.packet_bytes_data =
	pmt_read_needed_info.header.num_bytes + pmt_read_needed_info.header.num_bytes_aux; 
    pmt_read_needed_info.header.first_packet_number = p_read_needed_info->header.first_packet_number;
    pmt_read_needed_info.header.is_begin_of_file = XFALSE;
    pmt_read_needed_info.should_consume_all_data = XTRUE;
    pmt_read_needed_info.header.garbage_bytes_before = 0; /* ? */
    pmt_read_needed_info.header.garbage_bytes_after = 0;
    pmt_read_needed_info.header.offset_into_first_packet = 0;
    /* marking first/last packet time stamp as not supported */
    XI64Set(&pmt_read_needed_info.header.first_packet_time_stamp,
	    &ms_minus_one64);
    XI64Set(&pmt_read_needed_info.header.last_packet_time_stamp,
            &ms_minus_one64);   
    
    pmt_read_needed_info.header.is_end_of_reverse_block = XFALSE;
    pmt_read_needed_info.header.is_end_of_key_frame = XFALSE;
    pmt_read_needed_info.header.is_discontinuity = XFALSE;
    pmt_read_needed_info.header.is_end_of_file = XFALSE;

	XI64Set(&pmt_read_needed_info.header.encoded_PTS, &ms_invalid_pts);
	XI64Set(&pmt_read_needed_info.header.decoded_PTS, &ms_invalid_pts);

    m_p_attached_dest->ReadNeeded(this, &pmt_read_needed_info);     
    ms_status = MS_STATUS_OK;
    
XDEBUG_EXIT_POINT:
    return ms_status;
}


/*---------------------------------------------------------------------------*/
MS_STATUS PMTINJECTOR_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("LoadConfiguration");
    
    MS_STATUS ms_status;

    ms_status = CONFIG_MGR_GetValueBool(
	"UsePatPmt",
	&UsePatPmt);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("Use pat and pmt ( UsePatPmt ) = %s",(UsePatPmt?"true":"false"));

XDEBUG_EXIT_POINT:
    return ms_status;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *PMTINJECTOR_FILTER::PmtInjectorFsmEventToString(_in_ PMTINJECTOR_FSM_EVENT_TYPE pmt_injector_fsm_event_type)
/*!<
  \Description: returns a string representation of a PMTINJECTOR_FSM_EVENT_TYPE
  \Parameters:
  \- PMTINJECTOR_FSM_EVENT_type : a PMTINJECTOR_FSM_EVENT_TYPE
  \Returns: a string matching the PMTINJECTOR_FSM_EVENT_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PmtInjectorFsmEventToString");
    
    switch(pmt_injector_fsm_event_type)
    {
	case E_PMTINJECTOR_FSM_EVENT_TYPE_INVALID:
	    return "E_PMTINJECTOR_FSM_EVENT_TYPE_INVALID";
	case E_PMTINJECTOR_FSM_EVENT_TYPE_UPDATE_PMT_DATA:
	    return "E_PMTINJECTOR_FSM_EVENT_TYPE_UPDATE_PMT_DATA";
	case E_PMTINJECTOR_FSM_EVENT_TYPE_PREPARE_PMT_DATA:
	    return "E_PMTINJECTOR_FSM_EVENT_TYPE_PREPARE_PMT_DATA";
        case E_PMTINJECTOR_FSM_EVENT_TYPE_READ_NEEDED:
            return "E_PMTINJECTOR_FSM_EVENT_TYPE_READ_NEEDED";
        case E_PMTINJECTOR_FSM_EVENT_TYPE_DATA_WAS_READ:
            return "E_PMTINJECTOR_FSM_EVENT_TYPE_DATA_WAS_READ";
	case E_PMTINJECTOR_FSM_EVENT_TYPE_CANCEL_READ_NEEDED:
	    return "E_PMTINJECTOR_FSM_EVENT_TYPE_CANCEL_READ_NEEDED";
        case E_PMTINJECTOR_FSM_EVENT_TYPE_LAST:
            return "E_PMTINJECTOR_FSM_EVENT_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid PMTINJECTOR_FSM_EVENT_TYPE to print");
    return "Illegal PMTINJECTOR_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *PMTINJECTOR_FILTER::PmtInjectorFsmStateToString(_in_ PMTINJECTOR_FSM_STATE pmt_injector_fsm_state)
/*!<
  \Description: returns a string representation of a PMTINJECTOR_FSM_STATE
  \Parameters:
  \- pmtinjector_fsm_state : a PMTINJECTOR_FSM_STATE
  \Returns: a string matching the pmtinjector_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PmtInjectorFsmStateToString");
    switch(pmt_injector_fsm_state)
    {
	case E_PMTINJECTOR_FSM_STATE_INVALID:
	    return "E_PMTINJECTOR_FSM_STATE_INVALID";
	case E_PMTINJECTOR_FSM_STATE_PASS_THROUGH:
	    return "E_PMTINJECTOR_FSM_STATE_PASS_THROUGH";
        case E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT:
            return "E_PMTINJECTOR_FSM_STATE_WAIT_PAT_PMT";
        case E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA:
            return "E_PMTINJECTOR_FSM_STATE_WAIT_RN_BEFORE_INSERTING_PMT_DATA";
        case E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA:
            return "E_PMTINJECTOR_FSM_STATE_WAIT_DWR_FOR_PMT_DATA";
	case E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA:
	    return "E_PMTINJECTOR_FSM_STATE_CANCELLING_RN_OF_PMT_DATA";
        case E_PMTINJECTOR_FSM_STATE_LAST:
            return "E_PMTINJECTOR_FSM_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid PMTINJECTOR_FSM_STATE to print");
    return "Illegal PMTINJECTOR_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
