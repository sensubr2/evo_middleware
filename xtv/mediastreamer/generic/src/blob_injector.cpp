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

/** @addtogroup blob_injector blob_injector
 * @{
 */
/**
 * 
 * @file   blob_injector.cpp
 * @author Amiel Fisher
 * @date   Wed Feb 22 16:18:12 2012
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/blob_injector.mdl"> Link to FSM diagram </a> \endhtmlonly
 */


/* project include files */
extern "C" {
#include "ms_xdebug.h"
}
#include "ms_common.hpp"
extern "C" {
#include "graphs.h"
#include "mdi_server.h"
#include "ms_port.h"
#include "config_mgr.h"
#include "ms_port_vfs.h"
}

#include "ms_utils.hpp"
#include "item_mgr.hpp"
#include "item.hpp"
#include "blob_injector.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "memory_mgr.hpp"  /* for memory allocation */

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_BLOB_INJECTOR_FILE_ID, "BLOB_INJECTOR");


#define POLYNOMIAL 0x04c11db7L
#define TYPICAL_STREAM_BITRATE_BPS 2*1024*1024 /* in the beginning of the streaming we still don't have a stream
						  bitrate statistic so we're assunmming bitrate of 2Mbps */

XLONG 	BLOB_INJECTOR_FILTER::MaxLocalRecordings;	/* max num of recording PMT blob buffers */
XULONG 	BLOB_INJECTOR_FILTER::FileSystemAlignment = 0;
XULONG 	BLOB_INJECTOR_FILTER::DiskSectorSize 	  = 0;
XLONG  	BLOB_INJECTOR_FILTER::MaxRecordingPMTBufferSize;

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS BLOB_INJECTOR_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BLOB_INJECTOR_Init");

    MS_STATUS  status = MS_STATUS_OK;
    
    XDEBUG_TRACE2_0("IN");    
    
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* init (declare memory) for the blob buffers for all blob injectors filters*/
    status = InitBlobsBuffers();
    MS_XERR_AB(status == MS_STATUS_OK);    
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_ALLOCATE_PMT_BLOB_BUFFER,
				   E_MS_FILTER_TYPE_BLOB_INJECTOR,
				   HandleAllocatePmtRecordingBlobBufferJob);      
    
XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
void BLOB_INJECTOR_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BLOB_INJECTOR_Term");
    XDEBUG_TRACE1_0("BLOB_INJECTOR terminates ");
}

/*===========================================================================*/
MS_STATUS BLOB_INJECTOR_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
BLOB_INJECTOR_FILTER::BLOB_INJECTOR_FILTER(_in_ ITEM  *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("BLOB_INJECTOR_Construct");

    int i = 0;
    
    XDEBUG_TRACE3_1("IN this= %p\n", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_BLOB_INJECTOR;
    
    /* save pointer to item */
    m_p_item = p_item;    

    m_fsm_state = E_FSM_STATE_IDLE;

    /* marking all of the pending blobs slots as empty */
    for(i=0; i<MAX_BLOBS_NUM; i++) 
    {
	m_blobs_queue[i].type = E_BLOB_TYPE_INVALID;
    }

    XI64Set(&m_blobs_packets_counter64,
	    &ms_zero64);
    
    /* this flag signals that no data was pushed yet */
    m_first_data_push = XTRUE;
    
    m_p_current_pushed_blob  = NULL;

    m_p_record_pmt_alloc_mem 	       = NULL;
    m_p_recording_pmt_buffer 	       = NULL;    
    m_is_first_recording_pmt_injection = XTRUE;

    m_pat_counter 	    = 0;
    m_pmt_counter 	    = 0;
    m_pat_version_number    = 0;

    XI64Set(&m_last_pushed_packet64,
	    &ms_zero64);    

    XI64Set(&m_total_bytes_pushed64,
	    &ms_zero64);    
	

    /* before streaming started we can't calculate the stream bitrate*/
    m_average_bitrate_pbs = TYPICAL_STREAM_BITRATE_BPS;
    return;
}

/*===========================================================================*/
BLOB_INJECTOR_FILTER::~BLOB_INJECTOR_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("BLOB_INJECTOR_Destruct");
    XDEBUG_TRACE3_1("this= %p\n", this);
}

/**************************   PRIVATE FUNCS       ****************************/

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::AttachFilter(_in_ ITEM        	*p_item,
					_in_ ATTACH_FILTER_TYPE  type,
					_in_ void     		*p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER 		*p_other_filter;
    MS_DEST_PUSH 	*p_other_dest_push;
    MS_SRC_PUSH 	*p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter    = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_SOURCE_PUSH,
		    (MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item,
		    this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter    = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_DEST_PUSH,
		    (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push  = (MS_SRC_PUSH*)p_other;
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
void BLOB_INJECTOR_FILTER::DetachFilter(_in_ ITEM                *p_item,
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
MS_FILTER *BLOB_INJECTOR_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");
    
    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);
    
    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BLOB_INJECTOR_FILTER::GetDest   (ITEM         *p_item)
{
    /* XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); */

     /* XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); */
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::Command(_in_ CMD       *p_cmd)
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


/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::AttachDest(_in_ ITEM         *p_item,
					_in_ MS_DEST_PUSH *p_attached_dest)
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

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::DetachDest(_in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x\n", p_src_push,
		    p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
    
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BLOB_INJECTOR_FILTER::SrcPushCast2Filter()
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
MS_SRC_PUSH *BLOB_INJECTOR_FILTER::SrcPushCast2SrcPush()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return (MS_SRC_PUSH *)this;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
					     _in_ const SRC_CMD  *p_command)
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
    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
	    break;
    }

    /* all commands are passed on to source */
    m_p_attached_src->Command(this, p_command);

    return;
}


/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
				     _in_ SRC_PUSH_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
	    /* passing on to source */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;
	    
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	    /* do nothing */
	    break;
	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
/*
 * Invalid query
 */
	    MS_ASSERT_ZERO("Invalid query");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
					_in_ XULONG       num_bytes)
{
    /* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::DataWasRead(_in_ MS_DEST_PUSH               *p_caller,
				       _in_ MS_STATUS                    ms_status,
				       _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
{
    
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    
    BLOB_INJECTOR_FSM_DATA     fsm_data;
    
    XDEBUG_TRACE3_0("IN");

    fsm_data.ms_status = ms_status;
    fsm_data.u.p_data_was_read_info = (SRC_PUSH_DATA_WAS_READ_INFO*)p_info;
    
    Fsm(E_FSM_EVENT_DATA_WAS_READ,
	&fsm_data);	

    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::EmptyBuffersDone( _in_ MS_DEST_PUSH *p_caller,
						       _in_ MS_STATUS      	 ms_status)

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
void BLOB_INJECTOR_FILTER::AttachSource(_in_ ITEM           		*p_item,
						  _in_ MS_SRC_PUSH    	*p_attached_src)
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
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::DetachSource(_in_ ITEM            *p_item)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *BLOB_INJECTOR_FILTER::DestPushCast2Filter()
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
void BLOB_INJECTOR_FILTER::Command(_in_  MS_SRC_PUSH   *p_caller,
					     _in_  const DEST_CMD   	*p_command)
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
    
    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    /* pass the command downstream */
    m_p_attached_dest->Command(this, p_command);
    
    switch (p_command->tag)
    {
	case E_DEST_CMD_SET_SPEED_TAG:	   	    
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:          
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STREAMING_MODE:
            /* do nothing */
	case E_DEST_CMD_STEP_IFRAME:
	    /* do nothing */
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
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
    m_p_attached_dest->QueryProp(this, p_query);
    return;
}


/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::ReadNeeded(_in_ MS_SRC_PUSH                 	      *p_caller,
				      _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");

    BLOB_INJECTOR_FSM_DATA     fsm_data;

    XDEBUG_TRACE1_0("in");
    
    fsm_data.u.p_read_needed_info = (DEST_PUSH_READ_NEEDED_INFO*)p_info;
    
    Fsm(E_FSM_EVENT_READ_NEEDED,
	&fsm_data);	
    
    return;
}


/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)

{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCancelReadNeeded");   
    
    XDEBUG_TRACE3_0("IN");
    
    /* pass on CancelReadNeeded */
    m_p_attached_dest->CancelReadNeeded(this);
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)

{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BLOB_INJECTOR_FILTER::AddPmtToRecordedStream(char    			*p_pmt_section,
						       XULONG   		 pmt_section_size,
						       XULONG   		 pmt_pid,
						       XULONG   		 injection_frequency_milli,						       
						       MS_EncryptDataBlob 	 pmt_encryption_func,
						       void                     *p_user_data,
						       NFYBlobReady           	 blob_ready_cb)
{
    
    XDEBUG_DEFINE_FUNC_INFO("AddPmtToRecordedStream");

    MS_STATUS 			ms_status = MS_STATUS_OK;    
    BLOB_INJECTOR_REQUEST 	msg;    

    XDEBUG_TRACE1_7("recording pmt params: p_pmt_section=%x, pmt_section_size=%lu,pmt_pid=%x, injection_frequency_milli=%lu, pmt_encryption_func=%x, p_user_data=%x, blob_ready_cb=%x",
		    p_pmt_section,
		    pmt_section_size,
		    pmt_pid,
		    injection_frequency_milli,						       
		    pmt_encryption_func,
		    p_user_data,
		    blob_ready_cb);

    /* saving the needed info for future usage */
    m_recording_pmt_encrypt_func      = pmt_encryption_func;
    m_recording_pmt_frequency_milli   = injection_frequency_milli;
    m_nfy_recording_pmt_blob_ready_cb = blob_ready_cb;
    
    ms_status = GenerateRecordingPmtBlob(pmt_pid,
					 p_pmt_section,
					 pmt_section_size);
    
    /* goto the end of the function with bad status in case of blob preparation failure */
    MS_XERR_AB(ms_status == MS_STATUS_OK);      
    

    /* before sending the encryption msg verify that the given function pointers are not null */
    MS_ASSERT((blob_ready_cb != NULL) && (m_recording_pmt_encrypt_func != NULL));
    
    /* building a request msg to Encrypt the blob on the frontend thread */
    msg.type 		     		       	= BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB;
    msg.u.encrypt_blob.xcon                     = m_p_item->GetXconnection();
    msg.u.encrypt_blob.blob_encrypt_func        = m_recording_pmt_encrypt_func;
    msg.u.encrypt_blob.done_cb                  = RecordingPmtEncryptionDoneCallback;
    msg.u.encrypt_blob.p_user_data              = p_user_data;	/* this user data is the one given by the caller (not ours internal) */
    msg.u.encrypt_blob.p_blob_info 		= &m_recording_pmt_blob_info;

    /* Encrypting the pmt buffer using a given CB function */
    FRONTEND_CallNfyFunc(BlobInjectorFrontEndCallback,
			 this, /* internal user data */
			 &msg,
			 sizeof(msg));    
    
XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	if(blob_ready_cb != NULL)
	{
	    /* report the failure to the caller and stop the blob preparation process */
	    blob_ready_cb(p_user_data, ms_status);
	}
	else
	{
	    MS_ASSERT_ZERO("blob_ready_cb is NULL!!");	    	   
	}
    }
    
    return ms_status;
    
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::RecordingPmtEncryptionDoneCallback(void  		    *p_user_data,
							      BLOB_INJECTOR_FILTER  *p_blob_injector,
							      MS_STATUS 	     result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RecordingPmtEncryptionDoneCallback");

    XULONG 	   	num_bytes_from_now_to_push_blob = 0;
    XI64           	num_packets_from_now_to_push_blob64;
    ITEM_VARIABLE  	item_var;
    
    XDEBUG_TRACE1_0("in");
        
    /********************* calculating the packet number to push the bolob in, and go to MDI to get approval *******************/
    
    /* The APT-PMT should be the first thing in the recorded file.
       so if this is the first injection in during the recording, packet should be '0'.
       By architecture the AddPmtToRecordedStream must be called before starting the remux! */
    if(p_blob_injector->m_is_first_recording_pmt_injection == XTRUE)
    {
	p_blob_injector->m_is_first_recording_pmt_injection = XFALSE;
	XI64Set(&p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64,
		&ms_zero64);			
    }
    else
    {						    	
	num_bytes_from_now_to_push_blob = (p_blob_injector->m_recording_pmt_frequency_milli/1000) *
	    (p_blob_injector->m_average_bitrate_pbs/8);
	
	/* round up to lcm(packet_size, sector_size) */
	num_bytes_from_now_to_push_blob = ROUND_UP(num_bytes_from_now_to_push_blob, MSUTILS::Lcm(DiskSectorSize, 188));
		
	/* verify the num bytes from now to push blob is in quantum of LCM */
	MS_ASSERT((num_bytes_from_now_to_push_blob % MSUTILS::Lcm(DiskSectorSize, 188)) == 0);
	
	/*IMPORTANT! adding one extra packet to the num_bytes_from_now_to_push_blob, becaue the blob should be addede to the stream immidiately *after* the LCM quantum calculated above */
	num_bytes_from_now_to_push_blob += 188;

	XI64SetLong(&num_packets_from_now_to_push_blob64,
		    0,
		    (num_bytes_from_now_to_push_blob/188));
	
	XI64Add(&p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64,
		&p_blob_injector->m_last_pushed_packet64,
		&num_packets_from_now_to_push_blob64);			
    }
    
    XDEBUG_TRACE1_2("packet to push recording pmt blob before getting update from MDI is (%ld,%lu)",
		    MSUTILS::XI64Hi(&p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64),
		    MSUTILS::XI64Low(&p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64));
    
    p_blob_injector->m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
    
        if (!XI64Equal0(&p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64))
	{
	    /*if the packet number is not '0', decreasing 1 before going to MDI, as MS counting from 1 and MDI from 0 */
	    XI64Sub(&p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64, 
		    &p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64, 
		    &ms_one64);	    
	}

    MDI_SERVER_MetaCoordinatePmtInsertionPacket(GetPmtPacketNumFromMdiCallback,
						(void*)p_blob_injector,
						item_var.u.metadata_context.context,
						p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64, /* suggested packet  */
						MSUTILS::Lcm(DiskSectorSize, 188), /* packet jump interval */
						p_blob_injector->m_recording_pmt_blob_info.size/188 /* pmt size in packts */);        

    if(p_blob_injector->m_nfy_recording_pmt_blob_ready_cb != NULL)
    {
	p_blob_injector->m_nfy_recording_pmt_blob_ready_cb(p_user_data, /* should be the user data given by caller to add a blob */
							   result);
	/* nulling this function poinetr signals that the first blob preparation is done and
	   we shouldn't call this function any more */
	p_blob_injector->m_nfy_recording_pmt_blob_ready_cb = NULL;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::GetPmtPacketNumFromMdiCallback(void  		*p_user_data,
							  const MDI_SERVER_INFO *p_info)
    
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPmtPacketNumFromMdiCallback");
    
    BLOB_INJECTOR_FILTER  *p_blob_injector = (BLOB_INJECTOR_FILTER*)p_user_data;
    
    MS_ASSERT(p_info->ms_meta_status == MS_META_SUCCESS);
   

    /* increasing the packet to inject the blob by one as MS counting from 1 and MDI from 0 */
    XI64Add((XI64*)&p_info->u.pmt_insertion_data.final_packet_num64,
            (XI64*)&p_info->u.pmt_insertion_data.final_packet_num64,
            &ms_one64);

    /* update the packet number the recording pmt blob should be injected at */
    XI64Set(&p_blob_injector->m_recording_pmt_blob_info.packet_num_to_be_pushed64,
	    &p_info->u.pmt_insertion_data.final_packet_num64);
    
    XDEBUG_TRACE1_2("pmt insertion packet got from MDI is (%ld,%lu)",
		    MSUTILS::XI64Hi(&p_info->u.pmt_insertion_data.final_packet_num64),
		    MSUTILS::XI64Low(&p_info->u.pmt_insertion_data.final_packet_num64));
    
    /* after gettinhg the final packet to insert the blob to stream we can add it to the queue */
    p_blob_injector->AddBlobToQueue(&p_blob_injector->m_recording_pmt_blob_info);
           

    return;    
}


/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::Fsm(_in_ BLOB_INJECTOR_FSM_EVENT      event,
			       _in_ BLOB_INJECTOR_FSM_DATA      *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    XDEBUG_TRACE1_2("Received event %s at state %s",
		    FsmEventToString(event),
                    StateToString(m_fsm_state));
   
    switch(event)
    {
	case E_FSM_EVENT_INVALID:
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("invalid blob injector event");
	    break;
	case E_FSM_EVENT_READ_NEEDED:
	    HandleReadNeededEvent(p_data->u.p_read_needed_info);
	    break;
	case E_FSM_EVENT_DATA_WAS_READ:
	    HandleDataWasReadEvent(p_data->ms_status,
				   p_data->u.p_data_was_read_info);
	    break;	
    }

    
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::FsmSetState(_in_ BLOB_INJECTOR_FSM_STATE    new_state)
{

    XDEBUG_DEFINE_FUNC_INFO("FsmSetState");
    
    XDEBUG_TRACE1_2("change fsm from old state %s to state %s",
		    StateToString(m_fsm_state),
		    StateToString(new_state));
    
    m_fsm_state = new_state;
    
    return;
}
/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::HandleReadNeededEvent(DEST_PUSH_READ_NEEDED_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");
        
    DEST_PUSH_READ_NEEDED_INFO  first_read_needed_info;
    DEST_PUSH_READ_NEEDED_INFO 	second_read_needed_info;
    
    switch (m_fsm_state)
    {
	case  E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("unexpected state")
		break;
	case E_FSM_STATE_IDLE:
	    
	    XDEBUG_TRACE1_1("num bytes requested to read =%lu", p_info->header.packet_bytes_data);
	    
	    /* update the first packet in this header 
	       to the right number due to the packets added  by the blobs that were injected until this point */	    
	    XDEBUG_TRACE1_6("rcv header first packetr=(%ld, %lu ), blobs packet counter=(%ld, %lu ), last pushed packet=(%ld, %lu )", 
			    MSUTILS::XI64Hi(&p_info->header.first_packet_number),
			    MSUTILS::XI64Low(&p_info->header.first_packet_number),
			    MSUTILS::XI64Hi(&m_blobs_packets_counter64),
			    MSUTILS::XI64Low(&m_blobs_packets_counter64),
			    MSUTILS::XI64Hi(&m_last_pushed_packet64),
			    MSUTILS::XI64Low(&m_last_pushed_packet64));	       		
	    
	    /* firstly verify that the gap between the last pushed packet known by this filter is '1' + the addition added by the blob */	    
	    MS_ASSERT(IsPacketGapAllowed(p_info->header.first_packet_number) == XTRUE);	    	    
	    
	    XI64Add(&p_info->header.first_packet_number,
		    &p_info->header.first_packet_number,
		    &m_blobs_packets_counter64);       
	    
	    /* reseting the 'num bytes wait data was read' before starting this push cycle */
	    m_total_data_was_read_bytes = 0;
	    
	    PushNextDataOrBlob(p_info);
	    break;
	case E_FSM_STATE_WAIT_BLOBS_DATA_WAS_READ:
	case E_FSM_STATE_WAIT_PARTIAL_DATA_WAS_READ:
	case E_FSM_STATE_WAIT_FINAL_DATA_WAS_READ:
	    MS_ASSERT("ReadNeeded event is not expected in this state")
		break;
    }
    
    return;    
}

/*---------------------------------------------------------------------------*/    
void BLOB_INJECTOR_FILTER::PushNextDataOrBlob(DEST_PUSH_READ_NEEDED_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("PushNextDataOrBlob");
    
    DEST_PUSH_READ_NEEDED_INFO  first_read_needed_info;
    DEST_PUSH_READ_NEEDED_INFO 	second_read_needed_info;
    XBOOL                       was_header_split = XFALSE;
    
    m_p_current_pushed_blob = NULL;
    
    /* get a blob to push during this read needed cycle, if there is one
       (the GetBlobToPushNow chckes if there is blob that should be push in the intarval between the first packet num and last packect num 
       of the current pushed dest content header) */
    m_p_current_pushed_blob = GetBlobToPushNow(p_info);
    
    if (m_p_current_pushed_blob != NULL)
    {
	was_header_split = CheckAndSplitHeaderIfNeeded(p_info,
						       m_p_current_pushed_blob,
						       &first_read_needed_info,
						       &second_read_needed_info);
	if(was_header_split == XTRUE)
	{
	    /* saving the second header to be pushed afetr the blob later */
	    m_pending_read_needed_info = second_read_needed_info;
	    
	    FsmSetState(E_FSM_STATE_WAIT_PARTIAL_DATA_WAS_READ);
	    PushData(&first_read_needed_info);
	    
	}
	else /* here when there is a blob to push exactly on the fisrt packet of the header 
		in this case we'll save all of the header to be pushed later */
	{			    
	    XDEBUG_TRACE1_0("going to push blob, without splitting header");
	    
	    /* saving the original read info to be pushed after the blob */
	    m_pending_read_needed_info = *p_info;
	    
	    FsmSetState(E_FSM_STATE_WAIT_BLOBS_DATA_WAS_READ);		    
	    PushBlob(m_p_current_pushed_blob);
	} 
    }
    else /* no blob to push */
    {
	FsmSetState(E_FSM_STATE_WAIT_FINAL_DATA_WAS_READ);
	PushData(p_info);
    }
}

/*---------------------------------------------------------------------------*/    
XBOOL BLOB_INJECTOR_FILTER::CheckAndSplitHeaderIfNeeded(_in_ DEST_PUSH_READ_NEEDED_INFO  	*p_original_read_needed_info,
							_in_ BLOB_INFO                   	*p_blob_to_be_pushed,
							_out_ DEST_PUSH_READ_NEEDED_INFO  	*p_first_read_needed_info,
							_out_ DEST_PUSH_READ_NEEDED_INFO  	*p_second_read_needed_info)

{
    XDEBUG_DEFINE_FUNC_INFO("CheckAndSplitHeaderIfNeeded");
    
    XULONG 	header_split_point 	    = 0;
    XI64   	num_packets_in_first_header64;
    XULONG  	num_packets_in_first_header = 0;
    XI64   	num_packets_in_blob64;
    XBOOL       should_be_split = XFALSE;

    /* verifying that the given blob pointer is not null */
    MS_ASSERT(p_blob_to_be_pushed != NULL);

    /* if the packet to push the blob is grater then the first packet of this header 
       we have to split the header */
    if (XI64GR(&p_blob_to_be_pushed->packet_num_to_be_pushed64, &p_original_read_needed_info->header.first_packet_number))
    {
	should_be_split = XTRUE;
	/* num of packet to be included in the first header is the distance between packet to push
	   to the first header packet */
	XI64Sub(&num_packets_in_first_header64, 
		&p_blob_to_be_pushed->packet_num_to_be_pushed64, 
		&p_original_read_needed_info->header.first_packet_number);
	
	/* verifying that the Hi part of the num packet in first header is 0,
	   as we're going to use its low part only  */
	MS_ASSERT(MSUTILS::XI64Hi(&num_packets_in_first_header64) == 0);
	
	num_packets_in_first_header = MSUTILS::XI64Low(&num_packets_in_first_header64);
	/* num bytes to be included in the first header */
	header_split_point 		= num_packets_in_first_header * 188;		    		    		    
	
	MSUTILS::SplitHeader(&p_original_read_needed_info->header,
			     188,					    
			     header_split_point,
			     &p_first_read_needed_info->header,
			     &p_second_read_needed_info->header);
	
	/* verifying that the header was splited exactly at the desired point */
	MS_ASSERT(DESTINATION_HEADER_GET_TOTAL_BYTES(p_first_read_needed_info->header) == header_split_point);
	
	XDEBUG_TRACE1_2("spliting the pushed hedear. first part is %lu bytes, second part is %lu bytes",
			DESTINATION_HEADER_GET_TOTAL_BYTES(p_first_read_needed_info->header),
			DESTINATION_HEADER_GET_TOTAL_BYTES(p_second_read_needed_info->header));		    
	
	p_first_read_needed_info->should_consume_all_data  = p_original_read_needed_info->should_consume_all_data;
	p_second_read_needed_info->should_consume_all_data = p_original_read_needed_info->should_consume_all_data;
	
	/* shifting the first packet number of the second header to be pushed by the size of the blob that is going to be pushed between the 2 headers */
	XI64SetLong(&num_packets_in_blob64,
		    0,
		    p_blob_to_be_pushed->size/188);		    
	
	XI64Add(&p_second_read_needed_info->header.first_packet_number,
		&p_second_read_needed_info->header.first_packet_number,
		&num_packets_in_blob64);			    
	
    }    
    
    return should_be_split;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::PushData(DEST_PUSH_READ_NEEDED_INFO 	*p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("PushData");
    
    XI64 	num_bytes_pushed64;
    
    XDEBUG_TRACE3_0("IN");
    
    /* taking time of the streaming start to be used for bitrate calculation */
    if(m_first_data_push == XTRUE)
    {
	m_first_data_push = XFALSE;
	m_start_data_push_time = MS_PORT_GetTimeInMilli();
    }
    
    m_p_attached_dest->ReadNeeded(this, p_info);

    /***** afrter pushing data update the AvaregeBitrate member ******/    
    XI64SetLong(&num_bytes_pushed64,
		0,
		DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));   
    
    XI64Add(&m_total_bytes_pushed64,
            &m_total_bytes_pushed64,
            &num_bytes_pushed64);

    UpdateAverageBitrate();    
       
    return;    
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::PushBlob(BLOB_INFO *p_blob)
{
    XDEBUG_DEFINE_FUNC_INFO("PushBlob");
    
    DEST_PUSH_READ_NEEDED_INFO 	blob_read_needed_info;    
    XI64                        num_packets_in_blob64; 
    
    blob_read_needed_info.header.p_src 	   	      = p_blob->p_blob;       
    blob_read_needed_info.header.num_bytes 	      = p_blob->size;

    blob_read_needed_info.header.p_src_aux     	      = 0;
    blob_read_needed_info.header.num_bytes_aux 	      = 0;
    
    XI64Add(&blob_read_needed_info.header.first_packet_number,
	    &m_last_pushed_packet64,
	    &ms_one64);

    blob_read_needed_info.header.is_begin_of_file     = XFALSE;
    blob_read_needed_info.header.garbage_bytes_before = 0;
    
    /* marking first packet time stamp as not supported */
    XI64Set(&blob_read_needed_info.header.first_packet_time_stamp,
            &ms_minus_one64);
    
    /* marking last packet time stamp as not supported */
    XI64Set(&blob_read_needed_info.header.last_packet_time_stamp,
            &ms_minus_one64);
    
    blob_read_needed_info.header.offset_into_first_packet = 0;
    
    blob_read_needed_info.header.packet_bytes_data =
	blob_read_needed_info.header.num_bytes + blob_read_needed_info.header.num_bytes_aux;    
    
    blob_read_needed_info.header.is_end_of_reverse_block = XFALSE;
    blob_read_needed_info.header.is_end_of_key_frame = XFALSE;
    blob_read_needed_info.header.garbage_bytes_after = 0;
    blob_read_needed_info.header.is_discontinuity = XFALSE;
    
    /* we always writing a blob before a data chunk so it will never be tehlast chunk in teh file */
    blob_read_needed_info.header.is_end_of_file = XFALSE;
        
    /* add this blob data to the m_blobs_packets_counter64 */    
    XI64SetLong(&num_packets_in_blob64,
		0,
		blob_read_needed_info.header.packet_bytes_data/188);
    
    XI64Add(&m_blobs_packets_counter64,
            &m_blobs_packets_counter64,
            &num_packets_in_blob64);       
    
    m_p_attached_dest->ReadNeeded(this, &blob_read_needed_info);    
    
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::UpdateLastPushedPacket(XI64 num_packets_pushed64)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateLastPushedPacket");
    
    XI64Add(&m_last_pushed_packet64,
	    &m_last_pushed_packet64,
	    &num_packets_pushed64);
    
    XDEBUG_TRACE1_2("m_last_pushed_packet64=(%ld,%lu)",
		    MSUTILS::XI64Hi(&m_last_pushed_packet64),
		    MSUTILS::XI64Low(&m_last_pushed_packet64));
    return;
}
/*---------------------------------------------------------------------------*/

XBOOL BLOB_INJECTOR_FILTER::IsPacketGapAllowed(XI64 current_header_first_packet64)
{
    XDEBUG_DEFINE_FUNC_INFO("IsPacketGapAllowed");

    XBOOL allowed = XFALSE;
    XI64 actual_gap_64, expected_gap64;

    /* firstly check if the gap between the current header first packet and the last pushed packet is 1 
       in pass throgh mode (without blob injection) this is the expectation */
    XI64Sub(&actual_gap_64,
	    &current_header_first_packet64,
	    &m_last_pushed_packet64);

    if(XI64Equal(&actual_gap_64, &ms_one64))
    {
	XDEBUG_TRACE1_0("packet number gap is 1, looks like no blobs were injected yet");
	allowed = XTRUE;
    }
    else
    {
	XI64Sub(&actual_gap_64,
		&m_last_pushed_packet64,
		&current_header_first_packet64);
	
	XI64Sub(&expected_gap64,
		&m_blobs_packets_counter64,

		&ms_one64);
	
	allowed = XI64Equal(&actual_gap_64, &expected_gap64);	
    }
    
    return allowed;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::HandleDataWasReadEvent(MS_STATUS 			 ms_status,
						  SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");
    
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    BLOB_TYPE 			current_pushed_blob_type;
    XI64 			num_packets_pushed64;
    
    XDEBUG_TRACE3_0("IN");

    /* updating the m_last_pushed_packet64 member 
       (we're updating on data was read and not on read needed as there are some cases that the dest didn't read all of the bytes, 
       so we shouldn't count those packets) */
    XI64SetLong(&num_packets_pushed64,
		0,
		p_info->bytes_read / 188);   
    
    UpdateLastPushedPacket(num_packets_pushed64);
    
    switch(m_fsm_state)
    {
	case  E_FSM_STATE_INVALID:
	case E_FSM_STATE_LAST:
	    MS_ASSERT("unexpected state")
		break;
	case E_FSM_STATE_IDLE:	    
	    MS_ASSERT("DataWasRead event is not expected in this state")
		break;
	case E_FSM_STATE_WAIT_BLOBS_DATA_WAS_READ:

	    /* saving the curent pushed blob type before removing it from the queue */
	    current_pushed_blob_type = m_p_current_pushed_blob->type;
		/* blob was completely added to stream, remove it from the queue */
	    RemoveBlobFromQueue(m_p_current_pushed_blob);
	    
	    /* preparing the next blob from the same type of the last blob pushed now,
	       this is neeeded when the bob should be injected priodicaly (every x milliseconds..) */
	    PrepareNextBlobToPushIfNeeded(current_pushed_blob_type);
	    
	    PushNextDataOrBlob(&m_pending_read_needed_info);
	    break;

	case E_FSM_STATE_WAIT_PARTIAL_DATA_WAS_READ:	    
	    /* here if only the first part of the header pushed by the src
	       was pushed to our dest. A blob should be pushed now */
	    m_total_data_was_read_bytes += p_info->bytes_read;
	    FsmSetState(E_FSM_STATE_WAIT_BLOBS_DATA_WAS_READ);	    

	    PushBlob(m_p_current_pushed_blob);
	    break;

	case E_FSM_STATE_WAIT_FINAL_DATA_WAS_READ:	    
	    m_total_data_was_read_bytes += p_info->bytes_read;
	    
	    XDEBUG_TRACE1_2("m_total_data_was_read_bytes=%lu, byte read got from dest=%lu", 
			    p_info->bytes_read ,
			    m_total_data_was_read_bytes);

	    data_was_read_info.bytes_read      = m_total_data_was_read_bytes;
	    data_was_read_info.processing_done = p_info->processing_done;
	    
	    FsmSetState(E_FSM_STATE_IDLE);	    
	    /* passing on to source */
	    m_p_attached_src->DataWasRead(this,
					  ms_status,
					  &data_was_read_info);  
	    break;
    }
    
    return;
}

/*---------------------------------------------------------------------------*/
BLOB_INJECTOR_FILTER::BLOB_INFO *BLOB_INJECTOR_FILTER::GetBlobToPushNow(_in_ DEST_PUSH_READ_NEEDED_INFO  *p_info)
{     
    XDEBUG_DEFINE_FUNC_INFO("GetBlobToPushNow");
   
    XI64 	last_header_packet64;
    XULONG      num_packet_in_header;    
    XI64        num_packts_in_header64;    
    int 	i = 0;  
    BLOB_INFO   *p_found_blob_to_push = NULL;
    XI64        packet_num_to_push_blob;

    
    /* init the packet num to push boob with 0fffffff,ffffffff so the packet of the first blob that will be found
       for sure will be smaller then this */
    XI64SetLong(&packet_num_to_push_blob,
		0x0fffffff,
		0xffffffff);
   
    /*********************** calculating the last packet number in the header *************************/
    /* verifying header is in quantum of packet size */
    MS_ASSERT((DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header) % 188)  == 0);
    
    num_packet_in_header = (DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header))/188;
    
    /* in order to calculate the last packet number, we're adding the num packets to
       the first packet_number of header, so we have to descrease one (the first packet itself) */
    num_packet_in_header -= 1; 
    
    XI64SetLong(&num_packts_in_header64,
		0,
		num_packet_in_header);   
    
    XI64Add(&last_header_packet64,
	    &p_info->header.first_packet_number,
	    &num_packts_in_header64);   		
    /***************************************************************************************************/    

    for(i=0; i<MAX_BLOBS_NUM; i++) 
    {			
	/* Blob should be pushed during this read needed cycle if
	   The packet to push this blob is in the data interval of this dest content header.
	   If there are more than one blobs that should be injected during this read needed cycle, 
	   we'll return the one that should be injected firstly
	*/				   
	if(XI64GR(&last_header_packet64 , &m_blobs_queue[i].packet_num_to_be_pushed64) &&
	   XI64GE(&m_blobs_queue[i].packet_num_to_be_pushed64 , &p_info->header.first_packet_number))		    
	{	    
	    if(XI64GR(&packet_num_to_push_blob,
		      &m_blobs_queue[i].packet_num_to_be_pushed64))	    
	    {
		p_found_blob_to_push = &m_blobs_queue[i];		
		/*save the packet to be pushed of this blob for the next loop iteration (the blob to be pushed is the one withe the smaller packet num) */
		XI64Set(&packet_num_to_push_blob,
			&m_blobs_queue[i].packet_num_to_be_pushed64);		
	    }	    	   	    
	}	
    }    
    
    if(p_found_blob_to_push != NULL)
    {
	XDEBUG_TRACE1_5("up to criteria, %s blob should be injected. packet to push=(%ld, %lu), first header packet=(%ld, %lu)",
			BlobTypeToString(p_found_blob_to_push->type),
			MSUTILS::XI64Hi(&p_found_blob_to_push->packet_num_to_be_pushed64),
			MSUTILS::XI64Low(&p_found_blob_to_push->packet_num_to_be_pushed64),
			MSUTILS::XI64Hi(&p_info->header.first_packet_number),
			MSUTILS::XI64Low(&p_info->header.first_packet_number));
    }
    
    return p_found_blob_to_push;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::AddBlobToQueue(BLOB_INFO   *p_blob_info)
{
    XDEBUG_DEFINE_FUNC_INFO("AddBlobToQueue");

    int         i     = 0;
    XBOOL 	free_slot_found = XFALSE;

    XDEBUG_TRACE1_1("blob to add is %x", p_blob_info);

    for(i=0; i<MAX_BLOBS_NUM; i++) 
    {
	/*type == E_BLOB_TYPE_INVALID signals an empty entry */
	if(m_blobs_queue[i].type == E_BLOB_TYPE_INVALID)
	{
	    free_slot_found = XTRUE;
	    
	    m_blobs_queue[i].type   = p_blob_info->type;
	    m_blobs_queue[i].p_blob = p_blob_info->p_blob;
	    m_blobs_queue[i].size   = p_blob_info->size;
	    
	    XI64Set(&m_blobs_queue[i].packet_num_to_be_pushed64,
		    &p_blob_info->packet_num_to_be_pushed64);	    	    
	}
    }
    
    /* assert if no free slot*/
    MS_ASSERT(free_slot_found == XTRUE);            
    
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::RemoveBlobFromQueue(BLOB_INFO *p_blob_entery)
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveBlobFromQueue");
    
    int         i     = 0;
    XBOOL 	found = XFALSE;
    BLOB_TYPE  	blob_type;
    
    XDEBUG_TRACE1_1("blob to remove is %x", p_blob_entery);

    /* the pointer given to this function must be a valid pointer to one of the m_blobs_queue array enteries */
    for(i=0; i<MAX_BLOBS_NUM; i++) 
    {
	if(&m_blobs_queue[i] == p_blob_entery)
	{
	    found = XTRUE;
	}
    }

    /* assert if the blob to remove from Queue is not part of the queue */
    MS_ASSERT(found == XTRUE);        

    blob_type = p_blob_entery->type;
    
    /* clearing this blob entry in the array */
    memset(p_blob_entery, 0, sizeof(BLOB_INFO));
    
    /* invalid type signals an empty array entery */
    p_blob_entery->type = E_BLOB_TYPE_INVALID;       
    
    if(found == XTRUE)
    {
	XDEBUG_TRACE1_1("Blob from type %d was succesfully removed from the queue", blob_type);
    }
    
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::HandleAllocatePmtRecordingBlobBufferJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAllocatePmtRecordingBlobBufferJob");
    
    MS_STATUS        	    ms_status 	 = MS_STATUS_OK;
    BLOB_INJECTOR_FILTER   *p_blob_injector = (BLOB_INJECTOR_FILTER*)p_user_data;
    
    MS_ASSERT(job_id == MS_JOB_ID_ALLOCATE_PMT_BLOB_BUFFER);

    switch(operation)
    {
	case E_JOB_OPERATION_DO:
	    /* allocate memory for last quantum buffer */
	    ms_status = p_blob_injector->AllocateRecordPMTBuffer();
	    if (ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("Failed to allocate recording PMT buffer");
	    }

	    p_blob_injector->m_p_item->JobDone(
		MS_JOB_ID_ALLOCATE_PMT_BLOB_BUFFER,
		ms_status);
	    break;
	    
	case E_JOB_OPERATION_UNDO:
	    /* free the intermediate buffer that was allocated */
	    ms_status = p_blob_injector->FreeRecordPMTBuffer();
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_ERR1_1("Failed to free recording PMT buffer. status=%s",
			      MS_COMMON::StatusToString(ms_status));
		MS_ASSERT_ZERO("Failed to free recording PMT buffer");
	    }
	    p_blob_injector->m_p_item->JobUndone(MS_JOB_ID_ALLOCATE_PMT_BLOB_BUFFER);
	    break;
	    
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    } /* switch */

    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BLOB_INJECTOR_FILTER::AllocateRecordPMTBuffer()

{
    XDEBUG_DEFINE_FUNC_INFO("AllocateRecordPMTBuffer");

    MS_STATUS 	ms_status 	     = MS_STATUS_OK;
    XULONG 	sysconf_page_size    = MS_PORT_GetPageSize();
    int         pmt_buffer_alignment = MAX(FileSystemAlignment, sysconf_page_size);

    XDEBUG_TRACE1_2("pmt_buffer_alignment=%d, FileSystemAlignment=%d",
		    pmt_buffer_alignment,
		    FileSystemAlignment);

    /* verify that the buffer is not already allocated */
    if (m_p_record_pmt_alloc_mem != NULL)
    {
	MS_ASSERT_ZERO("recording PMT  buffer is already allocated!");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }
    
    /* allocate the memory (including extra alignment size) */
    m_p_record_pmt_alloc_mem = (char*) MEMORY_MGR::malloc(MaxRecordingPMTBufferSize);

    if(m_p_record_pmt_alloc_mem == NULL)
    {
	MS_ASSERT_ZERO("Memory allocation failed for "
		       "recording PMT buffer.");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

    /* align buffer to XTVF alignment boundary, the calculation is:
       (p_buffer + alignment_size) -
       ((p_buffer + alignment_size) % alignment_size) */
#ifdef ENABLE_LP64_SUPPORT
    m_p_recording_pmt_buffer =
	(char*)((uintptr_t)(m_p_record_pmt_alloc_mem) +
		(pmt_buffer_alignment -
		 (((uintptr_t)m_p_record_pmt_alloc_mem) % pmt_buffer_alignment)));
#else
    m_p_recording_pmt_buffer =
	(char*)((int)(m_p_record_pmt_alloc_mem) +
		(pmt_buffer_alignment -
		 (((int)m_p_record_pmt_alloc_mem) % pmt_buffer_alignment)));
#endif		 

    /*  m_p_record_pmt_alloc_mem should be saved so we can free it later */
    
    XDEBUG_TRACE1_3("recording PMT buffer  at %p "
		    "(allocate memory start=%p size=%d)",
		    m_p_recording_pmt_buffer,
		    m_p_record_pmt_alloc_mem,
		    MaxRecordingPMTBufferSize);

    /* make sure we're properly aligned */
#ifdef ENABLE_LP64_SUPPORT
    MS_ASSERT(IS_ALIGNED((uintptr_t)m_p_recording_pmt_buffer,
			 pmt_buffer_alignment));
#else	
    MS_ASSERT(IS_ALIGNED((XULONG)m_p_recording_pmt_buffer,
			 pmt_buffer_alignment));
#endif			 
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BLOB_INJECTOR_FILTER::FreeRecordPMTBuffer()
{
    XDEBUG_DEFINE_FUNC_INFO("FreeRecordPMTBuffer");

    MS_STATUS ms_status = MS_STATUS_OK;

    if ((m_p_record_pmt_alloc_mem != NULL) && (MaxLocalRecordings  != 0))
    {
	XDEBUG_TRACE1_1("freeing recording PMT  buffer %p",
			m_p_recording_pmt_buffer);

	MEMORY_MGR::free(m_p_record_pmt_alloc_mem);
	m_p_record_pmt_alloc_mem = NULL;
	m_p_recording_pmt_buffer = NULL;
    }
    else
    {
	ms_status = MS_STATUS_NOT_ALLOWED;
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BLOB_INJECTOR_FILTER::InitBlobsBuffers()
    
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InitBlobsBuffers");

    MS_STATUS        	ms_status 	  = MS_STATUS_OK;
    MS_PORT_VFS_STATUS 	vfs_stat; 
    int              	lcm188;
    XULONG           	sysconf_page_size = MS_PORT_GetPageSize();

    XDEBUG_TRACE3_0("in");
    
    /* preparing the recording PMT blob memory*/
    if (MaxLocalRecordings != 0)
    {
	/* get System alignment */
	/* Taking into account different sector size , the result should be the biggest */
	vfs_stat = MS_PORT_VFS_GetDiskProperties(&FileSystemAlignment, &DiskSectorSize) ;

	MS_XERR_AB(vfs_stat == E_MS_PORT_VFS_STATUS_SUCCESS);


	/* calculate the LCM for sector size and packet size,
	   consider 2 possible packet sizes: 188 (DVB) and 130 (DSS) */
	lcm188 = MSUTILS::Lcm(DiskSectorSize, 188);

	/* allocate lcm */
	MaxRecordingPMTBufferSize = lcm188;

	/* add lcm of required alignment */
	MaxRecordingPMTBufferSize = MSUTILS::Lcm(MaxRecordingPMTBufferSize,
						 FileSystemAlignment);
	
	/* adding alignment size to buffer size or
	   extra page (in order to align to page size) */
	MaxRecordingPMTBufferSize +=
	    MAX(FileSystemAlignment, sysconf_page_size);

	/* declare needed memory */
	ms_status = MEMORY_MGR::DeclareNeededMemory(MaxRecordingPMTBufferSize,
						    MaxLocalRecordings);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::BlobInjectorFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
{
        
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BlobInjectorFrontEndCallback");        
    
    BLOB_INJECTOR_REQUEST 	*p_msg;
    BLOB_INJECTOR_REQUEST 	 eventmgr_blob_msg;
    int 		 	 encrypt_res = 1;	/* init with failure status */

    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);
    
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(BLOB_INJECTOR_REQUEST));    
    
    p_msg = (BLOB_INJECTOR_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    
    
    switch(p_msg->type)	
    {	    
	case BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB:
	    if(p_msg->u.encrypt_blob.blob_encrypt_func != NULL)
	    {
		encrypt_res = p_msg->u.encrypt_blob.blob_encrypt_func(p_msg->u.encrypt_blob.xcon,
								      p_msg->u.encrypt_blob.p_blob_info->p_blob,			
								      p_msg->u.encrypt_blob.p_blob_info->size);
	    }
	    else
	    {
		MS_ASSERT_ZERO("blob_encrypt_func is null");
	    }
	    
	    /* building a msg back to the event manager */
	    eventmgr_blob_msg.type 			  	      = BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB_DONE;
	    eventmgr_blob_msg.ms_status 		  	      = (encrypt_res == 0) ? MS_STATUS_OK : MS_STATUS_ERROR;
	    eventmgr_blob_msg.u.encrypt_blob.p_user_data   	      = p_msg->u.encrypt_blob.p_user_data;	/* user data given by the caller (not an internal one ) */
	    eventmgr_blob_msg.u.encrypt_blob.done_cb                  = p_msg->u.encrypt_blob.done_cb;
	    
	    /* switching back to the event manager to report the blob is read */
	    EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
				  nfy_data.data.nfy_requested_data.p_user_data, /* internal user data (should be our filter object) */
				  &eventmgr_blob_msg,
				  sizeof(BLOB_INJECTOR_REQUEST));    	    
	    break;
	case BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB_DONE:
	    MS_ASSERT_ZERO("ENCRYPT_BLOB_DONE msg is unexpected on the frontent thread");
	    break;
	case	    BLOB_INJECT_MSG_TYPE_INVALID:
	case	    BLOB_INJECT_MSG_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid msg type");
	    break;	    
    }
    
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA nfy_data)
{    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EventManagerCallbackDispatcher");
    
    BLOB_INJECTOR_REQUEST 	*p_msg;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(BLOB_INJECTOR_REQUEST));
    
    BLOB_INJECTOR_FILTER  *p_blob_injector =
	(BLOB_INJECTOR_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;

    p_msg = (BLOB_INJECTOR_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    
    switch (p_msg->type)	      
    {
	case BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB:
	    MS_ASSERT_ZERO("ENCRYPT_BLOB msg is unexpected on the event manager thread");
	    break;
	case BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB_DONE:
	    /* notifying the caller blopb ready */
	    if(p_msg->u.encrypt_blob.done_cb != NULL)
	    {
		p_msg->u.encrypt_blob.done_cb(p_msg->u.encrypt_blob.p_user_data, /* should be the user data given caller to add a blob */
					      p_blob_injector,
					      p_msg->ms_status);
	    }
	    else
	    {
		MS_ASSERT_ZERO("blob ready func is null!!");
	    }   	    
	    break;
	    
	case	    BLOB_INJECT_MSG_TYPE_INVALID:
	case	    BLOB_INJECT_MSG_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid msg type");
	    break;	    
    }
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::UpdateAverageBitrate()
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateAverageBitrate");

    XULONG 	total_streaming_time_milli   = 0;
    XULONG 	total_streaming_time_seconds = 0;
    XI64   	total_streaming_time_seconds64;
    XI64   	streaming_bitrate_Bps64;
    
    total_streaming_time_milli 	= MS_PORT_GetTimeInMilli() - m_start_data_push_time;
    /*if the time passed is less then 1 second we'll consider it as 1 second to avoid division by 0 below */
    if(total_streaming_time_milli >= 1000)
    {
	total_streaming_time_seconds = total_streaming_time_milli/1000;
    }
    else
    {
	total_streaming_time_seconds = 1;
    }	
    
    XI64SetLong(&total_streaming_time_seconds64,
		0,
		total_streaming_time_seconds);   
    
    XI64Div(&streaming_bitrate_Bps64,
	    &m_total_bytes_pushed64,
	    &total_streaming_time_seconds64);
    
    /* make sure we the high part of our Bps is "0" */
    MS_ASSERT(MSUTILS::XI64Hi(&streaming_bitrate_Bps64) == 0);
    
    m_average_bitrate_pbs = MSUTILS::XI64Low(&streaming_bitrate_Bps64) * 8 /* convert from Bps to bps */;

    XDEBUG_TRACE1_1("m_average_bitrate_pbs=%lu", m_average_bitrate_pbs);    
    return; 
    
}

/*---------------------------------------------------------------------------*/
MS_STATUS BLOB_INJECTOR_FILTER::GenerateRecordingPmtBlob(XULONG  pmt_pid,
							 char 	*p_pmt_section,
							 XULONG  pmt_section_size)

{
    XDEBUG_DEFINE_FUNC_INFO("GenerateRecordingPmtBlob");    
    
    MS_STATUS 	 ms_status 	       = MS_STATUS_OK;
    XULONG     	 actual_pmt_block_size = 0;
    
    PreparePat(m_clear_recording_pmt_buffer, /* first packet in the clear blob buffer should be pat */
	       pmt_pid);
    

    ms_status = PreparePmt(m_clear_recording_pmt_buffer + 188, /* PMT starts after the PAT packet */
			   MAX_RECORDING_PAT_PMT_LENGTH - 188,
			   p_pmt_section,
			   pmt_section_size,
			   pmt_pid,
			   &actual_pmt_block_size /* out param */);

    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    /* verify the pmt size is in quantum of packet size */
    if((actual_pmt_block_size % 188 ) != 0)
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }    
    
    /* the clear buffer is being saved so we can update the PMT and PAT in the future every time before encrypting and injecting the blob */
    m_clear_recording_pmt_buffer_size = actual_pmt_block_size + 188 /* adding the PAT length */;
    XDEBUG_TRACE1_1("m_clear_recording_pmt_buffer_size=%lu",m_clear_recording_pmt_buffer_size);
    
    PrintClearRecordingPmtBlob();
    
    memset(m_p_recording_pmt_buffer,
	   0,
	   MSUTILS::Lcm(DiskSectorSize, 188));
    
    memcpy(m_p_recording_pmt_buffer,
	   m_clear_recording_pmt_buffer,
	   m_clear_recording_pmt_buffer_size);  
    
    /* adding null packets to the buffer after the pat, pmt */
    MSUTILS::PadBufferWithNullPackets(m_p_recording_pmt_buffer + m_clear_recording_pmt_buffer_size, /* start null padding after the pat pmt data */
				      188, /* packet size */
				      MSUTILS::Lcm(DiskSectorSize, 188) - m_clear_recording_pmt_buffer_size,
				      true); /* do sync */
    
    /* save the blob info for later use */
    m_recording_pmt_blob_info.type   = E_BLOB_TYPE_ADD_PMT_TO_RECORDED_FILE;
    m_recording_pmt_blob_info.p_blob = m_p_recording_pmt_buffer;
    m_recording_pmt_blob_info.size   = MSUTILS::Lcm(DiskSectorSize, 188);
    XI64Set(&m_recording_pmt_blob_info.packet_num_to_be_pushed64,
	    &ms_zero64); /* will be updated later up to needs */			
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::PreparePat(char* p_pat,
				      XULONG pmt_pid)
{
    XDEBUG_DEFINE_FUNC_INFO("PreparePat");    
    
    TS_HEADER 	ts_header;
    PAT_SECTION pat_section;
    unsigned int 	high_5_bits_of_pmt_pid = 0;
    unsigned int 	low_8_bits_of_pmt_pid  = 0;
    char 		ts_header_char_array[4];    
    char 		pat_section_char_array[184];    
    uint32_t            crc = 0;        
    XDEBUG_TRACE1_0("in");    
    
    m_pat_version_number++; /* will start from one first time, is it a problem ?? */
    
    memset(&ts_header, 0, sizeof(TS_HEADER));
    memset(&pat_section, 0, sizeof(PAT_SECTION));
    
    ts_header.sync_byte 	       = 0x47;
    ts_header.error_indicator 	       = 0;
    ts_header.payload_start_indicator  = 1;	/* pusi, indicate that this is start of  the PSI */
    ts_header.transport_priority       = 1;
    ts_header.pid_a 		       = 0;	/* PAT PID is "0" */ 
    ts_header.pid_b 		       = 0;	
    ts_header.scrambled_control        = 0;          /* bin 00 clear */
    ts_header.adaptation_field_control = 1;	/* bin 01 means no adaptation field */
    ts_header.continuity_counter       = m_pat_counter % 16;  /* start from '0'  incresed by one (modulu 16)) every PAT packet*/    
    
    XDEBUG_TRACE1_1("ts_header.continuitybrun_counter", ts_header.continuity_counter);
    
    SerializeTsHeader(&ts_header, ts_header_char_array);
    
    /* split thegiven pmt_pid to the high 5 bite anbd low 8 bits */
    GetPid2Parts(pmt_pid,
		 &high_5_bits_of_pmt_pid,
		 &low_8_bits_of_pmt_pid);     
    
    pat_section.pointer_field 		 = 0x00;
    pat_section.table_id 		 = 0x00;  /* pat table  is always 0*/
    pat_section.section_syntax_indicator = 1;
    pat_section.zero 			 = 0;
    pat_section.reserved1 		 = 0x3; /* bin 11*/
    pat_section.section_length_a 	 = 0;     /* from this filed the section length is 13 Bytes (0xd) including the crc */
    pat_section.section_length_b         = 0xd;
    pat_section.ts_id_a 		 = 0;
    pat_section.ts_id_b 		 = 0;
    pat_section.reserved2 		 = 3; /*bin 11*/
    pat_section.version_number           = m_pat_version_number % 32;
    pat_section.current_next_indicator 	 = 1;
    pat_section.section_number 		 = 0x00;
    pat_section.last_section_number 	 = 0x00;
    pat_section.program_number_a 	 = 0;
    pat_section.program_number_b 	 = 0;
    pat_section.reserved3_ 		 = 7; /*bin 111*/
    pat_section.pmt_pid_a                = high_5_bits_of_pmt_pid;
    pat_section.pmt_pid_b                = low_8_bits_of_pmt_pid;
    GenCrcTable();
    crc		                         = UpdateCrc(0x80000000L,
						     (char *)(&pat_section +1),	/*skipping one byte (the pointer field byte) */
						     12 /* from the pointer field end to the crc we have 12 bytes of data */);    

    pat_section.crc[0] |= ((crc & 0xFF000000) >> 24);	    
    pat_section.crc[1] |= ((crc & 0x00FF0000) >> 16);	       
    pat_section.crc[2] |= ((crc & 0x0000FF00) >> 8);
    pat_section.crc[3] |= ((crc & 0x000000FF));


    SerializePatSection(&pat_section, pat_section_char_array, sizeof(pat_section_char_array));        
    
    /* clear the 188 bytes of the given pat buffer before populating it with the data prepared above */
    memset(p_pat, 0, 188);    
    
    /* copy the ts header to the start of the pat buffer */
    memcpy(p_pat, &ts_header_char_array, sizeof(ts_header_char_array));
	
    memcpy(p_pat + sizeof(ts_header), &pat_section_char_array, sizeof(pat_section));    
    
    XDEBUG_TRACE1_1("sizeof(pat_section)=%d", sizeof(PAT_SECTION));
    
    /* set the bytes from the PAT section end to the end of the packet as staff bytes (0xFF) */
    memset(p_pat + sizeof(ts_header) + sizeof(pat_section), 
	   0xFF, 
	   188 -(sizeof(ts_header) + sizeof(pat_section)));
    
    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS BLOB_INJECTOR_FILTER::PreparePmt(_in_  char   *p_pmt,
					   _in_  XULONG  max_pmt_size,
					   _in_  char   *p_pmt_section,
					   _in_  XULONG  pmt_section_size,
					   _in_  XULONG  pmt_pid,
					   _out_ XULONG *p_actual_pmt_block_size)
{
    XDEBUG_DEFINE_FUNC_INFO("PreparePmt");    
    
    MS_STATUS 		ms_status 	       = MS_STATUS_OK; 
    unsigned int       	j 		       = 0;
    unsigned int       	i 		       = 0;
    TS_HEADER 		ts_header;
    unsigned int 	high_5_bits_of_pmt_pid = 0;
    unsigned int 	low_8_bits_of_pmt_pid  = 0;
    char 		ts_header_char_array[4];    
    XULONG              left_bytes_to_packetize = 0;
    int                 current_payload_size = 0;
    
    XDEBUG_TRACE1_0("in");
    
    left_bytes_to_packetize = pmt_section_size;
    
    *p_actual_pmt_block_size = 188 * (pmt_section_size/184 + 
				      ((pmt_section_size%184 != 0) ? 1 : 0)); /*adding another packet if there is reminder*/
    
    XDEBUG_TRACE1_1("p_actual_pmt_block_size=%lu", p_actual_pmt_block_size);

    /* split the given pmt_pid to the high 5 bite anbd low 8 bits */
    GetPid2Parts(pmt_pid,
		 &high_5_bits_of_pmt_pid,
		 &low_8_bits_of_pmt_pid); 
    
    while(left_bytes_to_packetize != 0)
    {
	/* increasing the continuity counter by one for every PMT packet in the PMT blob,
	   the first one should stay '0' */		
	if(i>0)
	{
	    m_pmt_counter ++;
	}
			
	memset(&ts_header, 0, sizeof(ts_header));    

	ts_header.sync_byte 	           = 0x47;
	ts_header.error_indicator 	   = 0;
	ts_header.payload_start_indicator  = 1;	/* pusi, indicate that this is start of the PSI */
	ts_header.transport_priority       = 1;
	ts_header.pid_a 		   = high_5_bits_of_pmt_pid;
	ts_header.pid_b 		   = low_8_bits_of_pmt_pid;
	ts_header.scrambled_control        = 0; /*bin 00 clear */
	ts_header.adaptation_field_control = 1;	/* bin 01 means no adaptation field */
	ts_header.continuity_counter       = m_pmt_counter % 16;  /* start from '0'  incresed by one (modulus 16)) every PMT packet*/

	SerializeTsHeader(&ts_header, ts_header_char_array);
	
	for(j=0;j<sizeof(ts_header);j++)
	{
	    XDEBUG_TRACE1_2("ts_header[%d]=%x",j,ts_header_char_array[j]);
	}
	
	/* copy the ts header to the start of th packet */
	memcpy(p_pmt + (i*188),
	       &ts_header_char_array,
	       sizeof(ts_header_char_array));
	
	if(left_bytes_to_packetize > 184)
	{
	    current_payload_size = 184;
	    /*preparing teh value for the next iterarition */
	    left_bytes_to_packetize = pmt_section_size - 184;
	}
	else
	{
	    current_payload_size = left_bytes_to_packetize;
	    /*preparing teh value for the next iterarition */
	    left_bytes_to_packetize = 0;
	}	
	
	/* copying the relevant pmt_section part to the TS packet */
	memcpy(p_pmt + (i*188) + sizeof(ts_header),
	       p_pmt_section + (pmt_section_size - left_bytes_to_packetize - current_payload_size),
	       current_payload_size);
	
	/* add staff bytes in the last PMT packet if needed */
	if(current_payload_size < 184)
	{
	    /* mark the bytes from the PMT section end to the packet end as staff bytes (0xFF) */
	    memset(p_pmt + (i*188) + sizeof(ts_header) + current_payload_size, 
		   0xFF, 
		   184 - current_payload_size);	
	}
	
	i++;
    }          
    
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::SerializeTsHeader(TS_HEADER *p_ts_header, char *p_4_bytes_buffer)
{
    XDEBUG_DEFINE_FUNC_INFO("SerializeTsHeader");

    int  i =0;    
    XDEBUG_TRACE3_0("in");    
    
    /* serializing the ts header to ensure it's ordered properly and to avoid care about LITTLE/BIG ENDIANS */ 
    memset(p_4_bytes_buffer, 0, 4);
    
    p_4_bytes_buffer[0] = p_ts_header->sync_byte;
    
    p_4_bytes_buffer[1] |= (p_ts_header->error_indicator << 7);
    p_4_bytes_buffer[1] |= (p_ts_header->payload_start_indicator << 6);
    p_4_bytes_buffer[1] |= (p_ts_header->transport_priority  << 5);	
    p_4_bytes_buffer[1] |=  p_ts_header->pid_a;
    
    p_4_bytes_buffer[2] |= p_ts_header->pid_b;
    
    p_4_bytes_buffer[3] |=  (p_ts_header->scrambled_control << 6);
    p_4_bytes_buffer[3] |=  (p_ts_header->adaptation_field_control  << 4);	
    p_4_bytes_buffer[3] |=  (p_ts_header->continuity_counter);

    for(i=0; i<4; i++)
    {
	XDEBUG_TRACE1_2("p_4_bytes_buffer[%d]=%d",i, p_4_bytes_buffer[i]);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::SerializePatSection(PAT_SECTION *p_pat_section, char *p_serialized_buffer, XULONG serialized_buffer_size)
{
    XDEBUG_DEFINE_FUNC_INFO("SerializePatSection");
    
    XDEBUG_TRACE3_0("in");        

    MS_ASSERT(serialized_buffer_size >= sizeof(PAT_SECTION));

    memset(p_serialized_buffer, 0, serialized_buffer_size);
    
    /* serializing the ts header to ensure it's ordered properly and to avoid care about LITTLE/BIG ENDIANS */     
    p_serialized_buffer[0] |= p_pat_section->pointer_field;
    
    p_serialized_buffer[1] |= p_pat_section->table_id;
    
    p_serialized_buffer[2] |= (p_pat_section->section_syntax_indicator << 7);
    p_serialized_buffer[2] |= (p_pat_section->zero << 6);	    
    p_serialized_buffer[2] |= (p_pat_section->reserved1 << 4);
    p_serialized_buffer[2] |= p_pat_section->section_length_a;	    
    
    p_serialized_buffer[3] |= p_pat_section->section_length_b;
    
    p_serialized_buffer[4] |= p_pat_section->ts_id_a;	    
    
    p_serialized_buffer[5] |= p_pat_section->ts_id_b;	    
    
    p_serialized_buffer[6] |= (p_pat_section->reserved2 << 6);	    
    p_serialized_buffer[6] |= (p_pat_section->version_number << 1);	    
    p_serialized_buffer[6] |= p_pat_section->current_next_indicator;	    
    
    p_serialized_buffer[7] |= p_pat_section->section_number;	    
    
    p_serialized_buffer[8] |= p_pat_section->last_section_number;	    
    
    p_serialized_buffer[9] |= p_pat_section->program_number_a;	    
    
    p_serialized_buffer[10] |= p_pat_section->program_number_b;	    
    
    p_serialized_buffer[11] |= (p_pat_section->reserved3_ << 5);	    
    p_serialized_buffer[11] |= p_pat_section->pmt_pid_a;	    
    
    p_serialized_buffer[12] |= p_pat_section->pmt_pid_b;	    
    
    /* 4 CRC bytes */
    p_serialized_buffer[13] |= p_pat_section->crc[0];
    p_serialized_buffer[14] |= p_pat_section->crc[1];
    p_serialized_buffer[15] |= p_pat_section->crc[2];
    p_serialized_buffer[16] |= p_pat_section->crc[3];
    
    return;
}


/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::PrepareNextBlobToPushIfNeeded(BLOB_TYPE blob_type)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareNextRecordingPmtBlob");
    
    XDEBUG_TRACE3_0("in");
    
    switch (blob_type)
    {
	case E_BLOB_TYPE_INVALID:
	case E_BLOB_TYPE_LAST:
	    break;
	case E_BLOB_TYPE_ADD_PMT_TO_RECORDED_FILE:			
	    PrepareNextRecordingPmtBlob();
	    break;	 	    
    }
    
    return;
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::PrepareNextRecordingPmtBlob()
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareNextRecordingPmtBlob");
    
    BLOB_INJECTOR_REQUEST 	msg;
    
    XDEBUG_TRACE1_0("in");

    UpdatePat(m_clear_recording_pmt_buffer);
    
    UpdatePmt(m_clear_recording_pmt_buffer + 188,
	      m_clear_recording_pmt_buffer_size - 188 /* reducing the pat length */);
    
    PrintClearRecordingPmtBlob();    

    memset(m_p_recording_pmt_buffer,
	   0,
	   MSUTILS::Lcm(DiskSectorSize, 188));
    
    memcpy(m_p_recording_pmt_buffer,
	   m_clear_recording_pmt_buffer,
	   m_clear_recording_pmt_buffer_size);      
    
    /* adding null packets to the buffer after the pat, pmt */
    MSUTILS::PadBufferWithNullPackets(m_p_recording_pmt_buffer + m_clear_recording_pmt_buffer_size, /* start null padding after the pat pmt data */
				      188, /* packet size */
				      MSUTILS::Lcm(DiskSectorSize, 188) - m_clear_recording_pmt_buffer_size,
				      true); /* do sync */


    /* save the blob info for later use */
    m_recording_pmt_blob_info.type   = E_BLOB_TYPE_ADD_PMT_TO_RECORDED_FILE;
    m_recording_pmt_blob_info.p_blob = m_p_recording_pmt_buffer;
    m_recording_pmt_blob_info.size   = MSUTILS::Lcm(DiskSectorSize, 188);
    XI64Set(&m_recording_pmt_blob_info.packet_num_to_be_pushed64,
	    &ms_zero64); /* will be updated later up to needs */			

    /*
      sending the blob to encryption will start the sequence of
      1) encrypt the blob
      2)update the injection criteria
      3) add it to the blobs queue
    */
    msg.type 		     		       	= BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB;
    msg.u.encrypt_blob.xcon                     = m_p_item->GetXconnection();
    msg.u.encrypt_blob.blob_encrypt_func        = m_recording_pmt_encrypt_func;
    msg.u.encrypt_blob.done_cb                  = RecordingPmtEncryptionDoneCallback;
    msg.u.encrypt_blob.p_user_data              = NULL;	/* no need user data, as this is internal blob update, 'initial blob ready' was already informed to the client */
    msg.u.encrypt_blob.p_blob_info 		= &m_recording_pmt_blob_info;
    
    /* Encrypting the pmt buffer using a given CB function */
    FRONTEND_CallNfyFunc(BlobInjectorFrontEndCallback,
			 this, /* internal user data */
			 &msg,
			 sizeof(msg));    

    return;
}
/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::UpdatePat(char* p_pat)
{
    
    XDEBUG_DEFINE_FUNC_INFO("UpdatePat");
 
    /* currently the update includes the continuity counter and the CRC only */
    char    	       *p_ts_header; 
    char               *p_pat_section;
    int                 crc_position = 0;
    uint32_t            crc = 0;        
    
    p_ts_header = p_pat;
    p_pat_section   = p_pat + sizeof(TS_HEADER);
    
    /* updating the continuity counter */
    m_pat_counter++;    
    p_ts_header[3] &= 0xf0; /*zeroing the 4 bits of the continuity counter */
    p_ts_header[3] |= m_pat_counter % 16; /* update these 4 bits with the new continuity counter value */

    XDEBUG_TRACE1_1("m_pat_counter=%d", m_pat_counter%16);    
    /* updating the crc */
    crc = UpdateCrc(0x80000000L,
		    (char *)(&p_pat_section + 1),	/*skipping the pointer field byte */
		    12 /* from the pointer field end to the crc we have 12 bytes of data */);    
    
    XDEBUG_TRACE1_1("crc=%x", crc);

    /* the 4 last bytes of the pat section are the crc, so we are using sizeof(PAT_SECTION)-4 as the position of the first crc bytes */
    crc_position 		    = sizeof(PAT_SECTION)- 4; 
    p_pat_section[crc_position]     = ((crc & 0xFF000000) >> 24);	    
    p_pat_section[crc_position + 1] = ((crc & 0x00FF0000) >> 16);	       
    p_pat_section[crc_position + 2] = ((crc & 0x0000FF00) >> 8);
    p_pat_section[crc_position + 3] = ((crc & 0x000000FF));

    return;    
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::UpdatePmt(char* 	p_pmt,
				     XULONG 	pmt_blob_length)
{

    XDEBUG_DEFINE_FUNC_INFO("UpdatePmt");
 
    /* the update includes the continuity counter only, as the section remains the same as given from client*/
    char   	*p_ts_header; 
    unsigned int 	 i = 0;
    
    /* verifying the given PMT blob length is in packet size quantum */
    MS_ASSERT((pmt_blob_length % 188) == 0);
    
    for(i=0; i<(pmt_blob_length)/188; i++)
    {
	p_ts_header = p_pmt + (i*188);
	
	/* updating the continuity counter */
	m_pmt_counter++;    
	p_ts_header[3] &= 0xf0; /*zeroing the 4 bits of the continuity counter */
 	p_ts_header[3] |= m_pmt_counter % 16; /* update these 4 bits with the new continuity counter value */
	
	XDEBUG_TRACE1_1("update pmt[i]: m_pmt_counter=%d", m_pmt_counter%16);    
    }
}

/*---------------------------------------------------------------------------*/
void BLOB_INJECTOR_FILTER::GenCrcTable()
    /* generate the table of CRC remainders for all possible bytes */
{ 
    register int i, j;  
    register unsigned long crc_accum;

    for ( i = 0;  i < 256;  i++ )
    { 
	crc_accum = ( (unsigned long) i << 24 );
	for ( j = 0;  j < 8;  j++ )
	{
	    if ( crc_accum & 0x80000000L )
	    {
		crc_accum =
		    ( crc_accum << 1 ) ^ POLYNOMIAL;
	    }
	    else
	    {
		crc_accum =
		    ( crc_accum << 1 ); 
	    }
	}
	m_pat_crc_table[i] = crc_accum;
    }
    return; 
}

/*---------------------------------------------------------------------------*/
XULONG BLOB_INJECTOR_FILTER::UpdateCrc(unsigned long crc_accum,
				       char *p_data_blk,
				       int data_blk_size)
/* update the CRC on the data block one byte at a time */
{ 
    register int i, j;
    for ( j = 0;  j < data_blk_size;  j++ )
    { 
	i 	  = ( (int) ( crc_accum >> 24) ^ *p_data_blk++ ) & 0xff;
	crc_accum = ( crc_accum << 8 ) ^ m_pat_crc_table[i]; 
    }
    return crc_accum; 
}


/*---------------------------------------------------------------------------*/
void  BLOB_INJECTOR_FILTER::GetPid2Parts(_in_ XULONG 		 pid_value,
					 _out_  unsigned int 	*p_5_high_bits_value,
					 _out_  unsigned int 	*p_8_low_bits_value)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPid2Parts");
    
    XULONG high_5_bits_mask = 0x00001F00; /* only the 5 bits of the second byte are set */
    XULONG low_8_bits_mask = 0x000000FF; /* only the 8 low bits are set */
    
    *p_5_high_bits_value = (high_5_bits_mask & pid_value) >> 8; /* shift right 8 to get the value of these 5 bits */
    *p_8_low_bits_value  =  low_8_bits_mask & pid_value;   /* no need to shift ad the mask gigves the lowest 8 bits */
    
    XDEBUG_TRACE1_3("pid_value=%lu, 5_high_bits_value=%d, 8_low_bits_value=%d",
		    pid_value,
		    *p_5_high_bits_value,
		    *p_8_low_bits_value);
    return;
}

/*---------------------------------------------------------------------------*/ 
void  BLOB_INJECTOR_FILTER::PrintClearRecordingPmtBlob()
{
    char         pat_packet_title[256] = "----prepared pat----\0";
    char         pmt_packet_title[256] = "----prepared pmt----\0";
    XULONG          i =0;
    
    /* print the PAT */
    MSUTILS::PrintPacket(pat_packet_title,
			 m_clear_recording_pmt_buffer,					      
			 188);
    
    /* printing the PMT blob packets*/
    for (i=0; i<((m_clear_recording_pmt_buffer_size -188)/188)/* num PMT packets*/;  i++) 
    {
	MSUTILS::PrintPacket(pmt_packet_title,
			     (m_clear_recording_pmt_buffer + 188)  + (i*188), /* +188 to skip the PAT */
			     188);	
    }
    
    return;

}

/*---------------------------------------------------------------------------*/ 
MS_STATUS BLOB_INJECTOR_FILTER::LoadConfiguration()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");
    MS_STATUS ms_status = MS_STATUS_OK;
    
    /* load MaxLocalRecordings -
       determine how many such buffers may be neccesary */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalRecordings",
					       &MaxLocalRecordings);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char 	*BLOB_INJECTOR_FILTER::StateToString(_in_ BLOB_INJECTOR_FSM_STATE  fsm_state)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("StateToString");
    
    switch(fsm_state)
    {
	case E_FSM_STATE_IDLE:
	    return "E_FSM_STATE_IDLE";
		break;
	case E_FSM_STATE_WAIT_BLOBS_DATA_WAS_READ:
	    return "E_FSM_STATE_WAIT_BLOBS_DATA_WAS_READ";
		break;
	case E_FSM_STATE_WAIT_PARTIAL_DATA_WAS_READ:
	    return "E_FSM_STATE_WAIT_PARTIAL_DATA_WAS_READ";
		break;
	case E_FSM_STATE_WAIT_FINAL_DATA_WAS_READ:
	    return "E_FSM_STATE_WAIT_FINAL_DATA_WAS_READ";
	    break;
	case  E_FSM_STATE_INVALID:
	    return "E_FSM_STATE_INVALID";
		break;
	case E_FSM_STATE_LAST:
	    return "E_FSM_STATE_LAST";
		break;
    }

    MS_ASSERT_ZERO("invalid blob injector FSM state");
    return "Ilegal state";
}

/*---------------------------------------------------------------------------*/
const char 	*BLOB_INJECTOR_FILTER::FsmEventToString(_in_ BLOB_INJECTOR_FSM_EVENT fsm_event)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsmEventToString");

    switch(fsm_event)
    {
	case E_FSM_EVENT_READ_NEEDED:
	    return "E_FSM_EVENT_READ_NEEDED";
	    break;
	case E_FSM_EVENT_DATA_WAS_READ:
	    return "E_FSM_EVENT_DATA_WAS_READ";
	    break;
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
	    break;
	case E_FSM_EVENT_LAST:
	    return "E_FSM_EVENT_LAST";
	    break;
    }
    
    MS_ASSERT_ZERO("invalid blob injector FSM event");
    return "Ilegal event";

}

/*---------------------------------------------------------------------------*/
const char 	*BLOB_INJECTOR_FILTER::BlobTypeToString(BLOB_TYPE blob_type)
{

    XDEBUG_DEFINE_FUNC_INFO("BlobTypeToString");

    switch(blob_type)
    {
	case E_BLOB_TYPE_ADD_PMT_TO_RECORDED_FILE:
	    return "E_BLOB_TYPE_ADD_PMT_TO_RECORDED_FILE";
	    break;
	case E_BLOB_TYPE_INVALID:
	    return "E_BLOB_TYPE_INVALID";
	    break;
	case E_BLOB_TYPE_LAST:
	    return "E_BLOB_TYPE_LAST";
	    break;
    }
    
    MS_ASSERT_ZERO("ilegal blob type");
    return "Ilegal blob type";
}
#endif
