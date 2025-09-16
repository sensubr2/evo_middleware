 /*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: akatz    $Date: 1/4/2012    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "device_resolver.h"

} // extern "C"

#include "ms_utils.hpp"
#include "ms_common.hpp"
#include "drm_gpdma_client.hpp"

#define WITH_DEBUG_PRINTS 

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_GPDMA_CLIENT_FILE_ID, "DRM_GPDMA_CLIENT");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/


/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
MS_STATUS DRM_GPDMA_CLIENT::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    XDEBUG_TRACE1_0("In");
    CallGPDMAInit();
    return MS_STATUS_OK;
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");
    XDEBUG_TRACE1_0("In");
    CallGPDMATerm();
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::CallGPDMAInit(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::CallGPDMAInit");
    XDEBUG_TRACE1_0("in");
    EVENTMGR::CallNfyFunc(CallGPDMAInitCallback, NULL, NULL, 0);
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::CallGPDMAInitCallback(
    _in_ EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::CallGPDMAInitCallback");
    XDEBUG_TRACE1_0("in");
    CDI_SERVER_RegisterGPDMA(RegisterGPDMACallback, NULL);
}
/*===========================================================================*/
void DRM_GPDMA_CLIENT::CallGPDMATerm(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::CallGPDMATerm");
    XDEBUG_TRACE1_0("in");
    EVENTMGR::CallNfyFunc(CallGPDMATermCallback, NULL, NULL, 0);
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::RegisterGPDMACallback(
        _in_ CDISERVER_NFY_DATA *)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::RegisterGPDMACallback");
    XDEBUG_TRACE1_0("In");
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::CallGPDMATermCallback(
    _in_ EVENTMGR_NFY_DATA nfy_data)
{
    /* at the current, there is nothing to do upon termination */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::CallGPDMATermCallback");
    XDEBUG_TRACE1_0("in");
}

/*===========================================================================*/
DRM_GPDMA_CLIENT::DRM_GPDMA_CLIENT(_in_ TRACE_ASSOCIATION *p_parent)
    :DRM_CLIENT(p_parent)    
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT_Construct");
    XDEBUG_TRACE1_0("In");

    m_gpdma_dev_name[0] 	 = 0x0;
    m_gpdma_fd 			 = 0;
    m_gpdma_source_dev_name[0] 	 = 0x0;
    m_gpdma_source_buffer_offset = 0;
    m_gpdma_source_base_address  = NULL;   
    m_gpdma_source_buffer_size 	 = 0;    
    m_gpdma_dest_dev_name[0] 	 = 0x0;
    m_gpdma_dest_base_offset 	 = 0; 
    m_gpdma_dest_base_address 	 = NULL;     
    m_gpdma_dest_buffer_size 	 = 0;      

}

/*===========================================================================*/
DRM_GPDMA_CLIENT::~DRM_GPDMA_CLIENT()
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT_destructur");    
    XDEBUG_TRACE1_0("In");
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::DoProcessChunk(_in_ char *p_src,
				      _in_ char *p_intermediate,
				      _in_ char *p_dest,
				      _in_ unsigned int num_bytes,
				      _in_ FLUSH_INFO   *p_flush_info,
				      _in_ uint8_t *iv,
				      _in_ unsigned int garbage_before,
				      _in_ unsigned int garbage_after)

{
    XDEBUG_DEFINE_FUNC_INFO("ProcessChunk");
    MS_STATUS         ms_status = MS_STATUS_OK;
    OPERATION_INFO       op_info;

#ifdef WITH_DEBUG_PRINTS
    XDEBUG_TRACE1_0("In");
    XDEBUG_TRACE1_4("hMC=0x%x p_src  = 0x%X, p_dest = 0x%X, num_bytes = %d",
		    m_xcon,
		    p_src,
		    p_dest,
		    num_bytes );
#endif

    /* sanity checks */
    /* asserting alignment and length boundary for given pointers and length */
    if((m_max_block_length < num_bytes) || (m_min_block_length > num_bytes))
    {
	MS_ASSERT_ZERO("(m_max_block_length < num_bytes) || (m_min_block_length > num_bytes)");
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    if(!IS_ALIGNED(num_bytes, m_block_length_step))
    {
	MS_ASSERT_ZERO("!IS_ALIGNED(num_bytes, m_block_length_step)");
        XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    if(!IS_ALIGNED(p_src,     m_required_alignment))
    {
	MS_ASSERT_ZERO("!IS_ALIGNED(p_src,     m_required_alignment)");
        XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    if(!IS_ALIGNED(p_dest,    m_required_alignment))
    {
	MS_ASSERT_ZERO("!IS_ALIGNED(p_dest,    m_required_alignment)");
        XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }

    RegisterForEvents();
    StartGPDMAChannelList(p_src, p_dest, num_bytes, p_flush_info);    

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;
        /* Notify To Filter */
        NotifyOperationDone(MS_DRM_STATUS_ERROR,
                            op_info);
    }
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::DoSetBuffers(_in_ char * srcAddress,
				    _in_ uint32_t srcSize,
				    _in_ DeviceInstance src_device_instance,
				    _in_ char * destAddress,
				    _in_ uint32_t destSize,
				    _in_ DeviceInstance dest_device_instance)
{

    OPERATION_INFO    op_info;    
    XDEBUG_DEFINE_FUNC_INFO("DoSetBuffers");    
    XDEBUG_TRACE1_0("In");

    SetSrcBuffer(srcAddress,srcSize);
    SetDestBuffer(destAddress,destSize);

    op_info.type = E_DRM_OPERATION_SET_BUFFERS;
    /* Notify To Filter */
    NotifyOperationDone(MS_DRM_STATUS_OK,
			op_info);
}


/*===========================================================================*/
void DRM_GPDMA_CLIENT::DoConfigure(DRM_IDENTIFIER               drm_id,
				   const char *                 src_dev_name,
				   uint32_t                     src_base_offset,
				   const char *                 dest_dev_name,
				   uint32_t                     dest_base_offset,
				   DRM_SESSION_MODE             drm_session_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("DoConfigure");
    int 		str_len = 0;
    MS_STATUS         	ms_status 	= MS_STATUS_OK;
    OPERATION_INFO      op_info;
    XDEBUG_TRACE1_0("In");
    
    str_len = strlen(src_dev_name) + 1;
    if (str_len > (int)NDS_MAX_DEV_LENGTH){
	MS_ASSERT_ZERO("str_len > NDS_MAX_DEV_LENGTH");
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    /*  strncpy will stop the copy if a '\0' was spotted before NDS_MAX_DEV_LENGTH. */
    strncpy(m_gpdma_source_dev_name, src_dev_name, str_len);
    m_gpdma_source_buffer_offset = src_base_offset;
    
    str_len = strlen(dest_dev_name) + 1;
    if (str_len > (int)NDS_MAX_DEV_LENGTH){
	MS_ASSERT_ZERO("str_len > NDS_MAX_DEV_LENGTH");
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    /*  strncpy will stop the copy if a '\0' was spotted before NDS_MAX_DEV_LENGTH. */
    strncpy(m_gpdma_dest_dev_name, dest_dev_name, NDS_MAX_DEV_LENGTH);
    m_gpdma_dest_base_offset = dest_base_offset;
   
    XDEBUG_TRACE1_5("hMC=0x%x m_gpdma_source_dev_name=%s m_gpdma_source_buffer_offset=%d m_gpdma_dest_dev_name=%s m_gpdma_dest_base_offset=%d",
		    m_xcon,
		    m_gpdma_source_dev_name,
		    m_gpdma_source_buffer_offset,
		    m_gpdma_dest_dev_name,
		    m_gpdma_dest_base_offset);

    /* first resolve and then prepare */
    ResolveGPDMADevice();

XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        op_info.type = E_DRM_OPERATION_CONFIGURE;
        /* Notify To Filter */
        NotifyOperationDone(MS_DRM_STATUS_ERROR,
                            op_info);
    }
}

void DRM_GPDMA_CLIENT::DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					    _in_ DRM_CHUNK_POLARITY polarity,
					    _in_ bool dtcp_flag)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetChunkProperties");   
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_SET_CHUNK_PROPERTIES;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
			op_info);
}

void DRM_GPDMA_CLIENT::DoGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
					  _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoGetDrmInfoByType");   

    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_GET_DRM_INFO;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
			op_info);
}

void DRM_GPDMA_CLIENT::DoSetSublicenseIndex(_in_ uint8_t *sub_license_buffer,
					    _in_ unsigned int sub_license_size)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetSublicenseIndex");   
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_SET_SUBLICENSE;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
			op_info);
}


void DRM_GPDMA_CLIENT::ResolveGPDMADevice()
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveGPDMADevice");
    MS_DEVICE_TYPE gpdma_to_resolve[] = { E_MS_DEV_TYPE_GPDMA_CHANNEL};

    /* Ask the device resolver to resolve the devices */

    XDEBUG_TRACE1_1("hMC=0x%x Requesting the device resolver to resolve the devices",
		    m_xcon);
    DEVRESOLVER_ResolveDevice(m_xcon,
                              gpdma_to_resolve,
                              1,
                              this,
                              ResolveGPDMADeviceCallback);
}

void DRM_GPDMA_CLIENT::ResolveGPDMADeviceCallback(
    void                  *p_user_data,
    XCONNECTION            xconn,
    RESOLVE_DEVICE_RESULT *p_results,
    int                    num_results)
{
    return ((DRM_GPDMA_CLIENT*)p_user_data)->ResolveGPDMADeviceCallbackHandler(xconn,
									       p_results,
									       num_results);
}


void DRM_GPDMA_CLIENT::ResolveGPDMADeviceCallbackHandler(
    XCONNECTION            xconn,
    RESOLVE_DEVICE_RESULT *p_results,
    int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO("ResolveGPDMADeviceCallback");
    
    MS_STATUS         ms_status = MS_STATUS_OK;
    OPERATION_INFO    op_info;

    /* sanity checks */
    if ((num_results != 1) || (xconn != m_xcon))
    {
        MS_ASSERT_ZERO("(num_results != 1) || (xconn != m_xcon)");
        XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
   
    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(ms_status, p_results[0].resolve_status);
    }
      
    switch(p_results[0].dev_type)
    {
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    if(SetDeviceName(p_results[0].dev_path) != MS_STATUS_OK)	    
	    {
		MS_ASSERT_ZERO("SetDeviceName(p_results[0].dev_path) != MS_STATUS_OK");
		XERR_RAISE(ms_status,MS_STATUS_ERROR);
	    }
	    XDEBUG_TRACE1_2("hMC=0x%x Resolved gpdma is %s",
			    m_xcon,
			    m_gpdma_dev_name);
	    break;
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_CMD:
	case E_MS_DEV_TYPE_REMUX:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_IPTV_INPUT:
	case E_MS_DEV_TYPE_TRANSCODER:
	case E_MS_DEV_TYPE_MUXER:
	case E_MS_DEV_TYPE_VIDEO_ENCODER:
	case E_MS_DEV_TYPE_AUDIO_ENCODER:

	    MS_ASSERT_ZERO("Did not expect to resolve this device");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
		
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid dev type");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }
    
XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	op_info.type = E_DRM_OPERATION_CONFIGURE;
	/* Notify To Filter */
	NotifyOperationDone(MS_DRM_STATUS_ERROR, 
			    op_info);

    }
    else
    {
	/* continue with GPDMA configuration */
	Prepare();
    }
}


void DRM_GPDMA_CLIENT::DoUnconfigure()
{
    XDEBUG_DEFINE_FUNC_INFO("DoUnconfigure");
    XDEBUG_TRACE1_0("In");   

    CDISERVER_TerminateGPDMADevices(
	this->m_gpdma_fd,
	TerminateGPDMADevicesCallback,
	this);
}



/*===========================================================================*/
MS_STATUS DRM_GPDMA_CLIENT::Prepare()
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT::Prepare");
    XDEBUG_TRACE1_0("In");
    CDISERVER_PrepareGPDMADevices(
	m_gpdma_dev_name,
	m_gpdma_source_dev_name,
	m_gpdma_dest_dev_name,
	PrepareGPDMADevicesCallback,
	this);
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS DRM_GPDMA_CLIENT::SetDeviceName(
        _in_ const char    * dev_name)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT::SetDeviceName");
    int dev_name_len;
    XDEBUG_TRACE1_0("In");
    dev_name_len = strlen(dev_name) + 1;
    if (dev_name_len > (int)NDS_MAX_DEV_LENGTH){
        MS_ASSERT_ZERO("dev_name_len > NDS_MAX_DEV_LENGTH");
        return MS_STATUS_ERROR;
    }
    strncpy(m_gpdma_dev_name, dev_name, dev_name_len);    /*  strncpy will stop the copy if a '\0' was spotted before NDS_MAX_DEV_LENGTH.
                                                                    It will also memset the array to 0x0*/
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS DRM_GPDMA_CLIENT::SetSrcBuffer(
        _in_ char * srcAddress,
        _in_ uint32_t srcSize)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT::SetSrcBuffer");
    XDEBUG_TRACE1_0("In");
    XDEBUG_TRACE1_2("given srcAddress = 0x%X, srcSize = %lu", srcAddress, srcSize);
    m_gpdma_source_base_address	= srcAddress;
    m_gpdma_source_buffer_size		= srcSize;
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS DRM_GPDMA_CLIENT::SetDestBuffer(
        _in_ char * destAddress, uint32_t destSize)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT::SetDestBuffer");
    XDEBUG_TRACE1_0("In");
    XDEBUG_TRACE1_2("given destAddress = 0x%X, destSize = %lu", destAddress, destSize);
    m_gpdma_dest_base_address	= destAddress;
    m_gpdma_dest_buffer_size	= destSize;
    return MS_STATUS_OK;
}


/*===========================================================================*/
void DRM_GPDMA_CLIENT::RegisterForEvents(void)
{
#ifdef WITH_DEBUG_PRINTS
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT::RegisterForEvents");
    XDEBUG_TRACE1_1("hMC=0x%x In",
		    m_xcon);
#endif

#ifdef ENABLE_NAGRA_DRM_SIM
    short requested_events = MS_PORT_POLLIN;
#else
    short requested_events = MS_PORT_POLLPRI;
#endif

    EVENTMGR::RegisterEventNfyFunc(GPDMAEventCallback,
				   m_gpdma_fd,
				   requested_events,
				   -1, /* no timeout is required..*/
				   this,
				   &m_gpdma_event_reg_handle);
}


/*===========================================================================*/
void DRM_GPDMA_CLIENT::StartGPDMAChannelList(_in_ char *p_src,
					     _in_ char *p_dest,
					     _in_ unsigned int num_bytes,
					     _in_ FLUSH_INFO   *p_flush_info)
{
#ifdef WITH_DEBUG_PRINTS
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT::StartGPDMAChannelList");
    XDEBUG_TRACE1_1("hMC=0x%x in",
		    m_xcon);
#endif

    this->m_gpdma_channel_list.numBlocksToAdd =1 ;

    m_gpdma_data_block.block[0].scramblingMode = USE_SCRAMBLING_MODE ;
    m_gpdma_data_block.block[0].sourceOffset = (p_src - m_gpdma_source_base_address) + m_gpdma_source_buffer_offset;
    m_gpdma_data_block.block[0].destinationOffset = (p_dest - m_gpdma_dest_base_address) + m_gpdma_dest_base_offset;
    m_gpdma_data_block.block[0].length = num_bytes;

    m_gpdma_channel_list.blocks = this->m_gpdma_data_block.block ;
    
    CDISERVER_StartGPDMAChannelList(
            m_gpdma_fd,
            &(m_gpdma_channel_list),
	    p_flush_info,
            StartGPDMAChannelListCallback,
            this);
}

/*===========================================================================*/
void DRM_GPDMA_CLIENT::GPDMAEventCallback(
        _in_ EVENTMGR_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::GPDMAEventCallback");
#ifdef WITH_DEBUG_PRINTS
    XDEBUG_TRACE1_0("in");
#endif
    DRM_GPDMA_CLIENT           *p_gpdma;

    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
        /* gpdma event occured */
        p_gpdma = (DRM_GPDMA_CLIENT*)data.data.event_occured_data.p_user_data;
        p_gpdma->GPDMAEventHandler(data);
    }

    else  /* data.type != E_EVENTMGR_NFY_TYPE_EVENT_OCCURED */
    {
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);
        p_gpdma = (DRM_GPDMA_CLIENT*)data.data.registration_cancel_data.p_user_data;
        p_gpdma->GPDMAEventHandler(data);
    }
}

/*===========================================================================*/
void  DRM_GPDMA_CLIENT::StartGPDMAChannelListCallback(
        _in_ CDISERVER_NFY_DATA *p_data)
{
#ifdef WITH_DEBUG_PRINTS
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::StartGPDMAChannelListCallback");
    XDEBUG_TRACE1_0("in");
#endif
}

/*===========================================================================*/
void  DRM_GPDMA_CLIENT::PrepareGPDMADevicesCallback(
        _in_ CDISERVER_NFY_DATA * p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::PrepareGPDMADevicesCallback");
    DRM_GPDMA_CLIENT *p_this = (DRM_GPDMA_CLIENT *)p_data->p_user_data;
    OPERATION_INFO    op_info;
    XDEBUG_TRACE1_0("in");

    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_GPDMA_PREPARED);

    if (MS_STATUS_OK != p_data->ms_status)
    {
	op_info.type = E_DRM_OPERATION_CONFIGURE;
	/* Notify To Filter */
	p_this->NotifyOperationDone(MS_DRM_STATUS_ERROR, 
				    op_info);	
    }

    p_this->m_gpdma_fd =
            p_data->data.gpdma_prepared_data.gpdma_fd;
    p_this->m_max_block_lists =
            p_data->data.gpdma_prepared_data.gpdma_num_block_list_max;
    p_this->m_max_blocks_in_block_list =
            p_data->data.gpdma_prepared_data.gpdma_num_block_in_block_list_max;
    p_this->m_required_alignment =
            p_data->data.gpdma_prepared_data.gpdma_required_alignment;
    p_this->m_max_block_length =
            p_data->data.gpdma_prepared_data.gpdma_block_length_max;
    p_this->m_min_block_length = 
	p_data->data.gpdma_prepared_data.gpdma_block_length_min;
    p_this->m_block_length_step = 
	p_data->data.gpdma_prepared_data.gpdma_block_length_step;

    CDISERVER_GPDMASubscribeEvents(
            p_this->m_gpdma_fd,
            GPDMA_CHANNEL_EVENT_BLOCKLIST_COMPLETE,
            GPDMASubscribeEventsCallback,
            p_this);
}

/*===========================================================================*/
void  DRM_GPDMA_CLIENT::GPDMASubscribeEventsCallback(
        _in_ CDISERVER_NFY_DATA * p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::GPDMASubscribeEventsCallback");
#ifdef WITH_DEBUG_PRINTS
    XDEBUG_TRACE1_0("In");
#endif
    DRM_GPDMA_CLIENT      *p_gpdma = (DRM_GPDMA_CLIENT *)p_data->p_user_data;
    OPERATION_INFO    op_info;
    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_GPDMA_EVENT_SUBSCRIBED);
    

/* @shali tbd: I'm not sure why quantum and aligment differs. for now , I'll use the highest number*/
    if(p_gpdma->m_block_length_step < p_gpdma->m_required_alignment)
    {
        XDEBUG_WARN1_0("setting alignement to quantum since they use the same buffer..");
        p_gpdma->m_block_length_step = p_gpdma->m_required_alignment ;
    }
    else
    {
        XDEBUG_WARN1_0("setting alignement to quantum since they use the same buffer..");
        p_gpdma->m_required_alignment = p_gpdma->m_block_length_step ;
    }


    op_info.type = E_DRM_OPERATION_CONFIGURE;
    op_info.u.configure_op_info.num_op = E_DRM_NUM_OPERATIONS_ONE_OPERATIONS;
    op_info.u.configure_op_info.inplace_supported = false;
    op_info.u.configure_op_info.alignment = p_gpdma->m_required_alignment;
    op_info.u.configure_op_info.quantum_size_bytes = p_gpdma->m_block_length_step;
    op_info.u.configure_op_info.chunk_size_min_bytes = p_gpdma->m_min_block_length;
    op_info.u.configure_op_info.chunk_size_max_bytes = p_gpdma->m_max_block_length;

    if(p_data->ms_status == MS_STATUS_OK)
    {	
	/* Notify To Filter */
	p_gpdma->NotifyOperationDone(MS_DRM_STATUS_OK, 
				     op_info);
    }
    else
    {	
        /* Notify To Filter */
	p_gpdma->NotifyOperationDone(MS_DRM_STATUS_ERROR, 
				     op_info);
    }    
}

/*===========================================================================*/
void  DRM_GPDMA_CLIENT::GetEventCallback(
        _in_ CDISERVER_NFY_DATA * p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRM_GPDMA_CLIENT::GetEventCallback");
    DRM_GPDMA_CLIENT    *p_gpdma;
    OPERATION_INFO    	 op_info;

#ifdef WITH_DEBUG_PRINTS
    XDEBUG_TRACE1_0("in");
#endif
    p_gpdma = (DRM_GPDMA_CLIENT *)p_data->p_user_data;
    op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;

    if ((p_data->ms_status == MS_STATUS_OK) &&
            ((unsigned)p_data->data.gpdma_events.events & GPDMA_CHANNEL_EVENT_BLOCKLIST_COMPLETE))
    {
#ifdef WITH_DEBUG_PRINTS
        XDEBUG_TRACE1_0("E_CDISERVER_NFY_TYPE_GPDMA_LIST_COMPLETE_STATUS");
#endif
	p_gpdma->NotifyOperationDone(MS_DRM_STATUS_OK,
				     op_info);
    }
    else
    {
        MS_ASSERT_ZERO("E_CDISERVER_NFY_TYPE_GPDMA_LIST_COMPLETE_STATUS failed");	
	p_gpdma->NotifyOperationDone(MS_DRM_STATUS_ERROR,
                                     op_info);
    }
}

/*===========================================================================*/
void  DRM_GPDMA_CLIENT::TerminateGPDMADevicesCallback(
        _in_ CDISERVER_NFY_DATA * p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GPDMA::TerminateGPDMADevicesCallback");
    DRM_GPDMA_CLIENT      *p_gpdma;
    OPERATION_INFO         op_info;
    XDEBUG_TRACE1_0("In");
    p_gpdma = (DRM_GPDMA_CLIENT *)p_data->p_user_data;
    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_GPDMA_TERMINATED);

    op_info.type = E_DRM_OPERATION_UNCONFIGURE;
    if(p_data->ms_status == MS_STATUS_OK)
    {
	p_gpdma->NotifyOperationDone(MS_DRM_STATUS_OK,
				     op_info);
    }
    else
    {
	p_gpdma->NotifyOperationDone(MS_DRM_STATUS_ERROR,
				     op_info);
    }
}

/*===========================================================================*/
void  DRM_GPDMA_CLIENT::GPDMAEventHandler(
        _in_ EVENTMGR_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_GPDMA_CLIENT::GPDMAEventHandler");
    MS_STATUS              			ms_status = MS_STATUS_OK;
#ifdef WITH_DEBUG_PRINTS
    XDEBUG_TRACE1_1("hMC=0x%x in",m_xcon);
#endif
    if(data.type == E_EVENTMGR_NFY_TYPE_EVENT_OCCURED)
    {
#ifdef WITH_DEBUG_PRINTS      
	XDEBUG_TRACE1_1("hMC=0x%x got gpdma list compelated from the drivers",m_xcon);
#endif
        /* gpdma event occured */
        m_gpdma_event_reg_handle = 0;

        if (data.data.event_occured_data.fd == -1)
        {
            MS_XERR_AB(data.data.event_occured_data.fd != -1);
            XERR_RAISE(ms_status,MS_STATUS_ERROR);
        }

#ifdef ENABLE_NAGRA_DRM_SIM
        if ((data.data.event_occured_data.events != MS_PORT_POLLPRI) && (data.data.event_occured_data.events != MS_PORT_POLLIN))
        {
            XDEBUG_WARN1_2("(NOTE: using cdi_sim) Event received differs from POLLPRI|POLLIN and equals to %d , p_this = %x" ,
                    data.data.event_occured_data.events,
                    this);

            MS_XERR_AB((data.data.event_occured_data.events == MS_PORT_POLLPRI) || (data.data.event_occured_data.events == MS_PORT_POLLIN));
            XERR_RAISE(ms_status,MS_STATUS_ERROR);
        }
#else /* ENABLE_NAGRA_DRM_SIM */
        if (data.data.event_occured_data.events != MS_PORT_POLLPRI)
        {
            XDEBUG_WARN1_3("hMC=0x%x Event received differs from POLLPRI and equals to %d , p_this = %x" ,
			   m_xcon,
			   data.data.event_occured_data.events,
			   this);

            MS_XERR_AB(data.data.event_occured_data.events == MS_PORT_POLLPRI);
            XERR_RAISE(ms_status,MS_STATUS_ERROR);

        }
#endif  /* ENABLE_NAGRA_DRM_SIM */


	CDISERVER_GetGPDMAEvent(
	    m_gpdma_fd,
	    GetEventCallback,
	    this);
    }

    else  /* data.type != E_EVENTMGR_NFY_TYPE_EVENT_OCCURED */
    {
        XDEBUG_WARN1_2("hMC=0x%x received unexpected event %d ...", 
		       m_xcon, 
		       data.type);
        MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_REGISTRATION_CANCELED);

        /* mark that we are no longer registered at the event manager,
	   even though on UndoJob this is not really useful.. */
        m_gpdma_event_reg_handle = 0;
    }
    XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
        MS_ASSERT_ZERO("");

    }
}



