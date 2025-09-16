/*
   Copyright (c) NDS Limited 2013
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/** @addtogroup PULL_PSI_FILTER PULL_PSI_FILTER
 * @{
 */
/**
 *
 * @file   pull_psi.hpp
 * @author Uri Faynberg
 * @date   Thu Apr 04 17:30:00 2013
 *
 * @brief  PULL_PSI_FILTER filter header file.
 This filter is in charge of:
 1. Wait for the the first read data to arrive, and notify
 2. Parse PAT/PMT data and raise the PSI object
 3. From this point - do nothing, passing the requests transparently
 *
 */



/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

extern "C" {
#include "graphs.h"
#include "vqe.h"
} /* extern "C" */

#include "item.hpp"
#include "pull_psi.hpp"
#include "ms_common.hpp"


using namespace MSCPP;


/*****************************************************************************\
\Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PULL_PSI_FILE_ID, "PULL_PSI");

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
  \class static members
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PULL_PSI_FILTER::MS_PSI_PARSER::MS_PSI_PARSER()
    :m_pat_ready(false)
    ,m_pmt_ready(false)
    ,m_ecm_ready(false)
    ,m_pmt_pid(0)
{}

/*===========================================================================*/
void PULL_PSI_FILTER::MS_PSI_PARSER::Reset()
{
    /* reset the flags: */
    m_pat_ready = false;
    m_pmt_ready = false;
    m_ecm_ready = false;
}

/*===========================================================================*/
PULL_PSI_FILTER::MS_PSI_PARSER::PSI_STATUS PULL_PSI_FILTER::PULL_PSI_FILTER::MS_PSI_PARSER::Parse(const DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PSI_PARSER::Parse");
    XDEBUG_TRACE1_0("in");

    size_t remainder   = 0;    /* count the remaining bytes to parse */
    const char *p_data = NULL; /* current data position */
    PSI_STATUS psi_status = CheckComplete(); /* current status of parsed info */

    /* check if parsing is still needed */
    if (PSI_STATUS_COMPLETE != psi_status)
    {
	/* may we dereference the ptr */
	MS_XERR_AB(NULL != p_header);

	XDEBUG_TRACE1_1("p_header %s", MSUTILS::HeaderToString(p_header));

	/* init to total bytes count */
	remainder = p_header->num_bytes + p_header->num_bytes_aux;

	/* set ptr to the beginning of data */
	p_data    = p_header->p_src;

	psi_status = PSI_STATUS_ERROR;

	/* data must be multiple of TS packet size */
	MS_XERR_AB((remainder % ts_packet_size) == 0);
	
	while((PSI_STATUS_COMPLETE != psi_status)
	      && (0 < remainder))
	{
	    /* switch to aux if reached */
	    if (remainder == p_header->num_bytes_aux)
	    {
		p_data = p_header->p_src_aux;
	    }
	    
	    ParseTsPacket(p_data);

	    /* move to next packet */
	    p_data += ts_packet_size;
	    remainder -= ts_packet_size;
	    
	    psi_status = CheckComplete();
	}
    }

XDEBUG_EXIT_POINT:
    return psi_status;
}

/*===========================================================================*/
PULL_PSI_FILTER::MS_PSI_PARSER::PSI_STATUS PULL_PSI_FILTER::MS_PSI_PARSER::CheckComplete() const
{
    if (m_pat_ready && m_pmt_ready && m_ecm_ready)
    {
	return PSI_STATUS_COMPLETE;
    }
    return PSI_STATUS_INCOMPLETE;
}

/*===========================================================================*/
/* Note: the buffer must be at least ts_packet_size bytes */
bool PULL_PSI_FILTER::MS_PSI_PARSER::ParseTsPacket(const char *p_ts_packet)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PSI_PARSER::ParseTsPacket");
    XDEBUG_TRACE1_0("in");

    static const char print_title[] = "TS packet to parse";

    MS_ASSERT(NULL != p_ts_packet);

    /* init the TS header object to first 4 bytes of packet */
    MS_TS_HEADER ts_header(p_ts_packet);

    /* advance to the payload data */
    const char *p_data = p_ts_packet + MS_TS_HEADER::header_size;

    /* program ID of the packet */
    XULONG pid = ts_header.GetPid();

    /* print out the packet */
    MSUTILS::PrintPacket(print_title,
			 p_ts_packet,
			 ts_packet_size);

    XDEBUG_TRACE1_1("found PID = %x", pid);

    if (0 == pid) /* PAT */
    {
	/* we must have no info in this stage */
	XDEBUG_TRACE1_3("Parsing PAT, m_pat_ready=%d, m_pmt_ready=%d, m_ecm_ready=%d",
			(int)m_pat_ready, (int)m_pmt_ready, (int)m_ecm_ready);

        /* if false, the pointer_field doesn't exist: */
	MS_XERR_AB(1 == ts_header.GetPayloadStartIndicator());

        /* meantime hard-coded - one packet data */
	m_pat.Set(p_data, ts_data_size);

	/* save expected PID of the PMT */
	m_pmt_pid = m_pat.GetPmtPid();

	m_pmt.Reset(); 	/* reset pmt */
	m_ecm.Reset(); 	/* reset ecm */

	m_pat_ready = true;

	XDEBUG_TRACE1_1("PAT ready, m_pmt_pid=%x", m_pmt_pid);
    }
    else if (pid == m_pmt_pid)
    {
	/* append the packet to PMT info */
	m_pmt_ready = m_pmt.Append(p_data, ts_data_size);
	XDEBUG_TRACE1_2("m_pmt_pid=%x, m_pmt_ready=%d", m_pmt_pid, m_pmt_ready);
	MS_XERR_AB(m_pmt_ready);
    }
    else if (IsEcmTableId(p_data))
    {
	bool ecm_added = m_ecm.Append(p_ts_packet, ts_packet_size);
	MS_XERR_AB(ecm_added);
    }
    else
    {
	/* if at least one packet is unrelated - assume no more ECM's */
	m_ecm_ready = true;
	XDEBUG_TRACE1_0("no more ECM's expected");
    }

    return true;

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_0("parsing failed");

    return false;
}


/*===========================================================================*/
void PULL_PSI_FILTER::MS_PSI_PARSER::ToPsiItemEvent(ITEM_EVENT *p_item_event) const
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PSI_PARSER::ToPsiItemEvent");

    MS_ASSERT(MS_PSI_PARSER::PSI_STATUS_COMPLETE == CheckComplete());

//    static const char pat_packet_title[] = "PAT section (before raising)";    
//    static const char pmt_packet_title[] = "PMT section (before raising)";    
    static const size_t skip_size = 1; /* we need to skip the pointer field */

    XDEBUG_TRACE1_0("Raising PMT & PAT to client");

    /* send notification to the user via item */
    p_item_event->type = E_ITEM_EVENT_TYPE_PMT;

    if(m_pat_ready)
    {	
/*
	MSUTILS::PrintPacket(pat_packet_title,
			     m_pat.Data() + skip_size,
			     m_pat.Size() - skip_size);
*/

	p_item_event->u.pmt.pat.size   = m_pat.Size() - skip_size; /* section - TS packet w/o header the next byte */
	p_item_event->u.pmt.pat.p_data = m_pat.Data() + skip_size;
	p_item_event->u.pmt.pat.p_start_packet_num = NULL;
	
    }

    if(m_pmt_ready)
    {
	unsigned short pmt_section_length = m_pmt[2] + 2;
	pmt_section_length = MIN(pmt_section_length, m_pmt.Size());
	
/*
	MSUTILS::PrintPacket(pmt_packet_title,
			     m_pmt.Data() + skip_size,
			     pmt_section_length - skip_size);		    
*/
	p_item_event->u.pmt.size = pmt_section_length - skip_size; /* for now in the we have only PMT of one packet */
	p_item_event->u.pmt.data = m_pmt.Data() + skip_size;
	p_item_event->u.pmt.p_start_packet_num = NULL;
    }
}

/*===========================================================================*/
void PULL_PSI_FILTER::MS_PSI_PARSER::ToEcmBlobItemEvent(ITEM_EVENT *p_item_event) const
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_PSI_PARSER::ToEcmBlobItemEvent");
    XDEBUG_TRACE1_0("In");

    const char *p_ecms_blob = NULL; /* zero blob by default */
//    static const char ecm_packet_title[] = "ECM (before raising)";

    /* if ecms present - we send them */
    if (0 != m_ecm.Size())
    {
	MS_ASSERT(0 == (m_ecm.Size() % ts_packet_size));
	p_ecms_blob = m_ecm.Data();
    }

    XDEBUG_TRACE1_1("Raising ECMs to MS client. size of ECM data is %d", m_ecm.Size());    

    /* debug out the packet */
/*
    MSUTILS::PrintPacket(ecm_packet_title,
			 p_ecms_blob,
			 m_ecm.Size());
*/

    p_item_event->type = E_ITEM_EVENT_TYPE_ECM;
    
    p_item_event->u.ecms.size 	      	 	 = m_ecm.Size();
    p_item_event->u.ecms.p_data 	      	 = p_ecms_blob;	/* may remain NULL */
    p_item_event->u.ecms.p_start_packet_num 	 = &ms_one64;
    p_item_event->u.ecms.num_ecms 	      	 = m_ecm.Size() / ts_packet_size;
    p_item_event->u.ecms.ecms_flags.first_data_blob = XTRUE;
    p_item_event->u.ecms.ecms_flags.is_content_lost = XFALSE;
    p_item_event->u.ecms.ecms_flags.is_content_jump = XFALSE;
}


/*===========================================================================*/
MS_STATUS PULL_PSI_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    XDEBUG_TRACE2_0("in");

    MS_STATUS status = MS_STATUS_OK;

    MS_XERR_AB(status == MS_STATUS_OK);

    /* register job handlers */
#ifdef ENABLE_IPTV_VQE

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_WAIT_FIRST_READ,
				   E_MS_FILTER_TYPE_PULL_PSI,
				   HandleWaitFirstReadJob);

#endif /* ENABLE_IPTV_VQE */



    XDEBUG_TRACE3_0("init complete");

XDEBUG_EXIT_POINT:
    return status;
}


/*---------------------------------------------------------------------------*/
void PULL_PSI_FILTER::HandleWaitFirstReadJob(uint32_t        job_id,
				      JOB_OPERATION   operation,
				      void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_WAIT_FIRST_READ job
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_WAIT_FIRST_READ
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleWaitFirstReadJob");
    XDEBUG_TRACE1_0("in");

    PULL_PSI_FILTER *p_pull_psi = (PULL_PSI_FILTER *)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_WAIT_FIRST_READ);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
	    if (true == p_pull_psi->m_got_first_read)
	    {
		/* notify job done only if data has been read */
		p_pull_psi->CompleteFirstReadJob();
	    }
	    else
	    {
		MS_ASSERT(false == p_pull_psi->m_is_waiting_first_read);
	        /* the job will still run,
		    and once the data has been read, JobDone will be called */ 
		p_pull_psi->m_is_waiting_first_read = true;
	    }

            break;
        case E_JOB_OPERATION_UNDO:
	    p_pull_psi->m_is_waiting_first_read = false;
	    p_pull_psi->m_got_first_read        = false;
	    p_pull_psi->m_p_item->JobUndone(MS_JOB_ID_WAIT_FIRST_READ);

            break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}



/*===========================================================================*/
void PULL_PSI_FILTER::CompleteFirstReadJob()
{
    /* reset the flag and notify */
    m_is_waiting_first_read = false;
    m_p_item->JobDone(MS_JOB_ID_WAIT_FIRST_READ,
		      MS_STATUS_OK);

}





/*===========================================================================*/
void PULL_PSI_FILTER::Term(void)
{
}


/*===========================================================================*/
MS_STATUS PULL_PSI_FILTER::DeclareMemory(_in_ int num_instances)
{
    /* we don't allocate on heap */
    return MS_STATUS_OK;
}



#ifdef ENABLE_FASTFILL_RESTAMP_VQE

/*===========================================================================*/
void PULL_PSI_FILTER::HandleVqeFasfillStart(VQEC_FASTFILL_START_NFY_DATA *p_nfy)
{
    bool is_ok = false;

    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleVqeFasfillStart");
    XDEBUG_TRACE1_1("fast fill started, p_nfy = %p", p_nfy);
    PULL_PSI_FILTER *p_pull_psi = NULL;

    /* validate data */
    XERR_GO(NULL != p_nfy);
    XERR_GO(NULL != p_nfy->p_user_data);

    p_pull_psi = (PULL_PSI_FILTER *)p_nfy->p_user_data;

    /* Set pcr restamper in Event Manager thread  */
    EVENTMGR::CallNfyFunc(event_mgr_ctx_HandleVqeFasfillStart,
                          p_pull_psi,
                          (void*)p_nfy,
                          sizeof(VQEC_FASTFILL_START_NFY_DATA));
    is_ok = true;

XDEBUG_EXIT_POINT:
    if (!is_ok)
    {
	XDEBUG_ERR1_0("invalid parameters!");
    }

    return;
}

/*===========================================================================*/
void PULL_PSI_FILTER::event_mgr_ctx_HandleVqeFasfillStart(EVENTMGR_NFY_DATA nfy_data)
{
    VQEC_FASTFILL_START_NFY_DATA *p_fastfill_nfy =
	(VQEC_FASTFILL_START_NFY_DATA *)nfy_data.data.nfy_requested_data.p_arg;

    PULL_PSI_FILTER *p_pull_psi =
	(PULL_PSI_FILTER *)nfy_data.data.nfy_requested_data.p_user_data;

    /* save the fastfill params in the restamper */
    p_pull_psi->m_pcr_restamper.SetFastfillParams(p_fastfill_nfy->fill_total_time,
						  p_fastfill_nfy->excess_bandwidth_factor,
						  &(p_fastfill_nfy->first_pcr64));

    /* if there's a pending DWR - restamp it and pass to the target */
    p_pull_psi->ProcessPostponedReadDone();
}



/*===========================================================================*/
MS_STATUS PULL_PSI_FILTER::GetVqeTunerID(XULONG *p_tuner_id)
{
    XDEBUG_DEFINE_FUNC_INFO("GetVqeTunerID");

    ITEM_VARIABLE dev_name;
    MS_STATUS ms_status = MS_STATUS_ERROR;

    MS_ASSERT(NULL != p_tuner_id);

    /* get tuner id */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IPTV_INPUT_DEV_NAME,
	&dev_name);

    XDEBUG_TRACE1_1("dev_name.u.iptv_input_dev_name.iptv_input_dev_name=%s", dev_name.u.iptv_input_dev_name.iptv_input_dev_name);
    int ret= sscanf(dev_name.u.iptv_input_dev_name.iptv_input_dev_name,
		    MS_IPTV_INPUT_DEV_PATH_FORMAT,
		    (unsigned int *)p_tuner_id);

    XDEBUG_TRACE1_1("p_tuner_id=%d", *p_tuner_id);

    XERR_GO(1 == ret);

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
     return ms_status;
}

#endif /* ENABLE_FASTFILL_RESTAMP_VQE */

/*===========================================================================*/
PULL_PSI_FILTER::PULL_PSI_FILTER(_in_ ITEM *p_item)
    :MS_FILTER(p_item)
    ,m_p_attached_src(NULL)
    ,m_p_attached_dest(NULL)
    ,m_p_item(p_item)
    ,m_fsm_state(E_FSM_STATE_INIT)
    ,m_is_waiting_first_read(false)
    ,m_got_first_read(false)
    ,m_is_read_done_pending(false)
#ifndef ENABLE_FASTFILL_RESTAMP_VQE
    ,m_pcr_restamper(NULL) // If ENABLE_FASTFILL_RESTAMP_VQE is not defined, m_pcr_restamper is a void * rather than a class instance, so needs an explicit initialisation.
#endif
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_PSI_FILTER");
    XDEBUG_TRACE1_0("in");

    m_type = E_MS_FILTER_TYPE_PULL_PSI;

    /* subscribe for fastfill start event */
    RegisterFastFill();
}


/*===========================================================================*/
void PULL_PSI_FILTER::RegisterFastFill()
{
#ifdef ENABLE_FASTFILL_RESTAMP_VQE
    XDEBUG_DEFINE_FUNC_INFO("RegisterFastFill");
    XDEBUG_TRACE1_0("in");

    XULONG tuner_id;

    /* find the VQE tuner id for the current connection */
    MS_STATUS ms_status = GetVqeTunerID(&tuner_id);
    if (MS_STATUS_OK == ms_status)
    {
	/* fill the subscriber params: */
	VQEC_FASTFILL_START_NFY_PAIR ff_start_cb_pair;
	ff_start_cb_pair.p_user_data = this;
	ff_start_cb_pair.cb = &HandleVqeFasfillStart;

	/* subscribe for fastfill */
	VQE_MODULE_STATUS vqe_status =
	    VQEC_RegisterFastFillHandler(tuner_id, &ff_start_cb_pair);

	if(VQE_MODULE_STATUS_OK != vqe_status)
	{
	    MS_ASSERT_ZERO("failed to register fastfill handler!");
	}
    }
#endif
}

/*===========================================================================*/
PULL_PSI_FILTER::~PULL_PSI_FILTER(void)
{
    XDEBUG_DEFINE_FUNC_INFO("~PULL_PSI_FILTER");
    XDEBUG_TRACE2_0("in");
}


/*<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>*/
/*===========================================================================*/
void PULL_PSI_FILTER::AttachFilter(
        _in_ ITEM *p_item,
        _in_ ATTACH_FILTER_TYPE type,
        _in_ void *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachFilter");
    MS_FILTER *p_other_filter;
    MS_SRC_PULL *p_other_src_pull;
    MS_DEST_PULL *p_other_dest_pull;

    XDEBUG_TRACE2_0("in");
    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
                    E_ATTACH_DEST_PULL,
                    (MS_DEST_PULL*)this);
            break;
        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
                    E_ATTACH_SOURCE_PULL,
                    (MS_SRC_PULL*)this);
            break;
        case E_ATTACH_SOURCE_PULL:
            p_other_src_pull = (MS_SRC_PULL*)p_other;
            p_other_src_pull->AttachDest(p_item, this);
            break;
        case E_ATTACH_DEST_PULL:
            p_other_dest_pull = (MS_DEST_PULL*)p_other;
            p_other_dest_pull->AttachSource(p_item, this);
            break;

        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("invalid attach type");
            break;
    }
    return;

}

/*===========================================================================*/
void PULL_PSI_FILTER::DetachFilter(
        _in_ ITEM *p_item,
        _in_ ATTACH_FILTER_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("DetachFilter");
    XDEBUG_TRACE2_0("in");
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

/*===========================================================================*/
MS_FILTER* PULL_PSI_FILTER::GetSource(
        _in_ ITEM *p_item)

{
    XDEBUG_DEFINE_FUNC_INFO("GetSource");
    XDEBUG_TRACE2_0("in");
    return m_p_attached_src->SrcPullCast2Filter();
}

/*===========================================================================*/
MS_FILTER* PULL_PSI_FILTER::GetDest(
        _in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDest");
    XDEBUG_TRACE2_0("in");
    return m_p_attached_dest->DestPullCast2Filter();
}

/*===========================================================================*/
void PULL_PSI_FILTER::Command(
        _in_ CMD *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("GetCommand");
    XDEBUG_TRACE2_0("in");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
            (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
        case E_CMD_TYPE_SOURCE:
            Command(NULL,
                    &p_cmd->data.src_cmd);
            break;
        case E_CMD_TYPE_DEST:
            Command(NULL,
                    &p_cmd->data.dest_cmd);
            break;
        case E_CMD_TYPE_INVALID:
        case E_CMD_TYPE_LAST:
            MS_ASSERT_ZERO("unknown command type");
            break;
    }
    return;
}
/*===========================================================================*/

/*===========================================================================*/
/*<<<<<<<<<<<<<<<<< virtual methods inherited from dest_pull >>>>>>>>>>>>>>>>*/
/*===========================================================================*/

/*===========================================================================*/
void PULL_PSI_FILTER::AttachSource
(
        _in_ ITEM           *p_item,
        _in_ MS_SRC_PULL    *p_src)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachSource");
    XDEBUG_TRACE2_0("in");
    m_p_attached_src = p_src;
}

/*===========================================================================*/
void PULL_PSI_FILTER::DetachSource
(
        _in_ ITEM           *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DetachSource");
    XDEBUG_TRACE2_0("in");
    m_p_attached_src = NULL;
}

/*===========================================================================*/
void PULL_PSI_FILTER::Command(
        _in_ MS_SRC_PULL    *p_caller,
        _in_ const DEST_CMD *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("Command");
    XDEBUG_TRACE2_0("in");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
            (p_command->tag < E_DEST_CMD_LAST_TAG));

    MS_ASSERT(NULL != m_p_attached_dest)

    m_p_attached_dest->Command(this, p_command);

}

/*===========================================================================*/
void PULL_PSI_FILTER::QueryProp(
        _in_ MS_SRC_PULL *p_caller,
        _in_out_   DEST_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("QueryProp");
    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
            (p_query->tag < E_DEST_QUERY_TYPE_LAST));
    XDEBUG_TRACE2_0("in");

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
        case E_DEST_QUERY_TAG_FILE_SIZE:
            /* pass the request on */
	    m_p_attached_dest->QueryProp(this, p_query);
            break;
        case E_DEST_QUERY_TAG_INVALID:
        case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Illegal Query in PULL_PSI_FILTER");
            break;
    }

    return;
}

/*===========================================================================*/
void PULL_PSI_FILTER::ReadDone (
        _in_ MS_SRC_PULL                    *p_caller,
        _in_ MS_STATUS                       ms_status,
        _in_ const DEST_PULL_READ_DONE_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadDone");
    FSM_EVENT event;

    XDEBUG_TRACE1_2("header.p_src = %#x  , header.num_bytes = %lu",
            p_info->header.p_src,
            p_info->header.num_bytes);
    XDEBUG_TRACE1_2("header.p_src_aux = %#x  ,header.num_bytes_aux = %lu",
            p_info->header.p_src_aux,
            p_info->header.num_bytes_aux);


    event.type = E_FSM_EVENT_READ_DONE;
    event.data.p_read_done_info = p_info;
    event.ms_status = ms_status;
    Fsm(&event);
}

/*===========================================================================*/
MS_FILTER *PULL_PSI_FILTER::DestPullCast2Filter(void)
{
    return this;
}


/*===========================================================================*/
/*<<<<<<<<<<<<<<<<< virtual methods inherited from src_pull >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
/*===========================================================================*/
void PULL_PSI_FILTER::AttachDest(
        _in_ ITEM         *p_item,
        _in_ MS_DEST_PULL *p_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachDest");
    XDEBUG_TRACE2_0("in");
    m_p_attached_dest = p_dest;
}

/*===========================================================================*/
void PULL_PSI_FILTER::DetachDest(
        _in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DetachDest");
    XDEBUG_TRACE2_0("in");
    m_p_attached_dest = NULL;
}

/*===========================================================================*/
void PULL_PSI_FILTER::Command(
        _in_ MS_DEST_PULL   *p_caller,
        _in_ const SRC_CMD *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("Command");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) &&
            (p_command->tag <= E_SRC_CMD_LAST_TAG));

    MS_ASSERT(NULL != m_p_attached_src);
    m_p_attached_src->Command(this, p_command);

}

/*===========================================================================*/
void PULL_PSI_FILTER::QueryProp(
        _in_     MS_DEST_PULL       *p_caller,
        _in_out_ SRC_PULL_QUERY     *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("QueryProp");
    XDEBUG_TRACE1_0("in");
    MS_ASSERT((p_query->tag > E_SRC_PULL_QUERY_TAG_INVALID) &&
            (p_query->tag < E_SRC_PULL_QUERY_TAG_LAST));

    switch (p_query->tag)
    {
        case E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE:
        case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
            /* pass query upstream */
            m_p_attached_src->QueryProp(this, p_query);
            break;
        case E_SRC_PULL_QUERY_TAG_INVALID:
        case E_SRC_PULL_QUERY_TAG_LAST:
            MS_ASSERT_ZERO("Illegal Query in PULL_PSI_FILTER");
            break;
    }
    return;
}

/*===========================================================================*/
void PULL_PSI_FILTER::Read(
        _in_ MS_DEST_PULL *p_caller,
        _in_ const SRC_PULL_READ_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("Read");
    XDEBUG_TRACE1_0("in");

    FSM_EVENT event;

    /* fill event object */
    event.data.p_read_info = p_info;
    event.type = E_FSM_EVENT_READ;

    /* handle the event according to current state */
    Fsm(&event);
}

/*===========================================================================*/
void PULL_PSI_FILTER::CancelRead(
        _in_ MS_DEST_PULL *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelRead");
    FSM_EVENT           fsm_event;
    XDEBUG_TRACE1_0("in");

    fsm_event.type = E_FSM_EVENT_CANCEL_READ;

    /* handle the event according to current state */
    Fsm(&fsm_event);
}


/*===========================================================================*/
MS_FILTER *PULL_PSI_FILTER::SrcPullCast2Filter(void)
{
    return this;
}



/*===========================================================================*/
void PULL_PSI_FILTER::SetFsmState(_in_ FSM_STATE    new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");
    XDEBUG_TRACE1_2(
            "Changing FSM state: "
            "from old state = %s to new state = %s",
            PULL_PSI_FILTER::FsmStateToString(m_fsm_state),
            PULL_PSI_FILTER::FsmStateToString(new_state));

    m_fsm_state = new_state;
}

/*===========================================================================*/
void PULL_PSI_FILTER::Fsm(_in_ FSM_EVENT        *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");
    XDEBUG_TRACE1_2("event: %s, #%d", PULL_PSI_FILTER::FsmEventToString(p_event->type), p_event->type);

    MS_ASSERT((p_event->type > E_FSM_EVENT_INVALID)
            && (p_event->type < E_FSM_EVENT_LAST));

    switch(p_event->type)
    {
        case E_FSM_EVENT_READ:
            FsmHandleReadEvent(p_event);
            break;
        case E_FSM_EVENT_READ_DONE:   /* corresponding to a src_pull_read_info event */
            FsmHandleReadDoneEvent(p_event);
            break;
        case E_FSM_EVENT_CANCEL_READ:
            FsmHandleCancelReadEvent(p_event);
            break;
	case E_FSM_EVENT_RESET:
	    FsmHandleResetEvent(p_event);
	    break;
        case E_FSM_EVENT_INVALID:
        case E_FSM_EVENT_LAST:
            MS_ASSERT_ZERO("Invalid event in FSM");
            break;
    }
}

/*===========================================================================*/
void PULL_PSI_FILTER::FsmHandleReadEvent(
        _in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmHandleReadEvent");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT((m_fsm_state>E_FSM_STATE_INVALID)
            && (m_fsm_state<E_FSM_STATE_LAST));

    switch(m_fsm_state)
    {
	case E_FSM_STATE_INIT:
            XDEBUG_TRACE1_0("Waiting for first read");
            SetFsmState(E_FSM_STATE_WAIT_PSI_READY);

	    m_psi.Reset();

	    m_p_attached_src->Read(this, p_event->data.p_read_info);
	    break;

	case E_FSM_STATE_PASSTHROUGH:
	case E_FSM_STATE_WAIT_PSI_READY:
	case E_FSM_STATE_RESTAMPING:
            XDEBUG_TRACE1_0("Passing read request as is to next filter");
            m_p_attached_src->Read(this, p_event->data.p_read_info);
            break;

	case E_FSM_STATE_CANCELLING:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
            MS_ASSERT_ZERO("Invalid state for FsmHandleReadEvent");
            break;
    }
}



/*===========================================================================*/
void PULL_PSI_FILTER::FsmHandleReadDoneEvent(_in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmHandleReadDoneEvent");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT((m_fsm_state>E_FSM_STATE_INVALID)
            && (m_fsm_state<E_FSM_STATE_LAST));

    switch(m_fsm_state)
    {
	case E_FSM_STATE_WAIT_PSI_READY:
	    ProcessReadDone(p_event);
	    break;

	case E_FSM_STATE_RESTAMPING:
	    RestampingProcessReadDone(p_event);
	    break;

	case E_FSM_STATE_CANCELLING:
	    XDEBUG_TRACE1_0("Cancel done, passing read done as is to next filter");
	    SetFsmState(E_FSM_STATE_INIT);
            m_p_attached_dest->ReadDone(this,
					p_event->ms_status,
					p_event->data.p_read_done_info);
            break;

	case E_FSM_STATE_PASSTHROUGH:
            XDEBUG_TRACE1_0("Passing read done as is to next filter");
            m_p_attached_dest->ReadDone(this,
					p_event->ms_status,
					p_event->data.p_read_done_info);
            break;

	case E_FSM_STATE_INIT:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
            MS_ASSERT_ZERO("Invalid state for FsmHandleReadDoneEvent");
            break;
    }
}




/*===========================================================================*/
void PULL_PSI_FILTER::FsmHandleCancelReadEvent(_in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmHandleCancelReadEvent");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT((m_fsm_state>E_FSM_STATE_INVALID)
            && (m_fsm_state<E_FSM_STATE_LAST));

    switch(m_fsm_state)
    {
	case E_FSM_STATE_PASSTHROUGH:
	    CancelReadingFromSrc();
	    break;

	case E_FSM_STATE_WAIT_PSI_READY:
	case E_FSM_STATE_RESTAMPING:
	    if (m_is_read_done_pending)
	    {
		XDEBUG_TRACE1_0("Cancel while pending for fastfill, passing the saved ReadDone to the dest.");
		SetFsmState(E_FSM_STATE_INIT);
		m_is_read_done_pending = false;
		m_p_attached_dest->ReadDone(this,
					    MS_STATUS_OK,
					    &m_postponed_read_done_info);

	    }
	    else
	    {
		CancelReadingFromSrc();
	    }

	    break;
	case E_FSM_STATE_INIT:
	case E_FSM_STATE_CANCELLING:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
            MS_ASSERT_ZERO("Invalid state for FsmHandleCancelReadEvent");
            break;
    }
}


/*===========================================================================*/
void PULL_PSI_FILTER::CancelReadingFromSrc()
{
    XDEBUG_DEFINE_FUNC_INFO("CancelReadingFromSrc");
    XDEBUG_TRACE1_0("Cancelling read, passing CancelRead to next filter");
    SetFsmState(E_FSM_STATE_CANCELLING);
    m_p_attached_src->CancelRead(this);
}



/*===========================================================================*/
void PULL_PSI_FILTER::FsmHandleResetEvent(_in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmHandleResetEvent");

    MS_ASSERT((m_fsm_state>E_FSM_STATE_INVALID)
            && (m_fsm_state<E_FSM_STATE_LAST));

    switch(m_fsm_state)
    {
	case E_FSM_STATE_INIT:
	    XDEBUG_TRACE1_0("Already in init state, no action needed");
	    break;
	case E_FSM_STATE_PASSTHROUGH:
	    XDEBUG_TRACE1_0("Going to init");
	    SetFsmState(E_FSM_STATE_INIT);
	    break;

	case E_FSM_STATE_WAIT_PSI_READY:
	case E_FSM_STATE_CANCELLING:
	case E_FSM_STATE_RESTAMPING:
	case E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
            MS_ASSERT_ZERO("Invalid state for FsmHandleResetEvent");
            break;
    }
}

/*===========================================================================*/
void PULL_PSI_FILTER::ProcessReadDone(_in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessReadDone");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT(E_FSM_EVENT_READ_DONE == p_event->type);

    if ((MS_STATUS_OK != p_event->ms_status)
	|| (0 == p_event->data.p_read_done_info->header.packet_bytes_data))
    {
	XDEBUG_ERR1_2("Error in ReadDone, ms_status=%s, packet_bytes_data=%u",
		      MS_COMMON::StatusToString(p_event->ms_status),
		      p_event->data.p_read_done_info->header.packet_bytes_data);

	/* we don't try to process data, just pass through */
	XERR_GO(false);
    }

    /* once "first read" job arrives - we can complete it */
    m_got_first_read = true;

    /* if the "first read" job has been called already - complete it now */
    if (m_is_waiting_first_read)
    {
	CompleteFirstReadJob();
    }


    /*  if no need to parse PSI - PULL_PSI becomes transparent to
     *  rest of the filters */
    if (!IsPsiExpected())
    {
	SetFsmState(E_FSM_STATE_PASSTHROUGH);
    }
    else
    {
	/* parse PSI info */
	MS_PSI_PARSER::PSI_STATUS psi_status = m_psi.Parse(&p_event->data.p_read_done_info->header);

	if (MS_PSI_PARSER::PSI_STATUS_COMPLETE == psi_status)
	{
	    FSM_STATE new_state = E_FSM_STATE_PASSTHROUGH;

	    /* check if we need to restamp the PCR packets*/
	    if (IsFastfillExpected())
	    {
		new_state = E_FSM_STATE_RESTAMPING;
	    }

	    SetFsmState(new_state);
	    RaisePsiObject(); /* raise the PSI object to the system */
	    RaiseEcmBlob();   /* if no ecms present - sends empty blob */
	}
    }

    /* Restamp the PCR packets if the fastfill params is ready, or postpone the ReadDone */
    TryRestampingPcr(p_event->data.p_read_done_info);

XDEBUG_EXIT_POINT:

    /* pass the call to the dest, if not postponed */
    if (!m_is_read_done_pending)
    {
	m_p_attached_dest->ReadDone(this,
				    p_event->ms_status,
				    p_event->data.p_read_done_info);
    }
    return;
}


#ifdef ENABLE_FASTFILL_RESTAMP_VQE
/*===========================================================================*/
void PULL_PSI_FILTER::TryRestampingPcr(const DEST_PULL_READ_DONE_INFO *p_read_done_info)
{
    XDEBUG_DEFINE_FUNC_INFO("TryRestampingPcr");

    /* if no fastfill - no need to restamp */
    if (IsFastfillExpected())
    {
	/* check if the fastfill params are ready */
	if (m_pcr_restamper.IsSet())
	{
	    /* restamp the fast fill PCR packets, if needed */
	    RestampPcrPackets((DEST_CONTENT_HEADER *)&p_read_done_info->header);
	}
	else
	{
	    /* can't restamp now, postpone 'till the fastfill start CB */
	    XDEBUG_TRACE1_0("Fastfill info isn't ready, postpone DWR");
	    m_postponed_read_done_info = *p_read_done_info;
	    m_is_read_done_pending = true;
	}
    }
}

/*===========================================================================*/
void PULL_PSI_FILTER::ProcessPostponedReadDone()
{
    /* check if last ReadDone was postponed  */
    if (m_is_read_done_pending)
    {
	/* restamp the fast fill PCR packets */
	RestampPcrPackets(&m_postponed_read_done_info.header);

	/* anyway pass the call to the dest. */
	m_is_read_done_pending = false;
	m_p_attached_dest->ReadDone(this,
				    MS_STATUS_OK,  /* if we get here, the read is OK */
				    &m_postponed_read_done_info);
	
    }
}



/*===========================================================================*/
void PULL_PSI_FILTER::RestampingProcessReadDone(_in_ FSM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("RestampingProcessReadDone");
    XDEBUG_TRACE1_0("in");

    MS_ASSERT(E_FSM_EVENT_READ_DONE == p_event->type);

    if ((MS_STATUS_OK != p_event->ms_status)
	|| (0 == p_event->data.p_read_done_info->header.packet_bytes_data))
    {
	XDEBUG_ERR1_2("Error in ReadDone, ms_status=%s, packet_bytes_data=%u",
		      MS_COMMON::StatusToString(p_event->ms_status),
		      p_event->data.p_read_done_info->header.packet_bytes_data);

	/* we don't try to process data, just pass through */
	XERR_GO(false);
    }

    /* restamp the fast fill PCR packets, if needed */
    RestampPcrPackets((DEST_CONTENT_HEADER *)&p_event->data.p_read_done_info->header);

    /* no more fastfill, go to the passthrough state */
    if (m_pcr_restamper.IsFastfillDone())
    {
	SetFsmState(E_FSM_STATE_PASSTHROUGH);
    }

XDEBUG_EXIT_POINT:

    /* anyway pass the call to the dest. */
    m_p_attached_dest->ReadDone(this,
				p_event->ms_status,
				p_event->data.p_read_done_info);
    return;
}


void PULL_PSI_FILTER::RestampPcrPackets(DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("RestampPcrPackets");
    MS_STATUS ms_status = MS_STATUS_ERROR;

    XDEBUG_TRACE2_5("p_header=%p, p_header->p_src=%p, p_header->num_bytes=%lu, p_header->p_src_aux=%p, p_header->num_bytes_aux=%lu",
		    p_header,
		    p_header->p_src,
		    p_header->num_bytes,
		    p_header->p_src_aux,
		    p_header->num_bytes_aux);

    /* the fastfill params must be ready here */
    MS_ASSERT(m_pcr_restamper.IsSet());
    MS_XERR_AB(m_pcr_restamper.IsSet());

    /* process the src */
    if (p_header->num_bytes)
    {
	ms_status = m_pcr_restamper.ProcessData(p_header->p_src,
					    p_header->num_bytes);
	MS_XERR_AB(MS_STATUS_OK == ms_status);
    }
    
    /* process the aux */
    if (p_header->num_bytes_aux)
    {
	ms_status = m_pcr_restamper.ProcessData(p_header->p_src_aux,
					    p_header->num_bytes_aux);
	MS_XERR_AB(MS_STATUS_OK == ms_status);
    }

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    if (MS_STATUS_OK != ms_status)
    {
	XDEBUG_ERR1_0("restamping failed!");	
    }

    return;
}

#else /* ENABLE_FASTFILL_RESTAMP_VQE isn't enabled */

/* stubs for ENABLE_FASTFILL_RESTAMP_VQE: */

void PULL_PSI_FILTER::TryRestampingPcr(const DEST_PULL_READ_DONE_INFO *p_read_done_info) {}
void PULL_PSI_FILTER::RestampingProcessReadDone(_in_ FSM_EVENT *p_event) {}

#endif /* ENABLE_FASTFILL_RESTAMP_VQE */


/*===========================================================================*/
void PULL_PSI_FILTER::RaisePsiObject()
{    
    
    ITEM_EVENT item_event;

    m_psi.ToPsiItemEvent(&item_event);

    /* submit the PSI data to the system */
    m_p_item->RaiseEvent(&item_event);
}

/*===========================================================================*/
void PULL_PSI_FILTER::RaiseEcmBlob()
{    
    
    ITEM_EVENT item_event;

    /* submit the ECM data to the system */
    m_psi.ToEcmBlobItemEvent(&item_event);

    m_p_item->RaiseEvent(&item_event);
}




/*===========================================================================*/
bool PULL_PSI_FILTER::IsPsiExpected()
{
    /* this variable is acquired at the bind stage */
    ITEM_VARIABLE item_var;
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_RCC_SETTINGS, &item_var);

    return item_var.u.rcc_settings.is_rcc_enabled;
}


/*===========================================================================*/
bool PULL_PSI_FILTER::IsFastfillExpected()
{
#ifdef ENABLE_FASTFILL_RESTAMP_VQE

    /* this variable is acquired at the bind stage */
    ITEM_VARIABLE item_var;
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_RCC_SETTINGS, &item_var);

    return item_var.u.rcc_settings.is_fastfill_expected;

#else

    return false;

#endif
}


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
const char* PULL_PSI_FILTER::FsmStateToString(_in_ FSM_STATE fsm_state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsmStateToString");

    switch (fsm_state)
    {
        case E_FSM_STATE_INVALID:
	    return "E_FSM_STATE_INVALID";
        case E_FSM_STATE_INIT:
	    return "E_FSM_STATE_INIT";
	case E_FSM_STATE_WAIT_PSI_READY:
	    return "E_FSM_STATE_WAIT_PSI_READY";
	case E_FSM_STATE_CANCELLING:
	    return "E_FSM_STATE_CANCELLING";
	case E_FSM_STATE_PASSTHROUGH:
	    return "E_FSM_STATE_PASSTHROUGH";
	case E_FSM_STATE_RESTAMPING:
	    return "E_FSM_STATE_RESTAMPING";
	case E_FSM_STATE_LAST:
	    return "E_FSM_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid PULL_PSI_FSM_STATE to print");
    return "Illegal PULL_PSI_FSM_STATE";
}

/*===========================================================================*/
const char* PULL_PSI_FILTER::FsmEventToString(_in_ FSM_EVENT_TYPE fsm_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsmEventToString");
    switch(fsm_event)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	case E_FSM_EVENT_READ:
	    return "E_FSM_EVENT_READ";
	case E_FSM_EVENT_READ_DONE:
	    return "E_FSM_EVENT_READ_DONE";
	case E_FSM_EVENT_CANCEL_READ:
	    return "E_FSM_EVENT_CANCEL_READ";
	case E_FSM_EVENT_RESET:
	    return "E_FSM_EVENT_RESET";
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
    }


    MS_ASSERT_ZERO("Invalid PULL_PSI_FSM_EVENT to print");
    return "Illegal PULL_PSI_FSM_EVENT";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


