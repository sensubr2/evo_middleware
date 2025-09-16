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
  VSS last change:    $Author: akatz    $Date: 29/4/2012    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

extern "C" {
/* project include files */
#include "ms_xdebug.h"


} // extern "C"sunb

#include "drm_client.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_CLIENT_FILE_ID, "DRM_CLIENT");

/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
DRM_CLIENT::DRM_CLIENT(_in_ TRACE_ASSOCIATION *p_parent)
    :m_user_notify_func(NULL)
    ,m_p_user_data(NULL)
    ,m_timer_operation_type(E_DRM_OPERATION_INVALID)
    ,m_timer_start_time(0)
{
    SetParentTraceAssociation(p_parent);

    XDEBUG_DEFINE_FUNC_INFO("DRM_CLIENT_constructor");

    XDEBUG_TRACE1_0("In");

    m_timer.Construct(TimerAlarmCB, this);
    m_xcon = -1;
    m_msync_after_process = false;
}

/*===========================================================================*/
DRM_CLIENT::~DRM_CLIENT()
{
    XDEBUG_DEFINE_FUNC_INFO("~DRM_CLIENT");

    XDEBUG_TRACE1_0("In");

    if (XTRUE == m_timer.IsSet())
    {
	/* cancel the timer */
	m_timer.Cancel();
    }
}




/*===========================================================================*/

MS_STATUS DRM_CLIENT::ConvertMsDrmStatusToMsStatus(_in_ MS_DRM_STATUS  ms_drm_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertMsDrmStatusToMsStatus");
    switch(ms_drm_status)
    {
	case DRM_CLIENT::MS_DRM_STATUS_OK:
	case DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX:
	case DRM_CLIENT::MS_DRM_STATUS_NEW_INDEX_AND_LICENSE:
	case DRM_CLIENT::MS_DRM_STATUS_NEW_LICENSE:
	    return MS_STATUS_OK;

	case DRM_CLIENT::MS_DRM_STATUS_ERROR:
	case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR:
	case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX:
	case DRM_CLIENT::MS_DRM_STATUS_HW_ERROR:
	    return MS_STATUS_ERROR;
	case DRM_CLIENT::MS_DRM_STATUS_LAST:
	    return MS_STATUS_LAST;
    }

    MS_ASSERT_ZERO("Invalid MS_DRM_STATUS");
    return MS_STATUS_ERROR;
}

/*===========================================================================*/
const char*  DRM_CLIENT::MSDrmStatusToString(_in_ MS_DRM_STATUS  ms_drm_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MSDrmStatusToString");
    switch(ms_drm_status)
    {
	case DRM_CLIENT::MS_DRM_STATUS_OK:
	    return "MS_DRM_STATUS_OK";
	case DRM_CLIENT::MS_DRM_STATUS_ERROR:
	    return "MS_DRM_STATUS_ERROR";
	case DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX:
	    return "MS_DRM_STATUS_OK_NEW_INDEX";
	case MS_DRM_STATUS_NEW_INDEX_AND_LICENSE:
	    return "MS_DRM_STATUS_NEW_INDEX_AND_LICENSE";
	case MS_DRM_STATUS_NEW_LICENSE:
	    return "MS_DRM_STATUS_NEW_LICENSE";
	case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR:
	    return "MS_DRM_STATUS_AUTH_ERROR";
	case DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX:
	    return "MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX";
	case DRM_CLIENT::MS_DRM_STATUS_HW_ERROR:
	    return "MS_DRM_STATUS_HW_ERROR";
	case DRM_CLIENT::MS_DRM_STATUS_LAST:
	    return "MS_DRM_STATUS_LAST";
    }

    MS_ASSERT_ZERO("Invalid MS_DRM_STATUS");
    return "Illegal MS_DRM_STATUS";
}


/*===========================================================================*/
const char* DRM_CLIENT::DrmModeToString(_in_ DRM_NUM_OPERATION drm_mode)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmModeToString");

    switch(drm_mode)
    {
	case E_DRM_NUM_OPERATIONS_INVALID:
	    return "E_DRM_NUM_OPERATIONS_INVALID";
	case E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS:
	    return "E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS";
	case E_DRM_NUM_OPERATIONS_ONE_OPERATIONS:
	    return "E_DRM_NUM_OPERATIONS_ONE_OPERATIONS";
	case E_DRM_NUM_OPERATIONS_TWO_OPERATIONS:
	    return "E_DRM_NUM_OPERATIONS_TWO_OPERATIONS";
	case E_DRM_NUM_OPERATIONS_LAST:
	    return "E_DRM_NUM_OPERATIONS_LAST";
    }
    MS_ASSERT_ZERO("Invalid DRM_MODE to print");
    return "Illegal DRM_MODE";

}

/*===========================================================================*/
const char* DRM_CLIENT::DrmOperationToString(_in_ DRM_OPERATION_TYPE op_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmOperationToString");

    switch(op_type)
    {
	case E_DRM_OPERATION_INVALID:
	    return "E_DRM_OPERATION_INVALID";
	case E_DRM_OPERATION_CONFIGURE:
	    return "E_DRM_OPERATION_CONFIGURE";
	case E_DRM_OPERATION_SET_BUFFERS:
	    return "E_DRM_OPERATION_SET_BUFFERS";
	case E_DRM_OPERATION_SET_CHUNK_PROPERTIES:
	    return "E_DRM_OPERATION_SET_CHUNK_PROPERTIES";
	case E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE:
	    return "E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE";
	case E_DRM_OPERATION_PROCESS_CHUNK:
	    return "E_DRM_OPERATION_PROCESS_CHUNK";
	case E_DRM_OPERATION_UNCONFIGURE:
	    return "E_DRM_OPERATION_UNCONFIGURE";
	case E_DRM_OPERATION_NOTIFICATION:
	    return "E_DRM_OPERATION_NOTIFICATION";
	case E_DRM_OPERATION_GET_DRM_INFO:
	    return "E_DRM_OPERATION_GET_DRM_INFO";
	case E_DRM_OPERATION_SET_SUBLICENSE:
	    return "E_DRM_OPERATION_SET_SUBLICENSE";
	case E_DRM_OPERATION_LAST:
	    return "E_DRM_OPERATION_LAST";
    }
    MS_ASSERT_ZERO("Invalid DRM_OPERATION_TYPE to print");
    return "Illegal DRM_OPERATION_TYPE";
}

const char* DRM_CLIENT::DrmSessionModeToString(_in_ DRM_SESSION_MODE drm_session_mode)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmSessionModeToString");

    switch(drm_session_mode)
    {
 	case E_DRM_SESSION_MODE_INVALID:
	    return "E_DRM_SESSION_MODE_INVALID";
	case E_DRM_SESSION_MODE_INTERNAL:
	    return "E_DRM_SESSION_MODE_INTERNAL";
	case E_DRM_SESSION_MODE_ENCRYPTION:
	    return "E_DRM_SESSION_MODE_ENCRYPTION";
	case E_DRM_SESSION_MODE_DECRYPTION:
	    return "E_DRM_SESSION_MODE_DECRYPTION";
	case E_DRM_SESSION_MODE_DECRYPT_PASSTHROUGH:
	    return "E_DRM_SESSION_MODE_DECRYPT_PASSTHROUGH";
	case E_DRM_SESSION_MODE_ENCRYPT_PASSTHROUGH:
	    return "E_DRM_SESSION_MODE_ENCRYPT_PASSTHROUGH";
    case E_DRM_SESSION_MODE_LAST:
        return "E_DRM_SESSION_MODE_INVALID";
    }
    MS_ASSERT_ZERO("Invalid DRM_SESSION_MODE to print");
    return "Illegal DRM_SESSION_MODE";

}


/* TIMER::TIMER_CALLBACK prototype*/
void DRM_CLIENT::TimerAlarmCB(TIMER_EVENT event, void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TimerAlarmCB");
    XDEBUG_TRACE2_0("In");

    DRM_CLIENT *p_this = (DRM_CLIENT *)p_timer_owner;
    p_this->HandleTimerAlarm(event);
}


void DRM_CLIENT::HandleTimerAlarm(TIMER_EVENT event)
{
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    XDEBUG_DEFINE_FUNC_INFO("HandleTimerAlarm");
    if (E_TIMER_EVENT_TICKED == event)
    {
	XULONG time_elapsed =
	    MS_PORT_GetTimeInMilli() - m_timer_start_time;

	XDEBUG_ERR1_2("-MS_WATCHDOG- Timer ticked for DRM_CLIENT::%s, time_elapsed=%d",
		      DrmOperationToString(m_timer_operation_type),
		      time_elapsed);

	if (XTRUE == m_timer.IsSet())
	{
	    MS_ASSERT_ZERO("Trying to set timer which is already set!");
	}
	else
	{
	    m_timer.Set(E_DRM_DEFAULT_TIMEOUT);
	}
    }
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
}


void DRM_CLIENT::SetTimerForOperation(DRM_OPERATION_TYPE op_type)
{
    XDEBUG_DEFINE_FUNC_INFO("SetTimerForOperation");

    m_timer_operation_type = op_type;
    m_timer_start_time = MS_PORT_GetTimeInMilli();

    /* set the timer */
    if (XTRUE == m_timer.IsSet())
    {
	MS_ASSERT_ZERO("Trying to set timer which is already set!");
    }
    else
    {
	m_timer.Set(E_DRM_DEFAULT_TIMEOUT);
    }

}


/*===========================================================================*/
void DRM_CLIENT::NotifyOperationDone(_in_ MS_DRM_STATUS 	ms_drm_status,
				     _in_ OPERATION_INFO 	op_info)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyOperationDone");

    /* call the client cb */
    XDEBUG_TRACE3_1("Notify operation done, with user_data = %x", m_p_user_data);

    /* we do not monitor CANCEL_PROCESS_CHUNK with drm watchdog */
    if (op_info.type != E_DRM_OPERATION_CANCEL_PROCESS_CHUNK)
    {
    	if (XTRUE == m_timer.IsSet())
	    {
	        /* cancel the timer */
	        m_timer.Cancel();
   	    }
	    else
	    {
	        XDEBUG_WARN2_0("Cancelling timer which isn't set!");
	    }
    }
    if (m_user_notify_func != NULL)
    {
	m_user_notify_func(m_p_user_data, ms_drm_status, op_info,m_streamId);
    }
    else
    {
        MS_ASSERT_ZERO("NO CALLBACK FUNCTION WAS SET!!!!");
    }

    return;
}


void DRM_CLIENT::Configure(
    void 			*user_data,
    MS_DRM_ClientNotify 	 p_client_notify,
    DRM_IDENTIFIER 		 drm_id,
    const char *              	 src_dev_name,
    uint32_t            	 src_base_offset,
    const char *        	 dest_dev_name,
    uint32_t            	 dest_base_offset,
    XCONNECTION                  xcon,
    DRM_SESSION_MODE             drm_session_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("Configure");
    XDEBUG_TRACE1_2("xcon=0x%x save user_data = %x", xcon ,user_data);
    /* save params as members */
    m_user_notify_func = p_client_notify;
    m_p_user_data = user_data;
    m_xcon = xcon;

    SetTimerForOperation(E_DRM_OPERATION_CONFIGURE);

    /* Call the child virtual method */
    DoConfigure(drm_id,
		src_dev_name,
		src_base_offset,
		dest_dev_name,
		dest_base_offset,
		drm_session_mode);
}

void DRM_CLIENT::Configure(
    void            *p_user_data,
    MS_DRM_ClientNotify      p_user_notify_func,
    XCONNECTION              xcon,
    DRM_HARDENING_SERVICE hardening_service,
    DeviceInstance src_device_instance,
    DeviceInstance dest_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("Configure");
    XDEBUG_TRACE1_2("xcon=0x%x save user_data = %x", xcon, p_user_data);
    /* save params as members */
    m_user_notify_func = p_user_notify_func;
    m_p_user_data = p_user_data;
    m_xcon = xcon;

    SetTimerForOperation(E_DRM_OPERATION_CONFIGURE);

    /* Call the child virtual method */
    DoConfigure(hardening_service, src_device_instance, dest_device_instance);
}


void DRM_CLIENT::Unconfigure()
{
    XDEBUG_DEFINE_FUNC_INFO("Unconfigure");
    XDEBUG_TRACE1_0("In");

    SetTimerForOperation(E_DRM_OPERATION_UNCONFIGURE);

    /* Call the child virtual method */
    DoUnconfigure();
}


void DRM_CLIENT::SetBuffers(_in_ char * srcAddress,
			    _in_ uint32_t srcSize,
			    _in_ DeviceInstance src_device_instance,
			    _in_ char * destAddress,
			    _in_ uint32_t destSize,
			    _in_ DeviceInstance dest_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("SetBuffers");
    XDEBUG_TRACE1_0("In");

    SetTimerForOperation(E_DRM_OPERATION_SET_BUFFERS);

    /* Call the child virtual method */
    DoSetBuffers(srcAddress,
		 srcSize,
		 src_device_instance,
		 destAddress,
		 destSize,
		 dest_device_instance);
}



void DRM_CLIENT::ProcessChunk(_in_ char *p_src,
			      _in_ char *p_middle,
			      _in_ char *p_dest,
			      _in_ unsigned int num_bytes,
			      _in_ FLUSH_INFO   *p_flush_info,
			      _in_ uint8_t *iv,
			      _in_ int 	   streamId)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessChunk");
    XDEBUG_TRACE2_0("In");

    SetTimerForOperation(E_DRM_OPERATION_PROCESS_CHUNK);
    m_streamId = streamId;

    /* Call the child virtual method */
    DoProcessChunk(p_src, p_middle, p_dest, num_bytes, p_flush_info, iv);
}

void DRM_CLIENT::ProcessChunk(
    _in_ unsigned char *p_buffer_source,
    _in_ char *p_intermediate,
    _in_ unsigned char *p_dest,
    _in_ unsigned int data_length,
    _in_ char          **p_drm_string_array,
    _in_ int           *p_length_arry,
    _in_ int           drm_string_count,
    _in_ char*          p_key_uri,
    _in_ int  key_uri_len, 
    _in_ int    streamId,
    _in_ FLUSH_INFO   *p_flush_info,
    _in_ uint32_t part_of_chunk_bitmask,
    _in_ char *iv,
    _in_ int           iv_len) 
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessChunk");
    XDEBUG_TRACE2_0("In");

    SetTimerForOperation(E_DRM_OPERATION_PROCESS_CHUNK);
    m_streamId = streamId;

    /* Call the child virtual method */
    DoProcessChunk(p_buffer_source, p_intermediate, p_dest, data_length, p_drm_string_array, p_length_arry, drm_string_count, p_key_uri, key_uri_len, streamId, p_flush_info, part_of_chunk_bitmask, iv, iv_len);
}

void DRM_CLIENT::CancelProcessChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("CancelProcessChunk");
    XDEBUG_TRACE1_0("In");    
    
    /* Call the child virtual method */
    DoCancelProcessChunk();
}
void DRM_CLIENT::SetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
				    _in_ DRM_CHUNK_POLARITY polarity,
				    _in_ int 		   streamId)
{
    XDEBUG_DEFINE_FUNC_INFO("SetChunkProperties");
    XDEBUG_TRACE1_0("In");

    SetTimerForOperation(E_DRM_OPERATION_SET_CHUNK_PROPERTIES);
    m_streamId = streamId;
    /* Call the child virtual method */
    DoSetChunkProperties(part_of_chunk_bitmask, polarity);
}


void DRM_CLIENT::SetLicenseInfoInfoByType(_in_ char **p_drm_string_array,
				_in_ int  *p_length_arry,
				_in_ int   drm_string_count,
				_in_ int 		   streamId)
{
    XDEBUG_DEFINE_FUNC_INFO("SetLicenseInfoInfoByType");
    XDEBUG_TRACE1_0("In");

    SetTimerForOperation(E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE);
    m_streamId = streamId;

    /* Call the child virtual method */
    DoSetLicenseInfoInfoByType(p_drm_string_array, p_length_arry,drm_string_count);
}



void DRM_CLIENT::GetDrmInfoByType(_in_ uint32_t drm_info_bitmask,
				  _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDrmInfoByType");
    XDEBUG_TRACE1_0("In");

    SetTimerForOperation(E_DRM_OPERATION_GET_DRM_INFO);

    /* Call the child virtual method */
    DoGetDrmInfoByType(drm_info_bitmask, p_drm_info_buffers);
}


void DRM_CLIENT::SetSublicenseIndex(_in_ uint8_t *sub_license_buffer,
				    _in_ unsigned int sub_license_size)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSublicenseIndex");
    XDEBUG_TRACE1_0("In");

    SetTimerForOperation(E_DRM_OPERATION_SET_SUBLICENSE);

    /* Call the child virtual method */
    DoSetSublicenseIndex(sub_license_buffer, sub_license_size);
}




