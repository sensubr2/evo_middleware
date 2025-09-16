/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   sshall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup flm_net_layer flm_net_layer
 * @{
 */
/**
 * 
 * @file   flm_net_layer.c
 * @author Amiel Fisher
 * @date   Mon May 31 10:56:21 2010
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/flm_net_layer.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <stdlib.h>       /* for atoi */
#include <string.h>       /* strlen */
#include <limits.h>  /* for UINT_MAX */

/* project include files */		
extern "C"{				    
#include "x37_common.h"
#include "ms_xdebug.h"
#include "ms_port.h"
#include "ms_utils.hpp"
}

#include "item.hpp"
#include "event_mgr.hpp"
#include "flm_net_layer.hpp"
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define MAX_GET_RESPONSE_LINE_LENGTH 300

/** @} end addtogroup flm_net_layer
 */

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FLM_NET_LAYER_FILE_ID, "FLM_NET_LAYER");


/*****************************************************************************\
\ variables
\*****************************************************************************/

/* static variables */
FLM_CallbackVft FLM_NET_LAYER::FLMVft;


/*****************************************************************************\
\ Functions bodies								    
\*****************************************************************************/

/*===========================================================================*/

/*===========================================================================*/
/** 
 * @brief Init function for initializing class variables.
 * @pre 
 * 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS FLM_NET_LAYER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("");

    FLMVft.nfyOpen 	  	  = FLM_NET_LAYER::FlmNotifyOpen;
    FLMVft.nfyClose 	  = FLM_NET_LAYER::FlmNotifyClose;
    FLMVft.nfySetOpt 	  = FLM_NET_LAYER::FlmNotifySetOpt;
    FLMVft.nfyReadData    = FLM_NET_LAYER::FlmNotifyReadData;
    FLMVft.nfyError 	  = FLM_NET_LAYER::FlmNotifyError;
    FLMVft.nfyWriteHeader = 0;
    FLMVft.nfyWriteData   = 0;
    FLMVft.nfyReadHeader  = FLM_NET_LAYER::FlmNotifyReadHeader;
    FLMVft.nfyGetInfo 	  = FLM_NET_LAYER::FlmNotifyGetInfo;

    FLMVft.nfyAbort 	   = FLM_NET_LAYER::FlmNotifyAbort; 
    FLMVft.nfySuspend 	   = FLM_NET_LAYER::FlmNotifySuspend; 
	
    return ms_status;
}

/*===========================================================================*/
void FLM_NET_LAYER::Term(void)
{
}


/** 
 * @brief flm network reader constructor
 * 
 * @pre 
 * 
 * @param url - the url of the file to request in the GET request.
 *              the template of the URL up to WP 1301 must be:
 *              flm://<GateWay_host>:<GateWat_port>/catalog_id-CMConnectionId
 * @param cm_connection_id - the CM connection ID of this UPNP connection gotten from the high level
 *                           this object will send this data to the server side in a header as part of the GET request
 * @param p_clbk_func - the clbk function to be used for each async call of this object
 * @param p_user_data - GIGO to be return to the client(user) in the clbk

 * @temporal immediate
 * @sa 
 */
FLM_NET_LAYER::FLM_NET_LAYER(_in_ int 		 cm_connection_id,
			     _in_ const char    *url,
			     _in_ XI64          *p_offset,
			     _in_ int            read_timeout,
			     _in_ XLONG          speed,
			     _in_ NET_NFY_FUNC   p_clbk_func,
			     _in_ void          *p_user_data,
			     _in_ TRACE_ASSOCIATION *p_parent) : NET_LAYER (-1,p_clbk_func,p_user_data, p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("flm_net_layer_constructor");
    XDEBUG_TRACE1_8("cm_connection_id=%d , url=%s, offset (%d, %u), read_timeout=%d, speed=%d, p_clbk_func=%x, p_user_data=%x",
		    cm_connection_id,
		    url,
		    MSUTILS::XI64Hi(p_offset), MSUTILS::XI64Low(p_offset),
		    read_timeout,
		    speed,
		    p_clbk_func,
		    p_user_data);

    /* @note: up to now the client (a filter) gets the url from item variable so the pointer is not on the stack. 
       If it will change we'll have to copy this string localy */
    m_url 	       = url;
    m_offset 	       = *p_offset;
    m_cm_connection_id = cm_connection_id;
    m_send_recv_timeout     = read_timeout;
    m_speed            = speed;
    m_already_read_header = XFALSE;
    m_position_in_msec    = FLM_NET_LAYER_INVALID_POSITION;
    CreateSemaphores();
    PrepareFlmObj();
    m_is_set_opt_sem_taken = XFALSE;
}


FLM_NET_LAYER::FLM_NET_LAYER(_in_ const char   *url,
			     _in_ XLONG         position_in_msec,
			     _in_ int           read_timeout,
			     _in_ XLONG         speed,
			     _in_ NET_NFY_FUNC  p_clbk_func,
			     _in_ void         *p_user_data,
			     _in_ TRACE_ASSOCIATION *p_parent) : NET_LAYER (-1,p_clbk_func,p_user_data,p_parent)
{
/* @note: up to now the client (a filter) gets the url from item variable so the pointer is not on the stack.
   If it will change we'll have to copy this string localy */
    XDEBUG_DEFINE_FUNC_INFO("flm_net_layer_constructor");
    XDEBUG_TRACE1_1("Received position %ld",position_in_msec);
    m_url                 = url;
    m_position_in_msec    = position_in_msec;
    m_send_recv_timeout        = read_timeout;
    m_speed               = speed;
    m_already_read_header = XFALSE;
    m_offset = FLM_NET_LAYER_INVALID_OFFSET;
    m_in_active_read = XFALSE;
    CreateSemaphores();
    PrepareFlmObj();   
    m_is_set_opt_sem_taken = XFALSE;    
}


FLM_NET_LAYER::FLM_NET_LAYER(_in_ const char        	*url,
			     _in_ NET_NFY_FUNC   	 p_clbk_func,
			     _in_ void              	*p_user_data,
			     _in_ TRACE_ASSOCIATION     *p_parent) : NET_LAYER (-1, p_clbk_func,p_user_data,p_parent)
{
    
    XDEBUG_DEFINE_FUNC_INFO("flm_net_layer_constructor");
    m_position_in_msec = FLM_NET_LAYER_INVALID_POSITION;
    XDEBUG_TRACE1_3("url=%s, p_clbk_func=%x, p_user_data=%x",
		    url,
		    p_clbk_func,
		    p_user_data);
    
    m_url = url;
    /* if this constructor was called then speed is not relevant, so lets mark it */
    m_speed = FLM_NET_LAYER_INVALID_SPEED;
    m_in_active_read = XFALSE;
    CreateSemaphores();
    PrepareFlmObj();
    m_is_set_opt_sem_taken = XFALSE;
}

void FLM_NET_LAYER::CreateSemaphores()
{
    /* Create semaphore for synchronousizing MS calls */
    MS_PORT_CreateSemaphore(&m_blocker_sem, 0); /* created locked */
    /* Create semaphore for synchronousizing MS calls */
    MS_PORT_CreateSemaphore(&m_abort_blocker_sem, 0); /* created locked */
    MS_PORT_CreateSemaphore(&m_setopt_blocker_sem,0);
}

void FLM_NET_LAYER::PrepareFlmObj()
{
    /* flm related members */
    m_flmObj.vft 	 = FLM_NET_LAYER::FLMVft;
    m_flmObj.handle 	 = FLM_UNVALID_HANDLE;
    m_flmObj.privateData = this;

    m_flmOptList.optValues = m_flmOptValue;
    m_flmOptList.count 	   = 0;
       
    m_flmInfoList.infoValues = m_flmInfoValue;
    m_flmInfoList.count = 0;
    
}

/*===========================================================================*/
/** 
 * @brief destructor
 * 
 * @pre 
 * 
 * @temporal immediate
 * @sa  */
FLM_NET_LAYER::~FLM_NET_LAYER()
{
    /* Destroy semaphore for synchronousizing MS calls */
    MS_PORT_DestroySemaphore(m_blocker_sem); /* destroying locked */
    /* Destroy semaphore for synchronousizing MS calls */
    MS_PORT_DestroySemaphore(m_abort_blocker_sem); /* destroying locked */
    MS_PORT_DestroySemaphore(m_setopt_blocker_sem);
}    

/*===========================================================================*/
/** 
 * @brief performing the open action on a slave thared
 * 
 * @pre 
 * 
 * @param url - the url of the file to request in the GET request.
 *              the template of the URL up to WP 1301 must be:
 *              flm://<GateWay_host>:<GateWat_port>/catalog_id-CMConnectionId
 * 
 * @temporal synchronous (blocked on this call) 
 * @sa  */
MS_STATUS FLM_NET_LAYER::DoOpen()
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpen");

    XBOOL 	xbool 	   = XTRUE;            
    FLM_STATUS 	flm_status = E_FLM_OK;
    XLONG seconds;
    XLONG msec;

    XDEBUG_TRACE1_0("IN");
    
    flm_status = FlmOpenSync();
    XERR_AB(flm_status == E_FLM_OK);
    
    /********  building the set opt structure before calling set FLM_SetOpt *********/
    m_flmOptList.count = 0;

    if(m_url != NULL)
    {
	/* set src url */
	m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_URL;
	m_flmOptList.optValues[m_flmOptList.count].value = (void*)m_url;
	m_flmOptList.count ++;
    }
    /*set the timeout if it is not -1that means timeout was not given by client */
    if (m_send_recv_timeout != -1)
    {
	m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_TIMEOUT;
	m_flmOptList.optValues[m_flmOptList.count].value = (void*)m_send_recv_timeout;
	m_flmOptList.count ++;
	XDEBUG_TRACE1_1("server timeout for set opt is %d",m_send_recv_timeout);
    }
    /* add range only if it's not set to invalid value */
    if (! XI64Equal(&m_offset, &FLM_NET_LAYER_INVALID_OFFSET))
    {
	sprintf(m_flmRangeRequest, "%lu-", MSUTILS::XI64Low(&m_offset));
	
	XDEBUG_TRACE1_1("flmRangeRequest=%s", m_flmRangeRequest);
	m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_RANGE;
	m_flmOptList.optValues[m_flmOptList.count].value = m_flmRangeRequest;
	m_flmOptList.count++;
    }
    /*add speed to http request  */
    if (m_speed != FLM_NET_LAYER_INVALID_SPEED)
    {
	sprintf(m_flm_speed_request, "Playspeed.dlna.org: speed=%ld",m_speed/1000);
	m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_ADDLN_HTTP_HDR;
	m_flmOptList.optValues[m_flmOptList.count].value = m_flm_speed_request;
	m_flmOptList.count ++;
	XDEBUG_TRACE1_1("set opt E_FLM_OPT_ADDLN_HTTP_HDR. value is %s",m_flm_speed_request);
    }
    if(m_position_in_msec != FLM_NET_LAYER_INVALID_POSITION)
    {
	/*calculate hours/minutes/seconds */
	msec    = (m_position_in_msec%1000);
	seconds = (m_position_in_msec/1000);
	
	/*create positoin string */
	sprintf(m_flm_position_request,"TimeSeekRange.dlna.org: npt=%lu.%03lu-",seconds,msec);
	m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_ADDLN_HTTP_HDR;
	m_flmOptList.optValues[m_flmOptList.count].value = m_flm_position_request;
	m_flmOptList.count ++;
	XDEBUG_TRACE1_1("set opt E_FLM_OPT_ADDLN_HTTP_HDR. value is %s",m_flm_position_request);
    }
    
    /* set "chunk reqd during error" so we don't lose last chunk when server closes
       socket. As this is normal behaviour for EOF when content_length is unknown */
    m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_CHUNK_REQD_DURING_ERROR;
    m_flmOptList.optValues[m_flmOptList.count].value = (void*)&xbool;
    m_flmOptList.count ++;
    /********************************************************************************/
    
    flm_status = FlmSetOptSync(&m_flmOptList);    
    XERR_AB(flm_status == E_FLM_OK);
    
XDEBUG_EXIT_POINT:    
    return FlmStatusToMsStatus(m_flm_status);
}


MS_STATUS FLM_NET_LAYER::DoSendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
						 _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
						 _out_ unsigned int 			*p_actual_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSendHeadersAndChunks");
    MS_ASSERT_ZERO("NOT IMPLEMENTED");
    return MS_STATUS_ERROR;
}


MS_STATUS FLM_NET_LAYER::DoCancel()
{
    XDEBUG_DEFINE_FUNC_INFO("DoCancel");
    if(m_is_valid == XTRUE)
    {
        XDEBUG_TRACE1_0("request abort but flag is true.. ? .....");		
    }
    else if (m_in_active_setOpt == XTRUE)
    {
	XDEBUG_TRACE1_0("request abort but setopt flag is true.. ? .....");	
	m_is_set_opt_sem_taken = XTRUE;
	SynchronousBlockerForSetOpt();
    }
    else 
    {		
	/* algorithm is as follows : 
	   abort will be called so we probably have pending read. (since we're using different threads , this might not be true for all cases. 
	   read is blocked on a semaphore. if m_is_valid is true , then the read will simply release a semaphore taked by this mehtod. 
	   from this */
	FLM_Abort(m_flmObj.handle);
	SynchronousBlockerForAbort();
	XDEBUG_TRACE1_0("Abort ended, now can free read request to return.....");
	if(m_in_active_read == XTRUE)
	{
	    SynchronousUnBlocker();
	}
	
    }
    return MS_STATUS_OK;
	
}
void FLM_NET_LAYER::FlmNotifyAbort(FLM_CallbackObject* cb, FLM_STATUS stat)
/*
  \Description: Called by the FLM on abort completion
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyAbort");
    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;

    XDEBUG_TRACE1_0("Abort callback was received...");
    p_flm_net_layer->SynchronousUnBlockerForAbort();
}

void FLM_NET_LAYER::FlmNotifySuspend(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat) 
/*
  \Description: Called by the FLM on suspend completion. If this callback is called then read notify will not be called.
  \Parameters:
  \- cb: Pointer to the callback object
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifySuspend");

    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;

    XDEBUG_TRACE1_3("Suspend nfy received, flm stat = %d, data read = %u bytes, MS attempted to read = %u."
		    "Going to unblock read operation.", 
		    stat, size, p_flm_net_layer->m_bytes_attempted_to_read);

    XDEBUG_ASSERT(size <= UINT_MAX);

    /* keep record of status and bytes read */
    p_flm_net_layer->m_flm_status = stat;
    p_flm_net_layer->m_flm_bytes_read = (unsigned int)size;

    /* remember that we have implicitely read the header */
    p_flm_net_layer->m_already_read_header = XTRUE;
	
    /* release the net layer thread */
    p_flm_net_layer->SynchronousUnBlocker();
}

/*---------------------------------------------------------------------------*/
FLM_STATUS FLM_NET_LAYER::FlmOpenSync(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FlmOpenSync");
    FLM_STATUS 	flm_status = E_FLM_OK;
    
    XDEBUG_TRACE3_0("IN");

    /* remember that we have not read the header */
    m_already_read_header = XFALSE;

    /* everytime opening a new FLM session, the session handle must be set to invalid */
    m_flmObj.handle = FLM_UNVALID_HANDLE;
    
    flm_status = FLM_Open(&m_flmObj);
    XERR_AB(flm_status == E_FLM_OK);
    
    /* block until asynchronus function has returned */
    SynchronousBlocker();
 
XDEBUG_EXIT_POINT:
    if (flm_status != E_FLM_OK)
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }
    return m_flm_status;
}

/*---------------------------------------------------------------------------*/
FLM_STATUS FLM_NET_LAYER::FlmCloseSync(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FlmCloseSync");
    FLM_STATUS 	flm_status = E_FLM_OK;
    
    XDEBUG_TRACE3_0("IN");
    
    flm_status = FLM_Close(m_flmObj.handle);
    XERR_AB(flm_status == E_FLM_OK);
    
    /* block until asynchronus function has returned */
    SynchronousBlocker();
    
XDEBUG_EXIT_POINT:
    if (flm_status != E_FLM_OK)
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }
    return m_flm_status;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief Called by the FLM on open completion.
 * @pre 
 * 
 * @param cb 
 * @param stat 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
/* static */ 
void FLM_NET_LAYER::FlmNotifyOpen(FLM_CallbackObject* cb, FLM_STATUS stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyOpen");
    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;

    XDEBUG_TRACE3_1("status %d", stat);

    /* keep returned status in object, beforing releasing blocker */
    p_flm_net_layer->m_flm_status = stat;
    
    /* release the net_layer thread */
    p_flm_net_layer->SynchronousUnBlocker();

}

/*---------------------------------------------------------------------------*/
FLM_STATUS FLM_NET_LAYER::FlmSetOptSync(FLM_OPTION_VALUE_LIST *p_flm_opt_list)
{
    XDEBUG_DEFINE_FUNC_INFO("FlmSetOptSync");    

    FLM_STATUS 	flm_status = E_FLM_OK;
    
    flm_status = FLM_SetOpt(m_flmObj.handle, p_flm_opt_list);
    XERR_AB(flm_status == E_FLM_OK);
    
    /* block until asynchronus function has returned */
    SynchronousBlocker();
    
XDEBUG_EXIT_POINT:
    if (flm_status != E_FLM_OK)
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }
    
    return m_flm_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS FLM_NET_LAYER::FlmReadHeadersSync()
{
    XDEBUG_DEFINE_FUNC_INFO("FlmReadHeadersSync");    

    FLM_STATUS 	flm_status = E_FLM_OK;

    flm_status = FLM_ReadHeader(m_flmObj.handle, 
				m_flm_http_respnse,
				FLM_NET_MAX_HEADER_SIZE);
    
    XERR_GO(flm_status == E_FLM_OK);

    /* block until asynchronus function has returned */
    SynchronousBlocker();
    
XDEBUG_EXIT_POINT:
    if (flm_status != E_FLM_OK)
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }
    
    return FlmStatusToMsStatus(m_flm_status);
}

/*---------------------------------------------------------------------------*/
FLM_STATUS FLM_NET_LAYER::FlmGetInfoSync(FLM_INFO_VALUE_LIST   *p_flm_info_val_list)
{
    XDEBUG_DEFINE_FUNC_INFO("FlmGetInfoSync");    

    FLM_STATUS 	flm_status = E_FLM_OK;

    flm_status = FLM_GetInfo(m_flmObj.handle,  p_flm_info_val_list);    
    XERR_AB(flm_status == E_FLM_OK);
    
    /* block until asynchronus function has returned */
    SynchronousBlocker();
    
XDEBUG_EXIT_POINT:
    if (flm_status != E_FLM_OK)
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }
    
    return m_flm_status;
}


/*---------------------------------------------------------------------------*/
/** 
 * @brief performing the actuaql flm read operation action on a slave thared.
 * 
 * @pre 
 * 
 * @param p_net_read_chunk_array - pointer a list of chaunks data structs (pointer and length) to read from network
 * @param chunk_array_size - the size of the list above
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS FLM_NET_LAYER::DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
				_out_ unsigned int 	*p_actual_bytes,
				_out_ XBOOL         *p_is_eof)

// MS_STATUS FLM_NET_LAYER::ConcreteHandleRead(_in_  NETWORK_CHUNK *p_net_read_chunk_array,
// 					    _in_  unsigned int   chunk_array_size,
// 					    _out_ unsigned int 	*p_actual_bytes,
// 					    _out_ XBOOL         *p_is_eof)
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    FLM_STATUS 		 flm_status = E_FLM_OK;
    NETWORK_CHUNK       *p_current_chunk; 
    
    *p_actual_bytes = 0;

    p_net_chunks->Begin();
    
    m_flm_status = E_FLM_OK;
    
    m_in_active_read = XTRUE;    

    for(p_current_chunk = p_net_chunks->GetNext(); 
	((p_current_chunk != (NETWORK_CHUNK*)XNULL) && (m_is_valid == XTRUE) && (m_flm_status != E_FLM_EOF)); 
	p_current_chunk = p_net_chunks->GetNext())
// 	for(i=0; ((i<chunk_array_size) && (m_is_valid == XTRUE)); i++)
    {
	m_flm_bytes_read = 0;	
	
	m_bytes_attempted_to_read = p_current_chunk->m_buff_length;	
	XDEBUG_TRACE1_1("attempting to read %u bytes", m_bytes_attempted_to_read);  		   


	flm_status = FLM_ReadData(m_flmObj.handle,
				  (p_current_chunk->m_p_buff),
				  p_current_chunk->m_buff_length);	

	XERR_AB(flm_status == E_FLM_OK);	

	/* block until asynchronus function has returned */
	SynchronousBlocker();
	
	/* return actual bytes read */
	*p_actual_bytes += m_flm_bytes_read;	

	/* check for FLM read notify status here - dont read anymore if status is not OK */
	if (E_FLM_OK != m_flm_status) 
	{ 
	    if (E_FLM_EOF != m_flm_status) 
	    {
		XDEBUG_TRACE1_1("FLM nfy read data stat is not OK!! = %d, not reading any more.", m_flm_status);  		   
	    }
	    break;
	}	
    }
    if(m_is_valid == XFALSE)
    {
	XDEBUG_TRACE1_0("This read request was aborted, need to make sure abort callback has returned...");  		   
	/* block until asynchronus function has returned */
	SynchronousBlocker();
    }
    
    m_in_active_read = XFALSE;
XDEBUG_EXIT_POINT:
    /* if  m_flm_status already has an error then keep it, dont assign error from flm_status */
    if ((E_FLM_OK == m_flm_status) && (E_FLM_OK != flm_status))
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }

    /* raise the eof flag if status is FLM_EOF. This must be checked now,
       before calling FlmStatusToMsStatus(), as that function ocnverts E_FLM_EOF
       to MS_STATUS_OK and the EOF condition will be lost */
    *p_is_eof = XBOOLIFY(m_flm_status == E_FLM_EOF);

    if(*p_is_eof == XTRUE)
    {
	XDEBUG_TRACE1_0("FLM returned EOF");
    }
    
    return FlmStatusToMsStatus(m_flm_status);
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief Called by the FLM on read completion.
 * @pre 
 * 
 * @param cb 
 * @param stat 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
/* static */ void FLM_NET_LAYER::FlmNotifyReadData(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyReadData");
    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;

    XDEBUG_TRACE3_2("size %u, status %d", size, stat);

    XDEBUG_ASSERT(size <= UINT_MAX);

    /* keep record of status and bytes read */
    p_flm_net_layer->m_flm_status = stat;
    p_flm_net_layer->m_flm_bytes_read = (unsigned int)size;

    /* remember that we have implicitely read the header */
    p_flm_net_layer->m_already_read_header = XTRUE;

    /* release the net_layer thread */
    p_flm_net_layer->SynchronousUnBlocker();
}


/*---------------------------------------------------------------------------*/
void FLM_NET_LAYER::FlmNotifyReadHeader(FLM_CallbackObject* cb, FLM_size_t size, FLM_STATUS stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyReadHeader");
    
    FLM_NET_LAYER   *p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;
    
    p_flm_net_layer->m_flm_status = stat;
    
    p_flm_net_layer->m_http_response_actual_size = size;

    /* remember that we have read the header */
    p_flm_net_layer->m_already_read_header = XTRUE;

    /* release the net_layer thread */
    p_flm_net_layer->SynchronousUnBlocker();

    return;

}

/*---------------------------------------------------------------------------*/
void FLM_NET_LAYER::FlmNotifyGetInfo(FLM_CallbackObject* cb, FLM_STATUS stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyGetInfo");
    
    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;

    p_flm_net_layer->m_flm_status = stat;
    
    /* release the net_layer thread */
    p_flm_net_layer->SynchronousUnBlocker();
    return;
}


/*---------------------------------------------------------------------------*/
/** 
 * @brief Called by the FLM on error (when there is no active read)
 * @pre 
 * 
 * @param cb 
 * @param stat 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
/* static */ 
void FLM_NET_LAYER::FlmNotifyError(FLM_CallbackObject* cb, FLM_STATUS stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyError");
    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;

    XDEBUG_TRACE1_1("status %d", stat);
    p_flm_net_layer->HandleAsynNotifyError(p_flm_net_layer->FlmStatusToMsStatus(stat)) ; 
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief performing the close action on a slave thared.
 * 
 * @pre 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS FLM_NET_LAYER::DoClose(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoClose");

    FLM_STATUS 			flm_status      = E_FLM_OK;
    
    XDEBUG_TRACE3_0("IN");
    
    flm_status = FLM_Close(m_flmObj.handle);
    
    XERR_AB(flm_status == E_FLM_OK);
    
    /* block until asynchronus function has returned */
    SynchronousBlocker();

XDEBUG_EXIT_POINT:
    if (flm_status != E_FLM_OK)
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }
    
    return FlmStatusToMsStatus(m_flm_status);
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief Called by the FLM on close completion.
 * @pre 
 * 
 * @param cb 
 * @param stat 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
/* static */ void FLM_NET_LAYER::FlmNotifyClose(FLM_CallbackObject* cb, FLM_STATUS stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifyClose");
    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;
    
    XDEBUG_TRACE3_1("status %d", stat);
    /* keep record of status */
    p_flm_net_layer->m_flm_status = stat;
    /* remember that we have not read the header */
    p_flm_net_layer->m_already_read_header = XFALSE;

    /* release the net_layer thread */
    p_flm_net_layer->SynchronousUnBlocker();
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief Called by the FLM on setopt completion.
 * @pre 
 * 
 * @param cb 
 * @param stat 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
/* static */ void FLM_NET_LAYER::FlmNotifySetOpt(FLM_CallbackObject* cb, FLM_STATUS stat)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FlmNotifySetOpt");
    XDEBUG_TRACE3_1("status %d, notifying that open is done", stat);
    FLM_NET_LAYER 	*p_flm_net_layer = (FLM_NET_LAYER*)cb->privateData;

    /* keep record of status */
    p_flm_net_layer->m_flm_status = stat;

    /* release the net_layer thread */
    p_flm_net_layer->SynchronousUnBlocker();
    p_flm_net_layer->SynchronousUnBlockerForSetOpt();
}

/*---------------------------------------------------------------------------*/
/* uninplemented virtual functions */
int FLM_NET_LAYER::GetQuantumSize()
{
    XDEBUG_DEFINE_FUNC_INFO("GetQuantumSize");
    XDEBUG_ASSERT_ZERO("Not implemented");
    return 1;
}

/*---------------------------------------------------------------------------*/
MS_STATUS FLM_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSend <header>");

    XULONG 		 i 	    = 0;
    NETWORK_HEADER  	*p_header   = NULL;
    FLM_STATUS 		 flm_status = E_FLM_OK;
	
    p_headers->Print();
    
    /* for on the num_headers to send*/
    p_headers->Begin();
    
    for (i=0; i < p_headers->Size(); i++)
    {
	p_header = p_headers->GetNext();

	if(p_header != NULL)
	{
	    /* most of the header types are not relevant for FLM, so if-else is better than switc case here */
	    if ( p_header->m_type == NET_LAYER::E_NETWORK_HEADER_RANGE)
	    {
		XDEBUG_TRACE3_1("setting the range at FLM. range=%s", p_header->u.m_range);
		
		/* sending setopt to FLM with the requested range to be added to the HTTP GET request */
		m_flmOptList.count = 0;
		
		/* set src url */
		m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_RANGE;
		m_flmOptList.optValues[m_flmOptList.count].value = (void*)p_header->u.m_range;
		m_flmOptList.count ++;
		
		flm_status = FlmSetOptSync(&m_flmOptList);    
		XERR_AB(flm_status == E_FLM_OK);
	    }
	}
    }    
    
XDEBUG_EXIT_POINT:    
    return FlmStatusToMsStatus(m_flm_status);

}

/*---------------------------------------------------------------------------*/	
MS_STATUS FLM_NET_LAYER::DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER>  	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");

    XULONG 		actual_file_length;
    int 	status_code;
    NETWORK_HEADER 	header;
    FLM_STATUS 		flm_status = E_FLM_OK;
    MS_STATUS 		ms_status = MS_STATUS_OK;

 
    /* if we haven't already read the header (either explicitely via FLM_ReadHeader,
       or implicitely via FLM_ReadData), read it now. */
    if (m_already_read_header == XFALSE)
    {
         ms_status = FlmReadHeadersSync();
         /* if we got other status than OK and redirection then goto error flow (e.g object_not_found, exit the function and return this status */
		 XERR_GO((ms_status == MS_STATUS_OK) || (ms_status == MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED));
     }
       
    /* for now no need to parse the http_response 
       the ReadHeader call is just a trigger to send the GET request to the server side
       in order to be able to get the actual file size by calling the GetInfo below */
    
    
    /*********** Get the file length ***********/          
    /* this function is generic, more values can be retireved in the future if needed */
    m_flmInfoList.count = 0;
    
    m_flmInfoList.infoValues[m_flmInfoList.count].info = E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD;
    m_flmInfoList.infoValues[m_flmInfoList.count].value = &actual_file_length;
    m_flmInfoList.count++;
    
    m_flmInfoList.infoValues[m_flmInfoList.count].info = E_FLM_INFO_RESPONSE_CODE;
    m_flmInfoList.infoValues[m_flmInfoList.count].value = &status_code;
    m_flmInfoList.count++;
	
    if (m_extended_error_code == XSTATUS_IP_ERR_OBJECT_REDIRECTED)
    {
	m_flmInfoList.infoValues[m_flmInfoList.count].info = E_FLM_INFO_REDIRECTED_URL;
	m_flmInfoList.infoValues[m_flmInfoList.count].value = m_redirected_url;
	m_flmInfoList.count++;
    }
    flm_status = FlmGetInfoSync(&m_flmInfoList);
    ms_status = FlmStatusToMsStatus(m_flm_status);
    XERR_GO(flm_status == E_FLM_OK);

    /* bulding the headers list */
    p_headers->Clear();
    
    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH;
    header.u.m_content_length = actual_file_length;
    p_headers->Insert(&header);

    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE_CODE;
    header.u.m_response_status_code = status_code;
    p_headers->Insert(&header);
	
    if (m_extended_error_code == XSTATUS_IP_ERR_OBJECT_REDIRECTED)
    {
		header.m_type = E_NETWORK_HEADER_REDIRECTED_URL;
		header.u.m_p_url = m_redirected_url;
		/* inform the caller that there's redirection and that redirected URL should be read. 
		   reset the extended error code. */
	    m_extended_error_code = XSTATUS_OK;
		ms_status = MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED;
    }
    p_headers->Insert(&header);

XDEBUG_EXIT_POINT:    
    
    /*in case of http 404 status, this function should return
      MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND*/
    
    XDEBUG_TRACE1_2("reading headers returns FLM status %d and MS status %s ", flm_status, MS_COMMON::StatusToString(ms_status));    

    return ms_status;
}

/*---------------------------------------------------------------------------*/
/* handles the write request - should be implemented by the derived class only*/
MS_STATUS FLM_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
				_out_ unsigned int			*p_actual_bytes)

{
    XDEBUG_DEFINE_FUNC_INFO("DoSend < data > ");
    XDEBUG_ASSERT_ZERO("Not implemented");
    return MS_STATUS_ERROR;
}

/*---------------------------------------------------------------------------*/
MS_STATUS FLM_NET_LAYER::DoSuspend(void)
{

    XDEBUG_DEFINE_FUNC_INFO("DoSuspend");
    MS_STATUS 		ms_status = MS_STATUS_OK;
    FLM_STATUS flm_status = E_FLM_OK;

    /* if not in active read then assert and return OK. 
       else call FLM to suspend. FLM will return the read operation nofitication ASAP.	
    */
    if (m_in_active_read == XFALSE)
    {
	XDEBUG_ASSERT_ZERO("Not in active read but called to suspend?!");
	flm_status = E_FLM_OK;
    }
    else
    {
	flm_status = FLM_Suspend(m_flmObj.handle);
    }

    if (flm_status != E_FLM_OK)
    {
	XDEBUG_ASSERT_ZERO("FLM_Suspend returned error synchronously!");
    }

    m_flm_status = flm_status;
    ms_status = FlmStatusToMsStatus(m_flm_status);
    XDEBUG_TRACE1_1("suspend operation triggered, initial status %s, wait for read nfy..", MS_COMMON::StatusToString(ms_status));
    return ms_status;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief set the FLM options via FLM_SetOpt
 * @pre 
 * 
 * @param p_this 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
MS_STATUS FLM_NET_LAYER::DoSetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
				  _in_ int 		 	 list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetOpt");

    FLM_STATUS 	flm_status = E_FLM_OK;
    int 	i 	   = 0;
    NET_LAYER_STREAMING_TYPE net_streaming_type; 
    
    m_flmOptList.count = 0;	
    
    for(i=0; i<list_num_entries; i++)
    {	
	switch(p_set_opt_list[i].type)
	{
	    case E_NET_SET_OPT_TYPE_INVALID:
	    case E_NET_SET_OPT_TYPE_LAST:
	    case E_NET_SET_OPT_TYPE_CHUNKED_ENCODING:/*make a print for this as well*/
	    case E_NET_SET_OPT_TYPE_SOCKET_PRIORITY:
	    case E_NET_SET_OPT_TYPE_IP_TOS_VALUE:
	    case E_NET_SET_OPT_TYPE_TCP_SEND_BUFFER_SIZE:	
		MS_ASSERT_ZERO("non valid set opt option");
		break;
	    case E_NET_SET_OPT_TYPE_NET_JITTER:
		MS_ASSERT_ZERO("NET_JITTER is not valid in FLM yet. ");
		break;
	    case E_NET_SET_OPT_TYPE_CONNECTION_EST_TIMEOUT:
		MS_ASSERT_ZERO("CONNECTION_EST_TIMEOUT is not valid in FLM yet. ");
		break;
	    case E_NET_SET_OPT_TYPE_MULTICAST_ADDRS:
		MS_ASSERT("MULTICAST_ADDRS is not valid in FLM. ");
		break;		
	    case E_NET_SET_OPT_TYPE_URL:
		/* first we'll close and open FLM, because if want to change the url during the connection 
		   we have to close and open the FLM (FLM is not closing the socket in this case, the socket will
		   be closed only after some defined timeout with no activity is passed */		
		flm_status = FlmCloseSync();	
		XERR_AB(flm_status == E_FLM_OK);
		
		flm_status = FlmOpenSync();
		XERR_AB(flm_status == E_FLM_OK);	
		
		m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_URL;
		m_flmOptList.optValues[m_flmOptList.count].value = (void*)p_set_opt_list[i].value;
		break;
	    case E_NET_SET_OPT_TYPE_RANGE:
		m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_RANGE;
		m_flmOptList.optValues[m_flmOptList.count].value = p_set_opt_list[i].value;
		break;
	    case E_NET_SET_OPT_TYPE_SEND_RECV_TIMEOUT:
		m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_TIMEOUT;
		m_flmOptList.optValues[m_flmOptList.count].value = (void*)p_set_opt_list[i].value;
		break;
	    case E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT:
#ifdef ENABLE_LP64_SUPPORT
        XDEBUG_TRACE1_1("seting  object acq timeout to %d", (uintptr_t)p_set_opt_list[i].value);
#else
		XDEBUG_TRACE1_1("seting  object acq timeout to %d", (int)p_set_opt_list[i].value);
#endif /*ENABLE_LP64_SUPPORT*/
		m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_OPT_OBJ_ACQ_TIMEOUT;
		m_flmOptList.optValues[m_flmOptList.count].value = (void*)p_set_opt_list[i].value;
		break;
	    case E_NET_SET_OPT_TYPE_STREAMING_TYPE:
		net_streaming_type = *(NET_LAYER_STREAMING_TYPE*)p_set_opt_list[i].value;
		m_flm_session_type = NetStreamingType2FlmStreamingType(net_streaming_type);
		
		m_flmOptList.optValues[m_flmOptList.count].opt = E_FLM_SESSION_TYPE;
		m_flmOptList.optValues[m_flmOptList.count].value = (void*)&m_flm_session_type;
		break;
	}	
	m_flmOptList.count ++;		
    }
	
    if(m_is_set_opt_sem_taken == XFALSE) 
    {
	flm_status = FLM_SetOpt(m_flmObj.handle, &m_flmOptList);		
	XERR_AB(flm_status == E_FLM_OK);
		    
    	/* block until asynchronus function has returned */
	SynchronousBlocker();
    }
    else 
    {
	XDEBUG_TRACE1_0("abort is called so no need to call setopt");	
	m_flm_status = E_FLM_READ_ABORTED;

	SynchronousUnBlockerForSetOpt();
    }   
XDEBUG_EXIT_POINT:
    if (flm_status != E_FLM_OK)
    {
	/* since we didn't block and unblock, just keep the local variable status */
	m_flm_status = flm_status;
    }
    
    return FlmStatusToMsStatus(m_flm_status);
    
}

/*---------------------------------------------------------------------------*/
/* synchronizing functions */
/*---------------------------------------------------------------------------*/
void FLM_NET_LAYER::SynchronousBlocker(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SynchronousBlocker");

    XDEBUG_TRACE1_0("blocking...");    
    MS_PORT_AcquireSemaphore(m_blocker_sem);
    XDEBUG_TRACE1_0("continuing after block...");
}
void FLM_NET_LAYER::SynchronousBlockerForAbort(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SynchronousBlockerForAbort");

    XDEBUG_TRACE1_0("Abort blocking ...");
    MS_PORT_AcquireSemaphore(m_abort_blocker_sem);
    XDEBUG_TRACE1_0("continuing after abort block...");
}
void FLM_NET_LAYER::SynchronousBlockerForSetOpt(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SynchronousBlockerForSetOpt");

    XDEBUG_TRACE1_0("SetOpt blocking ...");
    MS_PORT_AcquireSemaphore(m_setopt_blocker_sem);
    XDEBUG_TRACE1_0("continuing after SetOpt block...");
}

/*---------------------------------------------------------------------------*/
void FLM_NET_LAYER::SynchronousUnBlocker(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SynchronousUnBlocker");
	
    XDEBUG_TRACE1_0("unblocking...");
    /* release the semaphore, to unblock the user saving private data */
    MS_PORT_ReleaseSemaphore(m_blocker_sem);
}

void FLM_NET_LAYER::SynchronousUnBlockerForAbort(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SynchronousUnBlockerForAbort");
    XDEBUG_TRACE1_0("abort unblocking ...");
    /* release the semaphore, to unblock the user saving private data */
    MS_PORT_ReleaseSemaphore(m_abort_blocker_sem);
}

void FLM_NET_LAYER::SynchronousUnBlockerForSetOpt(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SynchronousUnBlockerForSetOpt");
    XDEBUG_TRACE1_0("SetOpt unblocking ...");
    /* release the semaphore, to unblock the user saving private data */
    if (m_is_set_opt_sem_taken == XTRUE)
    {
	m_is_set_opt_sem_taken = XFALSE;
	XDEBUG_TRACE1_0("Releasing Set Opt semaphore");
    	MS_PORT_ReleaseSemaphore(m_setopt_blocker_sem);
    }
}

/*===========================================================================*/
/** 
 * @brief Builds a FLM  header 
 * 
 * @pre 
 * 
 * @param header_name : the name of the header to build (null terminated)
 * @param header_value : the value of the header to build (null terminated) 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */

/* MS_STATUS FLM_NET_LAYER::BuildHttpHeader(_in_ char* 	p_header_name, */
/* 					       _in_ char* 	p_header_value, */
/* 					       _in_ char* 	p_output_hearder, */
/* 					       _in_ XULONG 	output_header_length) */
/* { */
/*     XDEBUG_DEFINE_FUNC_INFO("BuildFlmHeader"); */
/*     MS_STATUS ms_status = MS_STATUS_OK; */
    
/*     if (output_header_length < (strlen(p_header_name) + strlen(p_header_value))) */
/*     { */
/* 	MS_ASSERT_ZERO("buffer alloacetd for output header is too small"); */
/* 	ms_status = MS_STATUS_ERROR; */
/*     } */
/*     else */
/*     { */
/* 	sprintf (p_output_hearder, "%s: %s",p_header_name, p_header_value); */
/*     } */
    
/*     return ms_status;     */
/* } */

MS_STATUS  FLM_NET_LAYER::FlmStatusToMsStatus(FLM_STATUS flm_status)
{

    XDEBUG_DEFINE_FUNC_INFO("FlmStatusToMsStatus");
    MS_STATUS 	ms_status = MS_STATUS_ERROR; /* default to error */
    FLM_STATUS 	get_error_flm_status;
    
    switch (flm_status)
    {
	case E_FLM_OK:
	case E_FLM_EOF:
	    ms_status = MS_STATUS_OK;
	    break;
	case E_FLM_READ_ABORTED:
	    ms_status = MS_STATUS_OPERATION_CANCELED;
	    break;
	    
	case E_FLM_RST:
	    ms_status = MS_STATUS_NETWORK_RESET;
	    break;
	    
	case E_FLM_TIMED_OUT:
	    ms_status = MS_STATUS_NETWORK_TIMED_OUT;
	    break;

	case E_FLM_HTTP_ERROR: /* need to check exact error */
	default:
	    m_extended_error_code = XSTATUS_OK;
	    if (m_flmObj.handle != FLM_UNVALID_HANDLE)
	    {
		get_error_flm_status = FLM_GetExtendedErrorCode(m_flmObj.handle,
								&m_extended_error_code);
		MS_ASSERT(get_error_flm_status == E_FLM_OK);
		if (get_error_flm_status == E_FLM_OK)
		{
		    ms_status = MSUTILS::XStatusToMSStatus(m_extended_error_code);
		}
	    }
	    else
	    {
		XDEBUG_ERR1_0("flm error occured but flm handle is not valid! "
			      "Cannot extract the FLM error code!");
	    }
	    break;
    }
    XDEBUG_TRACE1_2("flm_status %d, ms_status %s", flm_status, MS_COMMON::StatusToString(ms_status));
    return ms_status;

}


/*---------------------------------------------------------------------------*/
/** 
 * @brief converting NET_LAYER_STREAMING_TYPE to FLM_SESSION_TYPE
 * @pre 
 * 
 * @param net_layer_streaming_type the input to convert
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
FLM_SESSION_TYPE FLM_NET_LAYER::NetStreamingType2FlmStreamingType(NET_LAYER_STREAMING_TYPE net_layer_streaming_type)
{
    XDEBUG_DEFINE_FUNC_INFO("NetStreamingType2FlmStreamingType");

    MS_ASSERT((net_layer_streaming_type > NET_STREAMING_TYPE_INVALID) &&
	      (net_layer_streaming_type < NET_STREAMING_TYPE_LAST));
    
    switch(net_layer_streaming_type)
    {
	case NET_STREAMING_TYPE_PDL:
	    return FLM_SESSION_TYPE_PDL;
	case NET_STREAMING_TYPE_ABR_RECORD:
	    return FLM_SESSION_TYPE_ABR_RECORD; 
	case NET_STREAMING_TYPE_ABR_PLAY:
	    return FLM_SESSION_TYPE_ABR_PLAY;
	case NET_STREAMING_TYPE_ABR_PLAY_RECORD:
	    return FLM_SESSION_TYPE_ABR_PLAY_RECORD;	 
	case NET_STREAMING_TYPE_TS_STREAMING:
	    return FLM_SESSION_TYPE_TS_STREAMING;
	case NET_STREAMING_TYPE_NON_TS_SREAMING:
	    return FLM_SESSION_TYPE_NON_TS_SREAMING;
	case NET_STREAMING_TYPE_INVALID:
	case NET_STREAMING_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid NET_STREAMING_TYPE");
	    break;
    }	    

    MS_ASSERT_ZERO("shouldn't reach here");

    return FLM_SESSION_TYPE_INVALID;
}

/* void GetHostAndPageFromUrl(char *url, char *p_host, int size_of_host, char *p_page, int size_of_page)
   {
   char *index;
   char *host_index;
   char *page_index;
    
   // get pointer to start of host 
   printf("GetHostAndPageFromUrl\n");
   index = strchr(url, '/');
   if (index == NULL)
   {
   printf("Error - did not find / in flm url\n");
   exit(1);
   }
   host_index = index + 2;
   page_index = strchr(host_index, '/');
   if (page_index == NULL)
   {
   printf("Error - did not find / in flm url after flm:// \n");
   exit(1);
   }
   page_index += 1;
   if (page_index - host_index  > size_of_host)
   {
   printf("Error - host buffer size not big enough \n");
   exit(1);
   }
   // copy from host name until page start without the last / char
   strncpy(p_host, host_index, page_index-host_index-1);
   p_host[page_index-host_index-1] = '\0'; // set null termination 
    
   if (strlen(page_index) > size_of_page)
   {
   printf("Error - page buffer size not big enough \n");
   exit(1);
   }    
   strcpy(p_page, page_index);
   } */

