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

/** @addtogroup ftsrc ftsrc
 * @{
 */
/**
 * 
 * @file   ftsrc.cpp
 * @author Shali Mor
 * @date   Thu Nov 11 14:49:34 2010
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 

 */
/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

/* project include files */
extern "C" {
#include "ms_types.h"
#include "ms_system_defs.h"
#include "ms_port.h" /* for msync */
#include "ms_xdebug.h"
#include "x37_common.h"
#include "FLM.h"

#include "graphs.h"
#include "config_mgr.h"
#include "ip_defs.h" /* for IP_DEFS_MAX_HTTP_URL_LEN */
} // extern "C"
#include "watchdog.hpp"
#include "memory_mgr.hpp"  /* for memory allocation */ 
#include "event_mgr.hpp"
#include "item.hpp"
#include "ftsrc.hpp"
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FTSRC_FILE_ID, "FTSRC");

XULONG 		FTSRC_FILTER::FtNetQuantumSizeBytes;
int 		FTSRC_FILTER::flm_watchdog_handle = -1;
FLM_CallbackVft FTSRC_FILTER::FTSRCFLM_FLMVft;
/* all FT SRC methods implementation....*/

/*===========================================================================*/
FTSRC_FILTER::FTSRC_FILTER(_in_ ITEM *p_item)  :
    MS_FILTER(p_item)
{

    XDEBUG_DEFINE_FUNC_INFO("FTSRC_Construct");
    
    XDEBUG_TRACE3_1("IN p_this= %#x", this);
    
    /* hook virtual tables */
    /* init super classes */
    m_type = E_MS_FILTER_TYPE_FT_SRC;
    m_num_items = 0;
	m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    m_p_item = p_item;
    
    m_flmObj.vft = FTSRCFLM_FLMVft;
    m_flmObj.handle = FLM_UNVALID_HANDLE;
    m_flmObj.privateData = (void*)this;

    m_flmOptList.optValues = m_flmOptValue;
    m_flmOptList.count = 0;

    m_flmInfoList.infoValues = m_flmInfoValue;
    m_flmInfoList.count = 0;

    m_flmRangeRequest[0] = 0;
    memset(& m_srcPullInfo, 0, sizeof(SRC_PULL_READ_INFO));

	
    /* start numbering the packets from packet 0 */
    XI64SetLong(&m_current_packet_num64, 0, 0);

    SetState(E_SRC_FT_STATE_INITIAL);

}
/*===========================================================================*/

FTSRC_FILTER::~FTSRC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("FTSRC_FILTER::Destruct");
    XDEBUG_TRACE3_1("IN this= %#x\n", this);
}

MS_STATUS FTSRC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FTSRC_Init");

    MS_STATUS status = MS_STATUS_OK;


    FTSRCFLM_FLMVft.nfyOpen = FlmNotifyOpen;
    FTSRCFLM_FLMVft.nfyClose = FlmNotifyClose;
    FTSRCFLM_FLMVft.nfySetOpt = FlmNotifySetOpt;
    FTSRCFLM_FLMVft.nfyGetInfo = FlmNotifyGetInfo;
    FTSRCFLM_FLMVft.nfyReadHeader = FlmNotifyReadHeader;
    FTSRCFLM_FLMVft.nfyReadData = FlmNotifyReadData;
    FTSRCFLM_FLMVft.nfyAbort = FlmNotifyAbort;
    FTSRCFLM_FLMVft.nfyWriteHeader = 0;
    FTSRCFLM_FLMVft.nfyWriteData = 0;
    FTSRCFLM_FLMVft.nfyError = FlmNotifyError;

    /*
       register the event manager thread with the watchdog.
       this registration is for monitoring FLM async calls
       and set a check if FLM didn't return a callback to MS
       on time.
    */
    flm_watchdog_handle = WATCHDOG::RegisterThread(
	E_MS_PORT_THREAD_TYPE_EVENT_MGR,
	WATCHDOG_WARN_TIME_FOR_FLM_CALLBACK_OP,
	WATCHDOG_ASSERT_TIME_FOR_FLM_CALLBACK_OP);
    
    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_STREAM_FILE,
				  E_MS_FILTER_TYPE_FT_SRC,
				  HandleOpenStreamFileJob);
    
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);
    
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE3_1("init complete, status=%d", status);
    return status;

}

/*===========================================================================*/
void FTSRC_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS FTSRC_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

MS_STATUS FTSRC_FILTER::FTSRC_GetFileTransferInfo(_in_out_ MS_FILE_TRANSFER_INFO *p_ft_info)
{
    XDEBUG_DEFINE_FUNC_INFO("FTSRC_GetFileTransferInfo");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_2("IN p_this=%#x, type=%d", this, p_ft_info->type);

    if (m_flmObj.handle == FLM_UNVALID_HANDLE)
    {
	XDEBUG_ERR1_1("FLM state = [%s]", FtSrcFsmStateToString(m_state));
	MS_ASSERT_ZERO("FLM handle not available");
	XERR_RAISE(ms_status, MS_STATUS_NOT_ALLOWED);
    }

    if((p_ft_info->type < MS_FILE_TRANSFER_INFO_TYPE_INVALID) ||
       (p_ft_info->type > MS_FILE_TRANSFER_INFO_TYPE_LAST))
    {
	MS_ASSERT_ZERO("FLM info type invalid");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    switch(p_ft_info->type)
    {
	case MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL:
	    /* verify that the size of MS url is the same as the size in
	       ip_defs.h that the FLM is using */
	    if (MS_MAX_HTTP_URL_LEN < IP_DEFS_MAX_HTTP_URL_LEN)
	    {
		XDEBUG_ERR1_2("MS max url len (%d) is smaller than FLM len (%d) !!"
			      " cannot proceed getting info!",
			      MS_MAX_HTTP_URL_LEN,
			      IP_DEFS_MAX_HTTP_URL_LEN);
		MS_ASSERT_ZERO("MS URL max len is too small for FLM len!");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }

	    /* change the info type */
	    m_flmInfoList.infoValues[0].info = E_FLM_INFO_REDIRECTED_URL;

	    /*
	       p_ft_info is actually pointing on p_item->out_params,
	       this means that a pointer to item out_param is being passed
	       to FLM, and FLM will fill it with the required info.
	       This will save the copy of the info buffer from FLM into
	       out_params when the callback from FLM arrives.
	    */
	    m_flmInfoList.infoValues[0].value =
		p_ft_info->data.http_url.url;

            /* validate that we have "clean" buffer */
            memset(m_flmInfoList.infoValues[0].value, 0, MS_MAX_HTTP_URL_LEN);

	    m_flmInfoList.count = 1;
	    break;

	case MS_FILE_TRANSFER_INFO_TYPE_INVALID:
	case MS_FILE_TRANSFER_INFO_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid info type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    FLM_GetInfo(m_flmObj.handle, &m_flmInfoList);

XDEBUG_EXIT_POINT:

    return ms_status;

}

/*===========================================================================*/

/*****************************************************************************\
\Filter interface implementation
\*****************************************************************************/

/*===========================================================================*/
void FTSRC_FILTER::AttachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_DEST_PULL *p_other_dest_pull;

    MS_ASSERT((type >= E_ATTACH_SOURCE_FILTER) &&
		  (type <= E_ATTACH_COPIER));
    
	
    switch(type)
    {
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
	case E_ATTACH_SOURCE_FILTER:
        case E_ATTACH_SOURCE_PULL:
        case E_ATTACH_SOURCE_PUSH:
        case E_ATTACH_DEST_PUSH:
        case E_ATTACH_COPIER:
            MS_ASSERT_ZERO("Invalid attach filter type");
            break;
	    
    }
    return;
}

/*===========================================================================*/
void FTSRC_FILTER::DetachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    MS_ASSERT((type >= E_ATTACH_SOURCE_FILTER) &&
		  (type <= E_ATTACH_COPIER));

    XDEBUG_TRACE3_0("");

    switch (type)
    {
     case E_ATTACH_DEST_FILTER:
    	DetachDest(p_item);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid detach filter type");
	    break;

 
    }
    return;
}

/*===========================================================================*/
MS_FILTER *FTSRC_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return (MS_FILTER*)XNULL;
}

/*===========================================================================*/
MS_FILTER *FTSRC_FILTER::GetDest(ITEM  *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::Command(_in_ CMD       *p_cmd)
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
void FTSRC_FILTER::AttachDest(_in_ ITEM     *p_item,
				     _in_ MS_DEST_PULL *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
    return;
}

/*===========================================================================*/
void FTSRC_FILTER::DetachDest(_in_ ITEM    *p_item)
{
    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    return;
}


/*===========================================================================*/
MS_FILTER *FTSRC_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*===========================================================================*/
void FTSRC_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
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
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	default:
	    XDEBUG_ERR1_1("Command %d is not expected in FTSRC", command->tag);
            MS_ASSERT_ZERO("Invalid command in FTSRC");
            break;
    }
    return;
}

/*===========================================================================*/
void FTSRC_FILTER::QueryProp(_in_ MS_DEST_PULL       *p_caller,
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
	    p_query->data.quantum_data.num_bytes = FtNetQuantumSizeBytes-(FtNetQuantumSizeBytes%188);
	    XDEBUG_TRACE1_1("OUT p_query->data.quantum_data.num_bytes= %d ",
			    p_query->data.quantum_data.num_bytes);
	    break;

	case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
	    p_query->data.alignment_data.alignment_size = 1;
	    XDEBUG_TRACE3_1("OUT p_query->data.alignment_data.alignment_size= %d ",
			    p_query->data.alignment_data.alignment_size);
    }
    return;
}


/*===========================================================================*/
void FTSRC_FILTER::Read(_in_ MS_DEST_PULL     		*p_caller,
			 _in_ const SRC_PULL_READ_INFO 	*p_params)
{
    FSM_DATA fsm_data;

    fsm_data.p_read_info = p_params;

    Fsm(E_FSM_EVENT_READ,
	&fsm_data);

    return;
}

void FTSRC_FILTER::CancelRead(_in_ MS_DEST_PULL  *p_caller)
{
    Fsm(E_FSM_EVENT_CANCEL_READ, (FTSRC_FILTER::FSM_DATA*)XNULL);
    return;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief 
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void FTSRC_FILTER::SendZeroBytesReadDone()
{
    XDEBUG_DEFINE_FUNC_INFO("SendZeroBytesReadDone");

    DEST_PULL_READ_DONE_INFO    read_done_info;
    MS_STATUS                   ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("IN");

    /* initialize struct */
    memset(&read_done_info, 0, sizeof(read_done_info));

    /* put zero in current header, since we send read done with zero params */
    memset(&m_current_header, 0, sizeof(m_current_header));

    /* notify dest that read was done, with zero bytes */
    m_p_attached_dest->ReadDone(this,
		      ms_status,
		      &read_done_info);
    return;
}

void FTSRC_FILTER::HandleFirstReadDoneEvent(_in_ FLM_RESPONSE 	*p_flm_response)
    /*!<
      \Description: Executes the read requests - accessing the file transfer
      \Parameters:
      \- p_params : The paramaters passed witht he pre-read
      \Returns: Success or failure of the pre-read.
      \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFirstReadDoneEvent");

    XDEBUG_TRACE2_2("IN size==%d, stat=%d", p_flm_response->size, p_flm_response->size);

    m_numBytesToBeRead = m_srcPullInfo.num_bytes - p_flm_response->size;
    /* sanity test */
    MS_ASSERT(m_numBytesToBeRead <= m_srcPullInfo.max_bytes_aux);

    /* set number of content bytes */
    m_current_header.packet_bytes_data = p_flm_response->size;

    XDEBUG_TRACE2_1("filter 0x%x: call FLM_ReadData", this);

    WATCHDOG::BeginOp(flm_watchdog_handle, "FLM_ReadData");

    FLM_ReadData(m_flmObj.handle, m_srcPullInfo.p_dest_aux,
		 m_numBytesToBeRead);
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::Fsm(_in_ FSM_EVENT        event,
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

    XDEBUG_TRACE2_3("p_this 0x%x Received event %s, in state %s",
		    this,
		    FtSrcFsmEventToString(event),
		    FtSrcFsmStateToString(m_state));

    MS_ASSERT(m_state > E_SRC_FT_STATE_INVALID &&
	      m_state < E_SRC_FT_STATE_LAST);

    /* @hack very bizzare that the close event is handled outside the fsm switch.
       closed done event however, is handled in the switch. */
    if (E_FSM_EVENT_CLOSE == event) {
	SetState(E_SRC_FT_STATE_WAITING_CLOSE_DONE);
	HandleCloseEvent();
	return;
    }

    /* sanity check on the received event */
    MS_ASSERT(event >= E_FSM_EVENT_INVALID && event <= E_FSM_EVENT_LAST);

    /*
       Watchdog Note:
       End of watchdog operation is being done
       on the event manager thread, in the state machine:
       a. to avoid semaphore on global param flm_watchdog_handle
       b. the begin_op was done on the event manager, so end is on the
       same thread. (I assume that if FLM thread returned with FlmNotifyXXX,
       the Event Mgr CallNfyFunc will be called as well).
       c. to cancel the watchdog only if the event that arrived matches the
       event that we're waiting for in our state.
    */
    switch (m_state) {
	case E_SRC_FT_STATE_INITIAL:
	    switch (event) {
		case E_FSM_EVENT_OPEN:
		    SetState(E_SRC_FT_STATE_WAITING_OPEN_DONE);
		    HandleOpenEvent();
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_INITIAL");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_WAITING_OPEN_DONE:
	    switch (event) {
		case E_FSM_EVENT_OPEN_DONE:
		    /* End WatchDog operation */
		    WATCHDOG::EndOp(flm_watchdog_handle);

		    if (E_FLM_OK == p_data->p_flm_response->status) {
			SetState(E_SRC_FT_STATE_WAITING_SETOPT_DONE);
			HandleSetOptEvent();
		    } else {
			SetState( E_SRC_FT_STATE_ERROR);
			HandleOpenDoneEvent( p_data->p_flm_response);
		    }
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_OPEN_DONE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_WAITING_SETOPT_DONE:
	    switch (event) {
		case E_FSM_EVENT_SETOPT_DONE:
		    /* End WatchDog operation */
		    WATCHDOG::EndOp(flm_watchdog_handle);
		    MS_STATUS ms_status;		    
		    ms_status = ConvertFLMStatusToMSStatus(p_data->p_flm_response->status);
		/*
		  we need to understand to which state to move. 2 options:
		  1. if the handle is ok and set opt is ok then return job done and move to idle state
		  2. if the handle is valid and set opt returned error then we need special treatment - close the flm session and only then return jo done with status not OK.
		*/
		    
		    
		    if(E_FLM_OK != p_data->p_flm_response->status)
		    {
			SetState(E_SRC_FT_STATE_WAITING_CLOSE_DONE_AFTER_SETOPT_FAILED);
			XDEBUG_ERR1_1("open succeeded but set opt failed. going to close this FLM session. filter 0x%x: call FLM_Close", this);
			/* report begin of operation to watchdog */
			WATCHDOG::BeginOp(flm_watchdog_handle, "FLM_Close");
			FLM_Close(m_flmObj.handle);
			m_flmObj.handle = FLM_UNVALID_HANDLE;
		    }
		    else
		    {
			XDEBUG_TRACE1_0("FLM set opt succeded");
			SetState(E_SRC_FT_STATE_IDLE);
			m_p_item->JobDone(MS_JOB_ID_OPEN_STREAM_FILE, ms_status);
		    }
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_SETOPT_DONE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_WAITING_CLOSE_DONE_AFTER_SETOPT_FAILED:
	    switch (event) 
	    {
		case E_FSM_EVENT_CLOSE_DONE:
		    MS_STATUS ms_status;
		    WATCHDOG::EndOp(flm_watchdog_handle);
		    ms_status = MS_STATUS_ERROR;
		    SetState(E_SRC_FT_STATE_ERROR);		    
		    m_p_item->JobDone(MS_JOB_ID_OPEN_STREAM_FILE, ms_status);
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_CLOSE_DONE_AFTER_SETOPT_FAILED");
		    break;
	    }
	    break;
	case E_SRC_FT_STATE_WAITING_READ_HEADER_DONE:
	    switch (event) {
		case E_FSM_EVENT_READ_HEADER_DONE:
		    /* End WatchDog operation */
		    WATCHDOG::EndOp(flm_watchdog_handle);

		    SetState(E_FLM_OK == p_data->p_flm_response->status ? E_SRC_FT_STATE_IDLE : E_SRC_FT_STATE_ERROR);
		    HandleOpenDoneEvent( p_data->p_flm_response);
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_READ_HEADER_DONE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_IDLE:
	    switch (event) {
		case E_FSM_EVENT_READ:
		    SetState( E_SRC_FT_STATE_WAITING_FIRST_READ_DONE);
		    HandleReadEvent(p_data->p_read_info);
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_IDLE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_WAITING_FIRST_READ_DONE:
	    switch (event) {
		case E_FSM_EVENT_READ_DONE:
		    /* End WatchDog operation */
		    WATCHDOG::EndOp(flm_watchdog_handle);

		    if (XTRUE == IsSecondReadNeeded( p_data->p_flm_response)) {
			SetState(E_SRC_FT_STATE_WAITING_SECOND_READ_DONE);
			HandleFirstReadDoneEvent( p_data->p_flm_response);
		    } else {
			SetState(E_SRC_FT_STATE_IDLE);
			HandleReadDoneEvent( p_data->p_flm_response);
		    }
		    break;
		case E_FSM_EVENT_CANCEL_READ:
		    SetState(E_SRC_FT_STATE_WAITING_ABORT_DONE);
		    HandleCancelReadEvent();
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_FIRST_READ_DONE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_WAITING_SECOND_READ_DONE:
 	    switch (event) {
		case E_FSM_EVENT_READ_DONE:
		    /* End WatchDog operation */
		    WATCHDOG::EndOp(flm_watchdog_handle);

		    SetState( E_SRC_FT_STATE_IDLE);
		    HandleReadDoneEvent( p_data->p_flm_response);
		    break;
		case E_FSM_EVENT_CANCEL_READ:
		    SetState( E_SRC_FT_STATE_WAITING_ABORT_DONE);
		    HandleCancelReadEvent();
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_SECOND_READ_DONE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_WAITING_ABORT_DONE:
	    switch (event) {
		case E_FSM_EVENT_CANCEL_READ_DONE:
		    /* End WatchDog operation */
		    WATCHDOG::EndOp(flm_watchdog_handle);

 		    XDEBUG_TRACE1_0("Read aborted, no more read calls allowed");
		    SetState(E_SRC_FT_STATE_ABORTED);
		    SendZeroBytesReadDone();
		    break;
		case E_FSM_EVENT_READ_DONE:
		    /* don't cancel the watchdog, since
		       it is not on "read" operation */
		    /* ignore and continue to wait for abort callback */
		    XDEBUG_WARN2_0("Ignoring read done while waiting for abort notification");
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_ABORT_DONE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_ABORTED: /* nothing allowed at aborted state except for close
					which is handled earlier */
	    switch (event) {
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_ABORTED");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_WAITING_CLOSE_DONE:
	    switch (event) {
		case E_FSM_EVENT_CLOSE_DONE:
		    /* End WatchDog operation */
		    WATCHDOG::EndOp(flm_watchdog_handle);

		    SetState(E_SRC_FT_STATE_CLOSED);
		    HandleCloseDoneEvent( p_data->p_flm_response);
		    break;
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_WAITING_CLOSE_DONE");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_CLOSED:
	    switch (event) {
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_CLOSED");
		    break;
	    }
	    break;

	case E_SRC_FT_STATE_ERROR:
	    switch (event) {
		default:
		    MS_ASSERT_ZERO("Unexepected event in " "E_SRC_FT_STATE_ERROR");
		    break;
	    }
	    break;

	default:
	    MS_ASSERT_ZERO("Unknown state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::SetState(_in_ SRC_FT_STATE state)
/*!<
  \Description: Sets the state for the finite state machine
  \Parameters:
  \- state : The new state
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");

    XDEBUG_TRACE2_3("p_this 0x%x changing from state %s to %s",
		    this,
		    FtSrcFsmStateToString(m_state),
		    FtSrcFsmStateToString(state));
    m_state = state;

    return;
}
XBOOL FTSRC_FILTER::IsSecondReadNeeded(_in_ FLM_RESPONSE  *p_flm_response)
/*!<
  \Description: Checks if the second read is needed
  \Parameters:
  \- p_this : Pointer to our object
  \- p_params : The paramaters passed witht he pre-read
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    return (E_FLM_OK == p_flm_response->status) &&
	(XNULL != m_srcPullInfo.p_dest_aux) &&
	(m_numBytesToBeRead == p_flm_response->size) &&
	(m_srcPullInfo.num_bytes > p_flm_response->size) ? XTRUE : XFALSE;
}


void FTSRC_FILTER::HandleOpenEvent()
/*!<
  \Description: Executes the open requests - openning the file transfer
  \Parameters:
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenEvent");
    
    XDEBUG_TRACE1_1("filter 0x%x: call FLM_Open", this);
    
    /* report begin of operation to watchdog */
    WATCHDOG::BeginOp(flm_watchdog_handle, "FLM_Open");
    
    FLM_Open(&m_flmObj);

}
void FTSRC_FILTER::HandleOpenDoneEvent(_in_ const FLM_RESPONSE 	*p_params)
/*!<
  \Description: Analyzes the response from the ftm and posts it
  \Parameters:
  \Returns:
  \*---------------------------------------------------------------------------*/

{
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("HandleOpenDoneEvent");

    if (m_flmObj.handle != FLM_UNVALID_HANDLE)
    {
	ms_status = ConvertFLMStatusToMSStatus(p_params->status);
    }
    else
    {
	ms_status = MS_STATUS_ERROR;
	XDEBUG_ERR1_1("FLM_Open returned invalid handle! status=%d", p_params->status);
	MS_ASSERT_ZERO("FLM_Open returned invalid handle! cannot resolve "
		       "FLM error code!!");
    }

    m_p_item->JobDone(MS_JOB_ID_OPEN_STREAM_FILE, ms_status);
}
void FTSRC_FILTER::HandleSetOptEvent()
/*!<
  \Description: Executes the set opt requests - set transfer options
  \Parameters:
  \- p_this : Pointer to our object
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    ITEM_VARIABLE               source_var;
    ITEM_VARIABLE               length_var;
    ITEM_VARIABLE               offset_var;
    ITEM_VARIABLE               timeout_var;
    XI64			end_offset;
    XLONG			phigh_start;
    XULONG			plow_start;
    XLONG			phigh_end;
    XULONG			plow_end;
    char                        offset_str[MAX_RANGE_LENGTH];
    MS_STATUS                   ms_status = MS_STATUS_OK;
    int                         timeout = 0;
 
    XDEBUG_DEFINE_FUNC_INFO("HandleSetOptEvent");

    /* get src file name */
    m_flmOptList.count = 0;
    memset(&source_var, 0, sizeof(source_var));
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_FILE_NAME,
	&source_var);
    m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_URL;
    m_flmOptList.optValues[m_flmOptList.count].value = (void*)source_var.u.source_file.p_name;
    m_flmOptList.count ++;

    /*get the timeout if it is not -1that means timeout was not given by client */
    m_p_item->GetVariable(
		     E_ITEM_VAR_TYPE_SERVER_TIMEOUT,
		     &timeout_var);
    timeout = timeout_var.u.server_timeout.timeout;
    if (timeout != -1)
    {
	XDEBUG_TRACE1_1("Got timout= %d", timeout);
    }
    else /*timeout is -1 which means it was not set */
    {
	XDEBUG_WARN1_0("Timeout was not given by client - not performing set opt on timeout ");
    }
    /*set the timeout if it is not -1that means timeout was not given by client */
    if (timeout != -1)
    {
	m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_TIMEOUT;
	m_flmOptList.optValues[m_flmOptList.count].value = (void*)timeout;
	m_flmOptList.count ++;
    }

    /* setting the session type in order to let FLM set the right streaming priority */
    m_flm_session_type = FLM_SESSION_TYPE_PDL;
    m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_SESSION_TYPE;
    m_flmOptList.optValues[m_flmOptList.count].value = (void*)&m_flm_session_type;
    m_flmOptList.count ++;

    memset(&length_var, 0, sizeof(length_var));
    m_p_item->GetVariable(
		     E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_LENGTH,
		     &length_var);

    if (XI64Equal0(&length_var.u.download_length.length64) == XFALSE)
    {
	memset(&offset_var, 0, sizeof(offset_var));
	m_p_item->GetVariable(
			 E_ITEM_VAR_TYPE_DOWNLOAD_SOURCE_OFFSET,
			 &offset_var);
	XI64Add(&end_offset, &offset_var.u.download_offset.offset64, &length_var.u.download_length.length64);
	XI64Sub(&end_offset, &end_offset, &ms_one64); /*ILYA added this, CQs 660337 and perhaps also 531807 and 662093 and 531771 and 660281 and 650311*/
	XDEBUG_TRACE1_5("p_this=0x%x, end_offset=[%d, %lu], start_offset=[%d, %lu].",
			this,
			MSUTILS::XI64Hi(&end_offset),
			MSUTILS::XI64Low(&end_offset),
			MSUTILS::XI64Hi(&offset_var.u.download_offset.offset64),
			MSUTILS::XI64Low(&offset_var.u.download_offset.offset64));

        /* check if we really need XI64 bit convertion to string,
	   or the ranges is less than 4GB */
	XI64GetLong(&end_offset, &phigh_end, &plow_end);
        XI64GetLong(&offset_var.u.download_offset.offset64, &phigh_start, &plow_start);

	if ((phigh_end == 0) && (phigh_start == 0))
	{
	    /* no need to convert 64 bit to string */
	    sprintf(m_flmRangeRequest, "%lu-%lu",plow_start, plow_end); /*removed -1 here after added XI64Sub ms_one64 above*/
	}
	else /* 64 bit conversion to string is required */
	{
	    /* make sure that the XI64 number is not negative */
            if ((phigh_end < 0) || (phigh_start < 0))
            {
		XDEBUG_ERR1_2("start or end range are negative: start=%d, end=%d",
			      phigh_start,
			      phigh_end);
		MS_ASSERT_ZERO("Failed to set range! start or end range are negative");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }

	    /* set the requested range string, in format: start_offset-end_offset */
	    memset(offset_str, 0, MAX_RANGE_LENGTH);
	    MSUTILS::XI64ToDecimalStr(offset_str,
				     &offset_var.u.download_offset.offset64,
				     MAX_RANGE_LENGTH);
	    sprintf(m_flmRangeRequest, "%s-", offset_str);

	    memset(offset_str, 0, MAX_RANGE_LENGTH);
	    MSUTILS::XI64ToDecimalStr(offset_str,
				     &end_offset,
				     MAX_RANGE_LENGTH);
	    /* verify that the string doesn't exceed MAX_RANGE_LENGTH */
            if ((strlen(m_flmRangeRequest) + strlen(offset_str)) >=
		MAX_RANGE_LENGTH)
            {
		XDEBUG_ERR1_1("Failed to convert range to string! range is longer "
			      "than %d",
			      MAX_RANGE_LENGTH);
		MS_ASSERT_ZERO("Failed to convert range to string");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }

	    strncat(m_flmRangeRequest, offset_str, (strlen(offset_str)+1));
	}

	XDEBUG_TRACE1_1("flmRangeRequest=%s", m_flmRangeRequest);

	m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_RANGE;
	m_flmOptList.optValues[m_flmOptList.count].value = m_flmRangeRequest;
	m_flmOptList.count++;
    }

    XDEBUG_TRACE1_1("filter 0x%x: call FLM_SetOpt", this);

    /* report begin of operation to watchdog */
    WATCHDOG::BeginOp(flm_watchdog_handle, "FLM_SetOpt");

    FLM_SetOpt(m_flmObj.handle, &m_flmOptList);

XDEBUG_EXIT_POINT:

    if (ms_status != MS_STATUS_OK)
    {
	/* if we got here, the FLM_SetOpt wasn't called, so need to
	   return to item with error status */
	m_p_item->JobDone(MS_JOB_ID_OPEN_STREAM_FILE, ms_status);
    }

    return;
}
void FTSRC_FILTER::HandleCloseEvent()
/*!<
  \Description: Executes the open requests - openning the file transfer
  \Parameters:
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCloseEvent");

    XDEBUG_TRACE1_1("filter 0x%x: call FLM_Close", this);


    /* report begin of operation to watchdog */
    WATCHDOG::BeginOp(flm_watchdog_handle, "FLM_Close");

    FLM_Close(m_flmObj.handle);

    m_flmObj.handle = FLM_UNVALID_HANDLE;
}

void FTSRC_FILTER::HandleCloseDoneEvent(_in_ const FLM_RESPONSE *p_params)
/*!<
  \Description: Analyzes the response from the ftm and posts it
  \Parameters:
  \- p_this : Pointer to our object
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    /*MS_STATUS ms_status = MS_STATUS_OK;*/

    XDEBUG_DEFINE_FUNC_INFO("HandleCloseDoneEvent");

    m_flmObj.handle = FLM_UNVALID_HANDLE;

    m_p_item->JobUndone(MS_JOB_ID_OPEN_STREAM_FILE);
}


void FTSRC_FILTER::HandleReadEvent(_in_ const SRC_PULL_READ_INFO 	*p_params)
/*!<
  \Description: Executes the read requests - accessing the file transfer
  \Parameters:
  \- p_params : The paramaters passed witht he pre-read
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");

    XDEBUG_TRACE2_5("IN p_dest= %#x p_dest_aux= %#x num_bytes=%d, "
		    "max_bytes=%d, max_byte_aux=%d",
		    p_params->p_dest,
		    p_params->p_dest_aux,
		    p_params->num_bytes,
		    p_params->max_bytes,
		    p_params->max_bytes_aux);

    /* sanity test */
    MS_ASSERT(p_params->num_bytes <= p_params->max_bytes + p_params->max_bytes_aux);

    /* initialze current_header for next read */
    memset(&m_current_header, 0, sizeof(m_current_header));

    memcpy(&m_srcPullInfo, p_params, sizeof(SRC_PULL_READ_INFO));
    m_numBytesToBeRead = MIN(p_params->num_bytes, p_params->max_bytes);

    XDEBUG_TRACE2_1("filter 0x%x: call FLM_ReadData",this);


    /* report begin of operation to watchdog */
    WATCHDOG::BeginOp(flm_watchdog_handle, "FLM_ReadData");

    FLM_ReadData(m_flmObj.handle, p_params->p_dest,
		 m_numBytesToBeRead);
}

void FTSRC_FILTER::HandleCancelReadEvent()
/*!<
  \Description: Will ask FLM to abort the read and will wait for
  the aborted callback.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadEvent");

    XDEBUG_TRACE1_0("");

     /*
       End WatchDog operation - End the read operation!!!
       this is being done on the event manager thread:
       a. to avoid semaphore on global param flm_watchdog_handle
       b. the begin_op was done on the event manager, so end is on the
          same thread. (I assume that if FLM thread returned with FlmNotifyXXX,
	  the Event Mgr CallNfyFunc will be called as well).
    */
    WATCHDOG::EndOp(flm_watchdog_handle);

    /* register new operation of abort */
    WATCHDOG::BeginOp(flm_watchdog_handle, "FLM_Abort");

    FLM_Abort(m_flmObj.handle);
}

void FTSRC_FILTER::HandleReadDoneEvent(_in_ const FLM_RESPONSE 	*p_params)
/*!<
  \Description: Analyzes the response from the flm and posts a read-done
  \Parameters:
  \- p_params: Pointer to the response struct of the FLM
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");

    DEST_PULL_READ_DONE_INFO    read_done_info;
    MS_STATUS                   ms_status = MS_STATUS_OK;
    ITEM_VARIABLE               item_variable;
    int                         num_packets_downloaded;
    XI64                        num_packets_downloaded64;

    XDEBUG_TRACE3_0("IN");

    /* initialize struct */
    memset(&read_done_info, 0, sizeof(read_done_info));

    /* Hope we get a good result from file transfer ... */
    if ((E_FLM_OK == p_params->status) || (E_FLM_EOF == p_params->status)) {
	/* update number of bytes read if less bytes were copied */
	if ((p_params->size != m_numBytesToBeRead)
	    && (E_FLM_EOF != p_params->status)) {
	    XERR_RAISE(ms_status, MS_STATUS_NETWORK_ERROR);
	}

	m_current_header.packet_bytes_data =
	    m_current_header.packet_bytes_data + p_params->size;

	/* set header's first packet number */
	m_current_header.first_packet_number =
	    m_current_packet_num64;

	/* determine whether this is a data file */
	memset (&item_variable, 0, sizeof(item_variable));
	m_p_item->GetVariable(
			 E_ITEM_VAR_TYPE_IS_DATA_FILE,
			 &item_variable);
	if (item_variable.u.is_data_file.result)
	{
	    /*
	      In data files, the atomic unit is one byte. Therefore we should
	      increment the packet number for each downloaded byte.
	      @sa GetAtomicUnitSize in buffer pump
	      @todo make this a common function available to all filters.
	    */
	    num_packets_downloaded = m_current_header.packet_bytes_data;
	}
	else /* stream file */
	{
	    /*
	       In stream files, we should download full packets only -
	       if not calucation is a bit more complicated
	    */
	    MS_ASSERT(m_current_header.packet_bytes_data %
		      m_p_item->GetPacketSize() == 0);

	    /* calculate the number of TS packets downloaded */
	    num_packets_downloaded = m_current_header.packet_bytes_data /
		m_p_item->GetPacketSize();
	}

	/* advance the packet number by the number of downloaded packets */
	XI64SetLong(&num_packets_downloaded64, 0, num_packets_downloaded);
	XI64Add(&m_current_packet_num64,
		&m_current_packet_num64,
		&num_packets_downloaded64);

	/* set EOF flags */
	if (E_FLM_EOF == p_params->status) {
	    XDEBUG_TRACE2_2("read: %d expected %d",
			    p_params->size, m_current_header.packet_bytes_data);

	    /* set eof flag */
	    m_current_header.is_end_of_file = XTRUE;

	    XDEBUG_TRACE3_1("Filter 0x%x Reached edge", this);
	}
    } else {
	/* There was an error from the FLM */
	m_current_header.packet_bytes_data = 0;
	ms_status = ConvertFLMStatusToMSStatus( p_params->status);
	XERR_RAISE(ms_status, ms_status);
    }

XDEBUG_EXIT_POINT:
    /* set read_done header */
    read_done_info.header = m_current_header;
    m_p_attached_dest->ReadDone(this,ms_status,&read_done_info);
}

    

void FTSRC_FILTER::HandleOpenStreamFileJob( uint32_t        job_id,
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

    FTSRC_FILTER   *p_this = (FTSRC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_STREAM_FILE);

    switch (operation) {
	case E_JOB_OPERATION_DO:
	    p_this->Fsm(E_FSM_EVENT_OPEN,(FTSRC_FILTER::FSM_DATA*)XNULL);
	    break;
	case E_JOB_OPERATION_UNDO:
	    p_this->Fsm(E_FSM_EVENT_CLOSE, (FTSRC_FILTER::FSM_DATA*)XNULL);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

void FTSRC_FILTER::SendToFsm(EVENTMGR_NFY_DATA* data, FSM_EVENT event)
{
    FSM_DATA fsm_data;
    EVENT_MGR_FTSRC_ARGS args;
    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendToFsm");
    
    MS_ASSERT(data->type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    args = *(EVENT_MGR_FTSRC_ARGS*)data->data.nfy_requested_data.p_arg;
    MS_ASSERT(data->data.nfy_requested_data.arg_size == sizeof(args));
    
    fsm_data.p_flm_response = &args.response;
    args.p_this->Fsm(event, &fsm_data);
}


void FTSRC_FILTER::FlmNotifyOpen(FLM_CallbackObject* cb, FLM_STATUS stat)
/*!<
  \Description: Called by the FLM on open completion. Redirect the notification
  \			to the filter
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyOpen");

    EVENT_MGR_FTSRC_ARGS args;

    XDEBUG_TRACE1_0("callback arrived");

    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args.response.size = 0;
    args.response.status = stat;

    EVENTMGR::CallNfyFunc(&FlmNotifyOpenServant, 0, &args, sizeof(args));
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyOpenServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM on open completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyOpenServant");

    XDEBUG_TRACE3_0("callback arrived");

   SendToFsm(&data, E_FSM_EVENT_OPEN_DONE);
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyClose(FLM_CallbackObject* cb, FLM_STATUS stat)
/*!<
  \Description: Called by the FLM on close completion. Redirect the notification
  \			to the filter
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyClose");

    EVENT_MGR_FTSRC_ARGS args;

    XDEBUG_TRACE1_0("callback arrived");

    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args.response.size = 0;
    args.response.status = stat;

    EVENTMGR::CallNfyFunc(&FlmNotifyCloseServant, 0, &args, sizeof(args));
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyCloseServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM on close completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyCloseServant");

    SendToFsm(&data, E_FSM_EVENT_CLOSE_DONE);
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifySetOpt(FLM_CallbackObject* cb, FLM_STATUS stat)
/*!<
  \Description: Called by the FLM on set option completion. Redirect the notification
  \			to the filter
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifySetOpt");

    EVENT_MGR_FTSRC_ARGS args;

    XDEBUG_TRACE1_0("callback arrived");
    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args.response.size = 0;
    args.response.status = stat;

    EVENTMGR::CallNfyFunc(&FlmNotifySetOptServant, 0, &args, sizeof(args));
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifySetOptServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM on set opt completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifySetOptServant");

    SendToFsm(&data, E_FSM_EVENT_SETOPT_DONE);
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyGetInfo(FLM_CallbackObject* cb, FLM_STATUS stat)
/*
  \Description: Called by the FLM on get info completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyGetInfo");

    EVENT_MGR_FTSRC_ARGS args;
    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args.response.size = 0;
    args.response.status = stat;

    EVENTMGR::CallNfyFunc(&FlmNotifyGetInfoServant, 0, &args, sizeof(args));
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyGetInfoServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM on get info completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyGetInfoServant");

    EVENT_MGR_FTSRC_ARGS       args;
    FTSRC_FILTER              *p_this = NULL;
    MS_FILE_TRANSFER_INFO_TYPE ft_info_type = MS_FILE_TRANSFER_INFO_TYPE_INVALID;
    MS_STATUS                  ms_status = MS_STATUS_OK;

    MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    args = *(EVENT_MGR_FTSRC_ARGS*)data.data.nfy_requested_data.p_arg;
    MS_ASSERT(data.data.nfy_requested_data.arg_size == sizeof(args));

    p_this = (FTSRC_FILTER *)args.p_this;

    /* verify that the info type is as expected.
       @note For now we support only URL info. To be removed when support to
       other info is added. */
    MS_XERR_AB(p_this->m_flmInfoList.infoValues[0].info ==
	       E_FLM_INFO_REDIRECTED_URL);

    /* set the type of info */
    ft_info_type = p_this->ConvertFlmInfoTypeToMsFileTransferType(
	p_this->m_flmInfoList.infoValues[0].info);

    XDEBUG_TRACE1_2("info list: size=%d(expected:1), info_type=%d.",
		    p_this->m_flmInfoList.count,
		    ft_info_type);

    /* get the status from FLM */
    ms_status = p_this->ConvertFLMStatusToMSStatus( args.response.status);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    MS_XERR_AB((ft_info_type > MS_FILE_TRANSFER_INFO_TYPE_INVALID) &&
	       (ft_info_type < MS_FILE_TRANSFER_INFO_TYPE_LAST));

    switch(ft_info_type)
    {
	case MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL:
	    /*
	       @note No need to copy the url from filter to item's out params.
	       note that the filter flmInfoList.infoValues[0] is pointing to
	       item out_params. See function FTSRC_GetFileTransferInfo().
	    */

            /* make sure that there is null termination of the string */
	    ((char *)(p_this->m_flmInfoList.infoValues[0].value))[MS_MAX_HTTP_URL_LEN-1]
		= '\0';

	    XDEBUG_TRACE1_2("flmInfoList url=[%s], max_size=%d.",
			    p_this->m_flmInfoList.infoValues[0].value,
			    MS_MAX_HTTP_URL_LEN);
	    break;

	case MS_FILE_TRANSFER_INFO_TYPE_INVALID:
	case MS_FILE_TRANSFER_INFO_TYPE_LAST:
	    ms_status = MS_STATUS_ERROR;
	    MS_ASSERT_ZERO("info type not supported");
	    break;
    }

XDEBUG_EXIT_POINT:
    p_this->m_p_item->GetFileTransferInfoDone(
	ft_info_type,
	ms_status);
    return;
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyReadHeader(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat)
/*!<
  \Description: Called by the FLM on read header completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyReadHeader");

    EVENT_MGR_FTSRC_ARGS args;

    MS_ASSERT_ZERO("FLM_ReadHeader is never called in current code!");
    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args.response.size = size;
    args.response.status = stat;

    EVENTMGR::CallNfyFunc(&FlmNotifyReadHeaderServant, 0, &args, sizeof(args));
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyReadHeaderServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM on read header completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyReadHeaderServant");

    SendToFsm(&data, E_FSM_EVENT_READ_HEADER_DONE);
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyReadData(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat)
/*
  \Description: Called by the FLM on read data completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyReadData");

    EVENT_MGR_FTSRC_ARGS args;

    XDEBUG_TRACE3_0("callback arrived");
    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args.response.size = size;
    args.response.status = stat;

    EVENTMGR::CallNfyFunc(&FlmNotifyReadDataServant, 0, &args, sizeof(args));
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyReadDataServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM on set opt completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyReadDataServant");

    SendToFsm(&data, E_FSM_EVENT_READ_DONE);
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyAbort(FLM_CallbackObject* cb, FLM_STATUS stat)
/*
  \Description: Called by the FLM on abort completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyAbort");

    EVENT_MGR_FTSRC_ARGS args;

    XDEBUG_TRACE1_0("callback arrived");
    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args.response.size = 0;
    args.response.status = stat;

    EVENTMGR::CallNfyFunc(&FlmNotifyAbortServant, 0, &args, sizeof(args));
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyAbortServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM on abort completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyAbortServant");
    XDEBUG_TRACE1_0("callback arrived");
    SendToFsm(&data, E_FSM_EVENT_CANCEL_READ_DONE);
}

/*---------------------------------------------------------------------------*/
void FTSRC_FILTER::FlmNotifyError(FLM_CallbackObject* cb, FLM_STATUS stat)
/*
  \Description: Called by the FLM on general error occurs
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyError");
    EVENT_MGR_FTSRC_ARGS args;
    XDEBUG_TRACE1_0("callback arrived");
    args.p_this = (FTSRC_FILTER*)cb->privateData;
    args. response.size = 0;
    args. response.status = stat ;

/*#ifdef _MSC_VER*/
    EVENTMGR::CallNfyFunc(&FlmNotifyErrorServant, 0, &args, sizeof(args));
/*#else
  EVENTMGR_CallNfyFunc_Sync(&FlmNotifyErrorServant, 0, &args, sizeof(args));
  #endif*/
}

/*---------------------------------------------------------------------------*/
 void FTSRC_FILTER::FlmNotifyErrorServant(EVENTMGR_NFY_DATA data)
/*!<
  \Description: Called by the FLM when general transfer error occurs
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyErrorServant");
    XDEBUG_TRACE1_0("callback arrived");

    SendToFsm(&data, E_FSM_EVENT_READ_DONE);
}



/*---------------------------------------------------------------------------*/
MS_STATUS FTSRC_FILTER::ConvertFLMStatusToMSStatus(FLM_STATUS    flm_stat)
/*!<
  \Description: returns an MS_STATUS matching the given FLM status.
  \Parameters:
  \- p_this: Pointer to the file transfer filter
  \- flm_stat : the FLM status ocde to convert
  \Returns: an MS_STATUS matching the given FLM status.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertFLMStatusToMSStatus");

    MS_STATUS ms_status = MS_STATUS_OK;
    FLM_STATUS flm_stat_temp; /* just for return value of conversion func */
    XSTATUS xstatus = XSTATUS_OK;

    if (E_FLM_OK != flm_stat)
    {
	if (m_flmObj.handle != FLM_UNVALID_HANDLE)
	{
	    flm_stat_temp = FLM_GetExtendedErrorCode(m_flmObj.handle,
						     &xstatus);
	    MS_ASSERT(flm_stat_temp == E_FLM_OK);
	    ms_status = ConvertXStatusToMSStatus(xstatus);
	}
	else
	{
	    XDEBUG_ERR1_1("Filter 0x%x: error occured but handle is not valid! "
			  "Cannot extract the FLM error code!",
			  this);
	    ms_status = MS_STATUS_ERROR;
	}
    }

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_2("Filter 0x%x an %s occured",
		      this,
		      MS_COMMON::StatusToString(ms_status));
    }

    /* return converted status */
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS FTSRC_FILTER::ConvertXStatusToMSStatus(XSTATUS status)
/*!<
  \Description: returns an MS_STATUS matching the given xstatus.
  \Parameters:
  \- p_this: Pointer to the file transfer filter
  \Pre: should only be called for XSTATUS carying error code
  \Returns: an MS_STATUS matching the given xstatus.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertXStatusToMSStatus");

    switch (status)
    {
	case XSTATUS_IP_IMPORT_BAD_FILE:
	    return MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE;

	case XSTATUS_IP_USER_ABORT:
	    return MS_STATUS_NETWORK_IP_USER_ABORT;

	case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
	    return MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;

	case XSTATUS_IP_ERR_BAD_REQUEST:
	    return MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;

	case XSTATUS_IP_ERR_NAME_LOOKUP_FAILED:
	    return MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED;

	case XSTATUS_IP_ERR_NO_DATA:
	    return MS_STATUS_NETWORK_IP_ERR_NO_DATA;

	case XSTATUS_IP_ERR_PROTO_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR;

	case XSTATUS_IP_ERR_CONNECTION_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR;

	case XSTATUS_IP_ERR_TCP_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_TCP_ERROR;

	case XSTATUS_IP_ERR_CONTENT_GONE:
	    return MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE;

	case XSTATUS_IP_ERR_CONTENT_NOT_FOUND:
	    return MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;

	case XSTATUS_IP_ERR_INVALID_URL:
	    return MS_STATUS_NETWORK_IP_ERR_INVALID_URL;

	case XSTATUS_IP_ERR_OBJECT_REDIRECTED:
	    return MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED;

	case XSTATUS_IP_ERR_INTERNAL:
	    return MS_STATUS_NETWORK_IP_ERR_INTERNAL;

	case XSTATUS_IP_ERR_SERVER_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;

	case XSTATUS_IP_ERR_UNSPECIFIED:
	    return MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED;

	case XSTATUS_IP_ERR_IP_NETWORK_DOWN:
	    return MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN;

	case XSTATUS_IP_ERR_CONNECTION_REFUSED:
	    return MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;

	case XSTATUS_IP_ERR_CA_BAD_CARD:
	    return MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD;

	case XSTATUS_IP_ERR_CA_CONTENT_ERROR:
	    return MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR;

	case XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND:
	    return MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND;

	case XSTATUS_IP_ERR_CA_INTERNAL:
	    return MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL;

	default:
	    MS_ASSERT_ZERO("Xstatus error not recognized");
	    break;
    }

    /* If we could not identify specific error - just return general error */
    return MS_STATUS_NETWORK_ERROR;
}

/*---------------------------------------------------------------------------*/
MS_FILE_TRANSFER_INFO_TYPE FTSRC_FILTER::ConvertFlmInfoTypeToMsFileTransferType(
    FLM_INFO flm_type)
/*!<
  \Description: convert FLM info type to MS info type
  \Parameters:
  \- flm_type : info type from FLM
  \Returns: MS info type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertFlmInfoTypeToMsFileTransferType");

    switch(flm_type) {
	case E_FLM_INFO_REDIRECTED_URL:
	    return MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL;

	case E_FLM_INFO_RESPONSE_CODE:
	case E_FLM_INFO_FILETIME:
	case E_FLM_INFO_TOTAL_TIME:
	case E_FLM_INFO_SIZE_UPLOAD:
	case E_FLM_INFO_SIZE_DOWNLOAD:
	case E_FLM_INFO_HEADER_SIZE:
	case E_FLM_INFO_REQUEST_SIZE:
	case E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD:
	case E_FLM_INFO_CONTENT_LENGTH_UPLOAD:
	case E_FLM_INFO_CONTENT_TYPE:
	case E_FLM_INFO_UNDEF:
	    MS_ASSERT_ZERO("Unsupported FLM info type");
	    return MS_FILE_TRANSFER_INFO_TYPE_INVALID;

	case E_FLM_INFO_LAST:
	    MS_ASSERT_ZERO("Invalid FLM info type");
	    return MS_FILE_TRANSFER_INFO_TYPE_LAST;
    }

    MS_ASSERT_ZERO("Invalid FLM_INFO type");
    return MS_FILE_TRANSFER_INFO_TYPE_INVALID;
}

/*---------------------------------------------------------------------------*/
MS_STATUS FTSRC_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Parameters: none
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status;

    /* load quantum size for net download */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	"FtNetQuantumSizeBytes",
	&FtNetQuantumSizeBytes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char * FTSRC_FILTER::FtSrcFsmEventToString(_in_ FSM_EVENT src_ft_fsm_event)
/*!<
  \Description: returns a string representation of a FSM_EVENT
  \Parameters:
  \- src_ft_fsm_event: a FSM_EVENT
  \Returns: a string matching the src_ft_fsm_event
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FtSrcFsmEventToString");

    switch(src_ft_fsm_event) {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	case E_FSM_EVENT_OPEN:
	    return "E_FSM_EVENT_OPEN";
	case E_FSM_EVENT_OPEN_DONE:
	    return "E_FSM_EVENT_OPEN_DONE";
	case E_FSM_EVENT_SETOPT_DONE:
	    return "E_FSM_EVENT_SETOPT_DONE";
	case E_FSM_EVENT_GETINFO_DONE:
	    return "E_FSM_EVENT_GETINFO_DONE";
	case E_FSM_EVENT_READ_HEADER_DONE:
	    return "E_FSM_EVENT_READ_HEADER_DONE";
	case E_FSM_EVENT_READ:
	    return "E_FSM_EVENT_READ";
	case E_FSM_EVENT_READ_DONE:
	    return "E_FSM_EVENT_READ_DONE";
	case E_FSM_EVENT_CANCEL_READ:
	    return "E_FSM_EVENT_CANCEL_READ";
	case E_FSM_EVENT_CANCEL_READ_DONE:
	    return "E_FSM_EVENT_CANCEL_READ_DONE";
	case E_FSM_EVENT_CLOSE:
	    return "E_FSM_EVENT_CLOSE";
	case E_FSM_EVENT_CLOSE_DONE:
	    return "E_FSM_EVENT_CLOSE_DONE";
	case E_FSM_EVENT_ERROR:
	    return "E_FSM_EVENT_ERROR";
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char * FTSRC_FILTER::FtSrcFsmStateToString(_in_ SRC_FT_STATE src_ft_fsm_state)
/*!<
  \Description: returns a string representation of a SRC_FT_STATE
  \Parameters:
  \- src_ft_fsm_state : a SRC_FT_STATE
  \Returns: a string matching the src_ft_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FtSrcFsmStateToString");

    switch(src_ft_fsm_state) {
	case E_SRC_FT_STATE_INVALID:
	    return "E_SRC_FT_STATE_INVALID";
	case E_SRC_FT_STATE_INITIAL:
	    return "E_SRC_FT_STATE_INITIAL";
	case E_SRC_FT_STATE_WAITING_OPEN_DONE:
	    return "E_SRC_FT_STATE_WAITING_OPEN_DONE";
	case E_SRC_FT_STATE_WAITING_SETOPT_DONE:
	    return "E_SRC_FT_STATE_WAITING_SETOPT_DONE";
	case E_SRC_FT_STATE_WAITING_READ_HEADER_DONE:
	    return "E_SRC_FT_STATE_WAITING_READ_HEADER_DONE";
	case E_SRC_FT_STATE_IDLE:
	    return "E_SRC_FT_STATE_IDLE";
	case E_SRC_FT_STATE_WAITING_FIRST_READ_DONE:
	    return "E_SRC_FT_STATE_WAITING_FIRST_READ_DONE";
	case E_SRC_FT_STATE_WAITING_SECOND_READ_DONE:
	    return "E_SRC_FT_STATE_WAITING_SECOND_READ_DONE";
	case E_SRC_FT_STATE_WAITING_ABORT_DONE:
	    return "E_SRC_FT_STATE_WAITING_ABORT_DONE";
	case E_SRC_FT_STATE_ABORTED:
	    return "E_SRC_FT_STATE_ABORTED";
	case E_SRC_FT_STATE_WAITING_CLOSE_DONE:
 	    return "E_SRC_FT_STATE_WAITING_CLOSE_DONE";
	case E_SRC_FT_STATE_CLOSED:
	    return "E_SRC_FT_STATE_CLOSED";
	case E_SRC_FT_STATE_ERROR:
	    return "E_SRC_FT_STATE_ERROR";
	case E_SRC_FT_STATE_LAST:
	    return "E_SRC_FT_STATE_LAST";
	case E_SRC_FT_STATE_WAITING_CLOSE_DONE_AFTER_SETOPT_FAILED:
	    return "E_SRC_FT_STATE_WAITING_CLOSE_DONE_AFTER_SETOPT_FAILED";
    }

    MS_ASSERT_ZERO("Invalid SRC_FT_STATE to print");
    return "Illegal SRC_FT_STATE";
}
#endif /*#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
