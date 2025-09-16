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

/** @addtogroup uc_server uc_server
 * @{
 */
/**
 * 
 * @file   uc_server.c
 * @author Yigal Reiss
 * @date   Mon Jan 17 17:00:55 2011
 * 
 * @brief  Implementation of UC Server
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <string.h>
#include <stdlib.h>

/* project include files */						    
#include "uc_server.h"
#include "ms_xdebug.h"
#include "initerm.hpp"
#include "event_mgr.hpp"
#include "avcu_api.h"
#include "ms_utils.hpp"
#include "ms.h" /* for MS_COMPONENT_TYPE */
#include "ms_pes_utils.h"

#ifdef SYSTEM_TYPE_MOR_CDI
#include "avcu_port.h"
#include "flm_net_layer.hpp"
#endif
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_UcServer_FILE_ID, "UC_SERVER");

#define SEEK_STEP (500)
/**
 * @brief Msg type. Used for identifying messages to the server thread.
 */

/**
 * @brief A single instance of a start code emulation found in the frame.
 */
typedef struct _VC1_EMU_START_CODE_INSTANCE
{
    int         position;         /* position in the analyzed buffer of the beginning (first byte) of the emulated start code */
} VC1_EMU_START_CODE_INSTANCE;

/**
 * @brief Maximal number of start codes that we will replace in a single PES packet.
 * The outcome of having more than that will be that the frame will possibly be chopped
 * into smaller pieces than it would otherwise be. This is not harming, if doesn't happen to often.
 */
#define VC1_MAX_START_CODES_PER_PES_PACKET (30)

/**
 * @brief size of the replacement pattern for VC1 emulation prevention mechanism.
 * E.g., the 3 bytes sequence of 0x00 0x00 0x01 will be replaced with the 4 bytes
 * sequence of 0x00 0x00 0x03 0x01
 */
#define VC1_EMU_PEPLACEMENT_PATTERN_SIZE (1)

/**
 * @brief Replacement patterns indexed by the third byte of the replaced pattern.
 * I.e., 0x00 0x00 0x00 is replaced by 0x00 0x00 0x03 0x00 (first entry)
 *       0x00 0x00 0x01 is replaced by 0x00 0x00 0x03 0x01 (second entry)
 * etc.
 */
#define VC1_EMU_PEPLACEMENT_PATTERN &((unsigned char*){0x03})

static const unsigned char vc1_emu_replacement_pattern = (unsigned char)0x03;

/**
 * @brief Accounts for the data unique to VC1 SPMP (decoder initialization data and picture start code).
 */
#define MAX_VC1_ADDITIONAL_DATA_SIZE (16) 


typedef enum _MSG_TYPE
{
    E_MSG_TYPE_INVALID = 0,   
    E_MSG_TYPE_CREATE_CONTEXT,
    E_MSG_TYPE_FREE_CONTEXT,
    E_MSG_TYPE_READ,
    E_MSG_TYPE_SEEK,
    E_MSG_TYPE_SET_STREAMING,
    E_MSG_TYPE_TERM,
    E_MSG_TYPE_LAST
} MSG_TYPE;

/**
 * @brief Data for create context messages
 */
typedef struct _CREATE_CONTEXT_DATA
{
    char *url; 
    char *dlna_content_format;
    UCSRV_ERROR_HANDLING_USER_DATA *p_err_handle_user_data;
} CREATE_CONTEXT_DATA;

/**
 * @brief Data for free context messages
 */
typedef struct _FREE_CONTEXT_DATA
{
    AVCU_API_CONTEXT_HANDLE context; 
    void                *p_streams_info;
} FREE_CONTEXT_DATA;

/**
 * @brief Data for read request messages
 */
typedef struct _READ_REQUEST_DATA
{
    UCSRV_READ_REQUEST request;
} READ_REQUEST_DATA;

typedef struct _SEEK_REQUEST_DATA
{
    AVCU_API_CONTEXT_HANDLE     context;	/* context on which the request is made */
    AVCU_API_SEEK_DIRECTION     seek_direction;
    XI64 			seek_time64; 
}SEEK_REQUEST_DATA; 

typedef struct _SET_STREAMING_DATA
{
    AVCU_API_CONTEXT_HANDLE     avcu_context;	/* context on which the request is made */
    XBOOL 			is_streaming; 
}SET_STREAMING_DATA; 
/**
 * @brief Msg information passed to server thread
 */
typedef struct _MSG
{
    MSG_TYPE        type;           /* message type */
    void           *p_user_data;   /* user data as received from the external API. To be returned by the callback. */
    UCSRV_NFY_FUNC  cb;             /* User callback */
    union
    {
	CREATE_CONTEXT_DATA create_context_data;
	FREE_CONTEXT_DATA   free_context_data;
	READ_REQUEST_DATA   read_request_data;
	SEEK_REQUEST_DATA   seek_request_data; 
	SET_STREAMING_DATA  set_streaming_data;
    } data;
} MSG;

/**
 * @brief Internal structure for passing the response from the server thread back to the event manager thread
 */
typedef struct _RESPONSE
{
    UCSRV_NFY_FUNC p_func;
    UCSRV_NFY_DATA nfy_data;
} RESPONSE;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* semaphore used to protect the creation of the thread */
static void  *UcServerSem = XNULL;

/* handle to the thread */
static uint32_t MsgQhandle=MS_PORT_ILLEGAL_THREAD_HANDLE;



/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Thread main loop
 */
PRVFUNC void *UcServerThread(void *arg);

/** 
 * @brief Send message to server thread
 */
PRVFUNC void UcSrvSendMsgToThread( MSG  *p_msg);

/** 
 * @brief Callback for returning to event manager context
 */
PRVFUNC void UcSrvEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);

/** 
 * @brief Called on the server thread's context to perform the actual read request.
 * 
 * @param[in]  p_msg   The msg being processed
 * @param[out] p_response  The response to the msg. The response is updated with the results of this call.
 * 
 * @return MS_STATUS_OK or MS_STATUS_ERROR
 * 
 */
PRVFUNC SYSTEM_STATUS UcSrvHandleReadRequest(MSG                             *p_msg,
					     UCSRV_READ_RESPONSE_NFY_DATA  *p_response);

/** 
 * @brief Called on the server thread's context to perform seek against AVCU.
 * 
 * @param[in]  p_msg   The msg being processed
 * @param[out] p_response  The response to the request. The response is updated with the results of this call.
 * 
 * @return MS_STATUS_OK or MS_STATUS_ERROR
 * 
 */
PRVFUNC SYSTEM_STATUS UcSrvHandleSeekRequest(MSG                             *p_msg,
					     UCSRV_SEEK_RESPONSE_NFY_DATA  *p_response);



/** 
 * @brief Creates a PES packet from all or part of the provided frame portion.
 * @pre There is enough space in the request's bufer to copy the PES packet into.
 * 
 * @param[in] p_request         The request being processed
 *
 * @param[out][in] p_response   The response to the request. The response may contain some data 
 *                              from previous written packets and should be updated with data from the current
 *                              write operation.
 *
 * @param[in] p_frame           The frame received from AVCU which is to be wrapped (entirely or partialy)
 *                              in the next single PES packet.
 *
 * @param[in] position          Position in bytes to the beginning of the part of the frame 
 *                              that should be wrapped in the next single packet. 
 * 
 * @param[in] max_bytes         Number of bytes allowed for this packet (including headers and everything)
 *
 * @return The number of bytes from the frame that were wrapped by a PES packet and copied to the request's buffer.
 * 
 * @temporal synchronous, immediate 
 */
PRVFUNC int UcSrvWritePesPacket(UCSRV_SINGLE_STREAM_REQUEST    *p_request,
				UCSRV_SINGLE_STREAM_RESPONSE   *p_response,
				AVCU_API_FRAME                 *p_frame,
				int                             position,
				int                             max_bytes);


/** 
 * @brief Copy a VC1 SPMP PES packet into the response buffers. This involves start code emulation prevention and
 *        determinng the length of the current written PES packet.
 *        This function is similar to UcSrvWritePesPacket and it is called from that function to perform most of
 *        its tasks.
 * 
 * @param[in] p_request         See equivalent parameter in UcSrvWritePesPacket.
 *
 * @param[out][in] p_response   See equivalent parameter in UcSrvWritePesPacket.
 *
 * @param p_pes_prefix          A prepared prefix containing the correct format, except for the length which needs 
 *                              to be calculated.
 *
 * @param p_frame               See equivalent parameter in UcSrvWritePesPacket.
 * 
 * @param position              See equivalent parameter in UcSrvWritePesPacket.
 * 
 * @param[in] max_bytes         See equivalent parameter in UcSrvWritePesPacket.
 *
 * @return number of bytes from the raw frame which were placed in the packet that was written 
 * @note this number does NOT include the bytes that were added as result of the start code emulation prevention process.
 * 
 */
PRVFUNC int UcSrvWriteVc1PesPacket(UCSRV_SINGLE_STREAM_REQUEST    *p_request,
				   UCSRV_SINGLE_STREAM_RESPONSE   *p_response,
				   PES_PREFIX                     *p_pes_prefix,
				   AVCU_API_FRAME                 *p_frame,
				   int                             position,
				   int                             max_bytes);



/** 
 * @brief Copies the data in the p_copy_buffer into the main and auxiliary buffers of the request, 
 * and update the response accordingly
 * 
 * @param[in]      p_request     The request being processed
 * @param[in][out] p_response    The response to the request. The response may contain data from previous
 *                               copy operations and should be updated with data from the current operation.
 * @param[in] p_copy_buffer      Buffer to copy
 * @param[in] size               Size of buffer to copy
 * 
 */
PRVFUNC void UcSrvSplitCopy(UCSRV_SINGLE_STREAM_REQUEST  *p_request,
			      UCSRV_SINGLE_STREAM_RESPONSE *p_response,
			      const unsigned char            *p_copy_buffer,
			      int                             size);



PRVFUNC SYSTEM_STATUS UcSrvSeekToPosition(AVCU_API_CONTEXT_HANDLE  context,
				     XULONG position, 
				     XBOOL is_min_position_set, XULONG minimum_position, 
				     XBOOL is_max_position_set, XULONG maximum_position,
				     AVCU_API_SEEK_DIRECTION seek_direction);


PRVFUNC void InitializeResponse(UCSRV_READ_REQUEST *p_streams_request,
				UCSRV_READ_RESPONSE_NFY_DATA     *p_response);

PRVFUNC void UpdateResponsePositions(UCSRV_SINGLE_STREAM_RESPONSE *p_single_response,
				     AVCU_API_FRAME                 *p_frame);

PRVFUNC void UcSrvGetSingleRequestResponseByStreamId(AVCU_API_STREAM_ID                  stream_id,
						      UCSRV_READ_REQUEST            	 *p_read_request,
						      UCSRV_READ_RESPONSE_NFY_DATA  	 *p_read_response,
						      UCSRV_SINGLE_STREAM_REQUEST   	**pp_single_request, 
						      UCSRV_SINGLE_STREAM_RESPONSE  	**pp_single_response);


/** 
 * @brief UcSrvSeekIfRequired
 * 
 * @param[in]   p_read_request 
 * @param[out]  p_seek_done    TRUE if seek was performed. FALSE otherwise.
 * 
 * @return status returned from AVCU (only in the case AVCU was called). 
 *         In the case AVCU was not called at all, an "OK" status will be faked.
 * 
 */
PRVFUNC SYSTEM_STATUS UcSrvSeekIfRequired(UCSRV_READ_REQUEST *p_read_request, XBOOL *p_seek_done);

PRVFUNC XBOOL UcSrvIsLimitReached(AVCU_API_FRAME *p_frame, UCSRV_READ_REQUEST *p_read_request, UCSRV_SINGLE_STREAM_RESPONSE *p_single_response);


PRVFUNC void UcSrvRaiseAvcuError(SYSTEM_STATUS 	 avcu_status, 
				 AVCU_API_CONTEXT_HANDLE avcu_context,			       
				 UCSRV_NFY_FUNC  cb,
				 void           *p_user_data);

/** 
 * @brief writes an entire frame (possibly in multiple PES packets) into the response bufer.
 * 
 * @param[in]      p_frame         The frame to write
 * @param[in]      p_single_request  The stream request
 * @param[in][out] p_single_response  The response for the stream for which the frame belongs. 
 *                                 Response is updated by this operation.
 * @param[in]      offset          Instructs the function to begin writing the frame beginning at 'offset'.
 *                                 This also means that part of the frame was already written.
 * @param[out]     p_bytes_written Number of bytes written from the frame
 *
 * @return TRUE if the entire frame was written, FALSE if not
 * 
 */
PRVFUNC XBOOL UcSrvWriteFrameFullOrPartial(AVCU_API_FRAME               *p_frame,
					   UCSRV_SINGLE_STREAM_REQUEST  *p_single_request, 
					   UCSRV_SINGLE_STREAM_RESPONSE *p_single_response,
					   int                           offset,
					   int                          *p_bytes_written);








PRVFUNC MS_STATUS UcSrvHandleSetStreamingRequest(MSG                         *p_msg);

PRVFUNC void AvcuErrorNotifyCallback(void *p_user_data,AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status);

PRVFUNC void SwapBytesIfNeeded(UCSRV_SINGLE_STREAM_REQUEST    *p_request,
			       AVCU_API_FRAME                 *p_frame,
			       int                             position,
			       int                             frame_bytes_processed);

PRVFUNC MS_COMPONENT_TYPE ProcessingFalgs2MsComponnetType(F_PROCESSING_FLAGS processing_flags);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/


/*****************************************************************************\
  \Public Functions Bodies
\*****************************************************************************/


PUBFUNC MS_STATUS UCSRV_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UCSRV_Init");
    SYSTEM_STATUS avcu_status;
    MS_STATUS ms_status = MS_STATUS_ERROR;

    XDEBUG_TRACE1_0("In");
    

    ms_status = MS_STATUS_ERROR;
    avcu_status = AVCU_API_Init();
    MS_XERR_AB(SYSTEM_STATUS_IS_OK(avcu_status));
    
    MS_PORT_CreateSemaphore(&UcServerSem, 0);
    
    MS_PORT_CreateThread (
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_AVCU_WT),
	UcServerThread,
	E_MS_PORT_THREAD_TYPE_AVCU_WT,
	XTRUE, /* create a msg_q */
	&MsgQhandle);
    
    
    MS_PORT_ReleaseSemaphore(UcServerSem);

    /* this call will block until thread is up */
    INITERM_ThreadCreated("uc_server_thread");

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}

PUBFUNC void UCSRV_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("UCSRV_Term");
    XDEBUG_TRACE1_0("In");
    
    MSG msg;

    /* Create the request and send it to the background thread */
    msg.type = E_MSG_TYPE_TERM;
    
    UcSrvSendMsgToThread(&msg);
}


PUBFUNC void UCSRV_CreateContext(char *url, char *dlna_content_format, UCSRV_NFY_FUNC cb, void *p_user_data, UCSRV_ERROR_HANDLING_USER_DATA *p_err_handle_user_data)
{

/*    XDEBUG_DEFINE_FUNC_INFO("UCSRV_CreateContext"); */
    MSG msg;

    /* Create the msg and send it to the background thread */
    msg.type = E_MSG_TYPE_CREATE_CONTEXT;
    msg.cb = cb;
    msg.p_user_data = p_user_data;
    msg.data.create_context_data.url = url;
    msg.data.create_context_data.dlna_content_format = dlna_content_format;
    msg.data.create_context_data.p_err_handle_user_data = p_err_handle_user_data;

    UcSrvSendMsgToThread(&msg);

}

PUBFUNC void UCSRV_FreeContext(AVCU_API_CONTEXT_HANDLE ctx, void *p_streams_info, UCSRV_NFY_FUNC cb,  void *p_user_data)
{
/*    XDEBUG_DEFINE_FUNC_INFO("UCSRV_FreeContext"); */
    MSG msg;

    /* Create the msg and send it to the background thread */
    msg.type = E_MSG_TYPE_FREE_CONTEXT;
    msg.cb = cb;
    msg.p_user_data = p_user_data;
    msg.data.free_context_data.context = ctx;
    msg.data.free_context_data.p_streams_info = p_streams_info;
    UcSrvSendMsgToThread(&msg);    
}


PUBFUNC void UCSRV_Read(UCSRV_READ_REQUEST *p_request, UCSRV_NFY_FUNC cb, void *p_user_data)
{
/*    XDEBUG_DEFINE_FUNC_INFO("UCSRV_Read"); */
    MSG msg;
    msg.type = E_MSG_TYPE_READ;
    msg.cb = cb;
    msg.p_user_data = p_user_data;
    msg.data.read_request_data.request = *p_request;

    UcSrvSendMsgToThread(&msg);

}

PUBFUNC void UCSRV_SetStreamingStatus(
    AVCU_API_CONTEXT_HANDLE avcu_context,
    XBOOL is_streaming,
    UCSRV_NFY_FUNC cb,
    void *p_user_data)
{
    MSG msg;
    msg.type = E_MSG_TYPE_SET_STREAMING; 
    msg.cb = cb;
    msg.p_user_data = p_user_data;
    msg.data.set_streaming_data.is_streaming = is_streaming;
    msg.data.set_streaming_data.avcu_context = avcu_context;
    UcSrvSendMsgToThread(&msg);
}
/*****************************************************************************\
   Private Functions Bodies
\*****************************************************************************/


PRVFUNC void *UcServerThread(void *arg)
{
    XDEBUG_DEFINE_FUNC_INFO("UcServerThread");

    SYSTEM_STATUS avcu_status;

    int is_running = 1;
    MSG msg;
    RESPONSE res;
    char *dlna_content_format;
    char *dlna_additional_info;
    char *dlna_res_size;
    char *dlna_res_duration;
    int dlna_additional_info_prefix_length;
    int dlna_content_format_prefix_length;
    int dlna_res_size_prefix_length;
    int dlna_res_duration_prefix_length;
    
    uint32_t   dlna_res_duration_as_int;
    uint64_t   dlna_res_size_as_int64;
    AVCU_API_PARAM_BAG avcu_pbag;


    XDEBUG_TRACE1_0("IN");

    /* Semaphore is released after the thread has been created. */
    MS_PORT_AcquireSemaphore(UcServerSem);
    /* At this point the thread id is guaranteed to be valid */

    /* TBD: register to watch dog */

    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("uc_server_thread", E_MS_PORT_THREAD_TYPE_AVCU_WT);

    
    /* Start running the server until a server termination msg is received */
    while (is_running)
    {

        /* block until a request is received */
	MS_PORT_GetMessage(MsgQhandle,
			   &msg,
			   sizeof(msg));

	/* copy handle and user data - same for all responses */
        res.p_func = msg.cb;
        res.nfy_data.p_user_data = msg.p_user_data;
 
        switch (msg.type)
        {
	    case E_MSG_TYPE_CREATE_CONTEXT:
		res.nfy_data.type = UCSRV_NFY_TYPE_CREATE_CONTEXT_COMPLETED;

		avcu_status = AVCU_API_InitParameterBag(&avcu_pbag);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */

		dlna_content_format_prefix_length = strlen(URI_CONTENT_FORMAT_EXTENSION);
		dlna_additional_info_prefix_length = strlen(URI_ADDITINAL_INFO_EXTENSION);
		dlna_res_size_prefix_length = strlen(URI_RES_SIZE_EXTENSION);
		dlna_res_duration_prefix_length = strlen(URI_RES_DURATION_EXTENSION);

		dlna_content_format = strstr(msg.data.create_context_data.url, URI_CONTENT_FORMAT_EXTENSION);
		dlna_additional_info = strstr(msg.data.create_context_data.url, URI_ADDITINAL_INFO_EXTENSION);
		dlna_res_size = strstr(msg.data.create_context_data.url, URI_RES_SIZE_EXTENSION);
		dlna_res_duration = strstr(msg.data.create_context_data.url, URI_RES_DURATION_EXTENSION);

		if(dlna_additional_info != NULL)
		{
		    dlna_additional_info += dlna_additional_info_prefix_length;
		    *(dlna_additional_info-dlna_additional_info_prefix_length)=0; /* trims the url to remove the argument*/

		    avcu_status = AVCU_API_SetParameterBagAdditionalInfo(&avcu_pbag, 
									 &dlna_additional_info);
		    MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */
		}

		if(dlna_content_format != NULL)
		{
		    dlna_content_format += dlna_content_format_prefix_length;
		    *(dlna_content_format-dlna_content_format_prefix_length)=0; /* trims the url to remove the argument*/
		    avcu_status = AVCU_API_SetParameterBagPcmMimeType(&avcu_pbag, 
								      &dlna_content_format);
		    MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */

		}
		if(dlna_res_size != NULL)
		{
		    dlna_res_size += dlna_res_size_prefix_length;
		    *(dlna_res_size-dlna_res_size_prefix_length)=0; /* trims the url to remove the argument*/
		}	

		if(dlna_res_duration != NULL)
		{
		    dlna_res_duration += dlna_res_duration_prefix_length;
		    *(dlna_res_duration-dlna_res_duration_prefix_length)=0; /* trims the url to remove the argument*/
		}	

                /* we need to do the convertion from atoi for both the size and duration after we finished triming the string. otherwise we will send 
		 to the atoi the string with the next ?somthing=something value*/		
		if(dlna_res_size != NULL)
                {
		    dlna_res_size_as_int64     = MSUTILS_atoi64(dlna_res_size);
		    avcu_status = AVCU_API_SetParameterBagFileSize(&avcu_pbag, 
								   dlna_res_size_as_int64);
		    
		    MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */

		}

		if(dlna_res_duration != NULL)
		{

		    dlna_res_duration_as_int   = atoi(dlna_res_duration);
		    avcu_status = AVCU_API_SetParameterBagFileDuration(&avcu_pbag, 
								       dlna_res_duration_as_int);
		    
		    MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */

		}

		avcu_status = AVCU_API_SetParameterBagErrNotifyFunc(&avcu_pbag, 
								    AvcuErrorNotifyCallback);
		
		MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */

                /* the user data is in the uc_parser object so it will be saved as long as the uc_parser exist*/
		avcu_status = AVCU_API_SetParameterBagUserData(&avcu_pbag,
							        msg.data.create_context_data.p_err_handle_user_data); 

		MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */

		avcu_status = AVCU_API_CreateContext(msg.data.create_context_data.url, 
						     &avcu_pbag,
						     &res.nfy_data.data.create_context_data.ctx);

		if(SYSTEM_STATUS_IS_OK(avcu_status))
		{
		    avcu_status = AVCU_API_ReadStreamInfo(res.nfy_data.data.create_context_data.ctx, 
							  (AVCU_API_STREAM_INFO**)&res.nfy_data.data.create_context_data.p_streams_info);
		    if(SYSTEM_STATUS_IS_OK(avcu_status))
		    {

			XDEBUG_TRACE1_3("Created context [%d] and stream info [0x%p] for %s",
					res.nfy_data.data.create_context_data.ctx, 
					res.nfy_data.data.create_context_data.p_streams_info,
					msg.data.create_context_data.url);
		    }
		    else
		    {
			XDEBUG_ERR2_2("Created context [%d] for %s but failed to create stream info. Closing context.", 
				      res.nfy_data.data.create_context_data.ctx,
				      msg.data.create_context_data.url);
			
			avcu_status = AVCU_API_DestroyContext(msg.data.free_context_data.context);
			MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status)); /* not expected to fail */
		    }
		}
		else
		{
		    XDEBUG_ERR2_1("Failed to create AVCU context for %s", msg.data.create_context_data.url);
		}
		   
		res.nfy_data.status = avcu_status;

		break;

	    case E_MSG_TYPE_FREE_CONTEXT:

		XDEBUG_TRACE1_2("Destroying AVCU Context [%d] and stream info [0x%p]", 
				msg.data.free_context_data.context,
				msg.data.free_context_data.p_streams_info);

		res.nfy_data.type = UCSRV_NFY_TYPE_FREE_CONTEXT_COMPLETED;
		res.nfy_data.status = AVCU_API_STATUS_OK; /* freeing a context and stream info should always succeed */

		avcu_status = AVCU_API_FreeStreamInfo(msg.data.free_context_data.context, 
						      (AVCU_API_STREAM_INFO*)msg.data.free_context_data.p_streams_info);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status));
		avcu_status = AVCU_API_DestroyContext(msg.data.free_context_data.context);
		MS_ASSERT(SYSTEM_STATUS_IS_OK(avcu_status));

                break;
		
            case E_MSG_TYPE_READ:
		res.nfy_data.type = UCSRV_NFY_TYPE_READ_REQUEST_COMPLETED;
		res.nfy_data.status = UcSrvHandleReadRequest(&msg, &res.nfy_data.data.read_response_data);
		break;
	    case E_MSG_TYPE_SEEK:
		res.nfy_data.type = UCSRV_NFY_TYPE_SEEK_REQUEST_COMPLETED;
		res.nfy_data.status = UcSrvHandleSeekRequest(&msg, &res.nfy_data.data.seek_response_data);
		break;
	    case E_MSG_TYPE_SET_STREAMING:
		res.nfy_data.type = UCSRV_NFY_TYPE_SET_STREAMING_REQUEST_COMPLETED;
		res.nfy_data.status = UcSrvHandleSetStreamingRequest(&msg);
		break;
	    case E_MSG_TYPE_TERM:
		XDEBUG_TRACE1_0("received termination message");
		is_running = 0;
		break;

            case E_MSG_TYPE_INVALID:
	    case E_MSG_TYPE_LAST:
		MS_ASSERT_ZERO("invalid request type");
		break;
        }
	
	if(is_running != 0) /* if term was called we don't need to nfy anything */
	{
	    /* switch to event manager context */
	    EVENTMGR_CallNfyFunc(UcSrvEventMgrCallback,
				 XNULL,
				 &res,
				 sizeof(res));
	}
    } /* loop */
    
    XDEBUG_TRACE1_0("UC Server destruct sem \n");
    MS_PORT_DestroySemaphore(UcServerSem);
    UcServerSem = XNULL;

	/* release thread message queue */
    XDEBUG_TRACE1_0("UC Server destruct message queue\n");
    MS_PORT_DestructMsgQ(MsgQhandle);

    INITERM_ThreadIsDown("uc_server");

    XDEBUG_TRACE1_0("UC Server Responses callback exiting");
    return NULL;
}

PRVFUNC void UcSrvSendMsgToThread( MSG  *p_msg)
{
   
    MS_PORT_SendMessage(MsgQhandle, p_msg, sizeof(*p_msg));
}


PRVFUNC void UcSrvEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvEventMgrCallback");

    RESPONSE *p_response;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(RESPONSE));

    p_response = (RESPONSE*)nfy_data.data.nfy_requested_data.p_arg;

    /* Call the callback */
    p_response->p_func(&p_response->nfy_data);
}

PRVFUNC void UcSrvSplitCopy(UCSRV_SINGLE_STREAM_REQUEST  *p_request,
			      UCSRV_SINGLE_STREAM_RESPONSE *p_response,
			      const unsigned char            *p_copy_buffer,
			      int                             size)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvSplitCopy");
    
    int bytes_left_in_first_buffer = p_request->num_bytes - p_response->num_bytes;
    int bytes_left_in_aux_buffer = p_request->num_bytes_aux - p_response->num_bytes_aux;

    int bytes_to_copy_to_first_buffer = MIN(bytes_left_in_first_buffer, size);
    int bytes_to_copy_to_aux_buffer = MIN(bytes_left_in_aux_buffer, (size - bytes_to_copy_to_first_buffer));

    /* should only fail if there is not enough place in the buffers, which should not happen by this module's logic */
    MS_ASSERT((bytes_to_copy_to_first_buffer + bytes_to_copy_to_aux_buffer) == size);

    if(bytes_to_copy_to_first_buffer > 0)
    {
	memcpy(p_request->p_buffer + p_response->num_bytes, 
	       p_copy_buffer,
	       bytes_to_copy_to_first_buffer);
	p_response->num_bytes += bytes_to_copy_to_first_buffer;
    }

    if(bytes_to_copy_to_aux_buffer > 0)
    {
	memcpy(p_request->p_buffer_aux + p_response->num_bytes_aux, 
	       p_copy_buffer + bytes_to_copy_to_first_buffer, 
	       bytes_to_copy_to_aux_buffer);
        p_response->num_bytes_aux += bytes_to_copy_to_aux_buffer;
    }    
}


PRVFUNC SYSTEM_STATUS UcSrvSeekToPosition(AVCU_API_CONTEXT_HANDLE  context,
				     XULONG position, 
				     XBOOL is_min_position_set, XULONG minimum_position, 
				     XBOOL is_max_position_set, XULONG maximum_position,
				     AVCU_API_SEEK_DIRECTION seek_direction)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvSeekToPosition");

    SYSTEM_STATUS  avcu_status = AVCU_API_STATUS_OK;
    XULONG         updated_position=position;
    AVCU_API_FRAME frame;
    XBOOL          again=XFALSE;
   
    int num_of_seeks_done = 0;
    /* position should not be negative. BOF should be blocked at uc_parser */
    XDEBUG_ASSERT(position >= 0);
   
    XDEBUG_TRACE1_7("context=%d, position=%d, min position %s set, min position=%d, max position is %s set, max position=%d, seek_direction=%d",
		   context, position, (is_min_position_set) ? "is" : "is not", minimum_position, (is_max_position_set) ? "is" : "is not", maximum_position, seek_direction);

    do {
	avcu_status = AVCU_API_Seek(context, updated_position, seek_direction);
	num_of_seeks_done++;

	MS_ASSERT((avcu_status == AVCU_API_STATUS_OK) || (avcu_status == AVCU_API_STATUS_EOF_REACHED));

	AVCU_API_GetCurrentFrame(context, &frame);
	if(avcu_status == AVCU_API_STATUS_OK &&
	   is_min_position_set == XTRUE &&
	   frame.timePosition != AVCU_API_TIME_STAMP_ILLEGAL &&
	       frame.timePosition <= minimum_position)
	    {
		XDEBUG_WARN1_4("seeking to %d with minimum position %d landed at %d. Increasing by %d and trying again.",  
			       updated_position, minimum_position, frame.timePosition, SEEK_STEP);
	    updated_position += SEEK_STEP*num_of_seeks_done;
		again=XTRUE;
	    }
	else if((is_max_position_set == XTRUE) &&
		(((frame.timePosition != AVCU_API_TIME_STAMP_ILLEGAL) && (frame.timePosition >= maximum_position))
		||
		 (avcu_status == AVCU_API_STATUS_EOF_REACHED)))
	    {
	    XDEBUG_WARN1_4("seeking to %d with maximum position %d landed at %d. "
                            "Decreasing by %d and trying again. can be also because EOF reached while in rewind",  
			       updated_position, maximum_position, frame.timePosition, SEEK_STEP);
		if (updated_position == 0)
		{
		    /* can't try to seek before BOF */ 
		    avcu_status = AVCU_API_STATUS_EOF_REACHED;
		    again=XFALSE;
		}
		else /* try to reduce the seek and try again */
		{
		if (updated_position >= (SEEK_STEP*num_of_seeks_done))
		    {
		    updated_position -= SEEK_STEP*num_of_seeks_done;
		    }
		    else
		    {
			updated_position = 0;
		    }
		    again=XTRUE;
		}
	    }
	    else /* value is with in max and min (or no min/max set) we can go ahead */
	    {
		again=XFALSE;
	}
    } while (((avcu_status == AVCU_API_STATUS_OK) || (avcu_status == AVCU_API_STATUS_EOF_REACHED)) && 
	     again == XTRUE );
    
    return avcu_status;
}

PRVFUNC SYSTEM_STATUS UcSrvHandleSeekRequest(MSG                         *p_msg,
					     UCSRV_SEEK_RESPONSE_NFY_DATA  *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvHandleSeekRequest");
    SYSTEM_STATUS avcu_status;
    XULONG seek_time = XI64Low(&p_msg->data.seek_request_data.seek_time64);

    XDEBUG_TRACE1_2("context [%d] seeking to position [%d]", p_msg->data.seek_request_data.context, seek_time);

    avcu_status = AVCU_API_Seek(p_msg->data.seek_request_data.context, seek_time, p_msg->data.seek_request_data.seek_direction);

    if(avcu_status == AVCU_API_STATUS_EOF_REACHED)
    {
	XDEBUG_TRACE1_1("request to seek to %d but reached EOF" , seek_time);
	p_response->is_eof = 1; 
    }
    return avcu_status;
}

PRVFUNC void InitializeResponse(UCSRV_READ_REQUEST               *p_streams_request,
				UCSRV_READ_RESPONSE_NFY_DATA     *p_response)
{
    int i;

   /* initialize general response */
    p_response->ctx = p_streams_request->context;
    p_response->num_streams = p_streams_request->num_requests;
    p_response->is_eof = 0;
    p_response->position_in_last_frame = 0 ;
    p_response->is_frame_complete = XTRUE ; 

    /* Initialize stream responses */
    for(i=0; 
	i < p_streams_request->num_requests; 
	i++)
    {
	p_response->responses[i].id = p_streams_request->requests[i].id;
	p_response->responses[i].num_bytes = 0;
	p_response->responses[i].p_buffer = p_streams_request->requests[i].p_buffer;
	p_response->responses[i].num_bytes_aux = 0;
	p_response->responses[i].p_buffer_aux = p_streams_request->requests[i].p_buffer_aux;
	p_response->responses[i].frames_returned = 0;
	p_response->responses[i].first_frame_time = UCSRV_ILLEGAL_TIME_STAMP;
	p_response->responses[i].last_frame_time = UCSRV_ILLEGAL_TIME_STAMP;
    } 
}


PRVFUNC SYSTEM_STATUS UcSrvSeekIfRequired(UCSRV_READ_REQUEST *p_read_request, XBOOL *p_seek_done)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvSeekIfRequired");    
    SYSTEM_STATUS avcu_status = AVCU_API_STATUS_OK;
    *p_seek_done = XFALSE;

    if(p_read_request->do_seek == XTRUE)
    {
        avcu_status = UcSrvSeekToPosition(p_read_request->context,
                                          p_read_request->seek_position,
                                          p_read_request->set_min_position,
                                          p_read_request->minimum_position,
                                          p_read_request->set_max_position,
                                          p_read_request->maximum_position,
                                          p_read_request->seek_direction);
	
	if (avcu_status == AVCU_API_STATUS_OK)
	{
	    XDEBUG_TRACE1_1("Seeking to [%d] succeeded", p_read_request->seek_position);
	    *p_seek_done = XTRUE;
	}
        else if (avcu_status == AVCU_API_STATUS_EOF_REACHED)
        {
	    XDEBUG_WARN1_1("Seeking to [%d] reached EOF", p_read_request->seek_position);
        }
        else if (avcu_status == AVCU_API_STATUS_IO_ERROR)
	{
            XDEBUG_ERR2_1("Seeking to [%d] failed with status AVCU_API_STATUS_IO_ERROR. Continuing without seek", p_read_request->seek_position);
        }
	else
	{
            XDEBUG_ERR2_2("Seeking to [%d] failed with status 0x%x. Continuing without seek", p_read_request->seek_position, avcu_status);
	}
    }
    return avcu_status;
}

PRVFUNC XBOOL UcSrvIsLimitReached(AVCU_API_FRAME               *p_frame, 
				  UCSRV_READ_REQUEST           *p_read_request, 
				  UCSRV_SINGLE_STREAM_RESPONSE *p_single_response)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvIsLimitReached");
    XBOOL limit_reached = XFALSE;

    if (p_read_request->duration_limit.type == E_MS_DURATION_TYPE_BY_TIME && 
	p_frame->timePosition != AVCU_API_TIME_STAMP_ILLEGAL &&
	p_single_response->first_frame_time != UCSRV_ILLEGAL_TIME_STAMP &&
	p_frame->timePosition > p_single_response->first_frame_time && /* seen cases where frames were not in order. */
	p_frame->timePosition - p_single_response->first_frame_time > p_read_request->duration_limit.u.time)
    {
	XDEBUG_TRACE1_2("Time limit reached time=%d, limit=%d",
			p_frame->timePosition - p_single_response->first_frame_time,
			p_read_request->duration_limit.u.time);
	limit_reached = XTRUE;
    }
    else if (p_read_request->duration_limit.type == E_MS_DURATION_TYPE_BY_FRAMES &&
	     p_single_response->frames_returned + 1 > p_read_request->duration_limit.u.frames)
    {
	XDEBUG_TRACE1_1("Frame limit reached frames=%d",
			p_read_request->duration_limit.u.frames);
	limit_reached = XTRUE;				
    }
    
    return limit_reached;

}
PRVFUNC XBOOL UcSrvWriteFrameFullOrPartial(AVCU_API_FRAME               *p_frame,
					   UCSRV_SINGLE_STREAM_REQUEST  *p_single_request, 
					   UCSRV_SINGLE_STREAM_RESPONSE *p_single_response,
					   int                           offset,
					   int                          *p_bytes_written)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvWriteFrameFullOrPartial");
    int   frame_written_bytes = offset;
    int   space_left;
    XBOOL ret_is_frame_complete = XFALSE;

    if (frame_written_bytes >= p_frame->bufferSize)
    {
	XDEBUG_ERR1_2("frame_written_bytes = %d, p_frame->bufferSize = %d", frame_written_bytes, p_frame->bufferSize);
	XDEBUG_ASSERT_ZERO("frame_written_bytes >= p_frame->bufferSize");
    }

    space_left = 
	(p_single_request->num_bytes + p_single_request->num_bytes_aux) -
	(p_single_response->num_bytes + p_single_response->num_bytes_aux);

    while((frame_written_bytes != p_frame->bufferSize) && 
	  (space_left >= MIN_PES_PACKET))
    {
	
	frame_written_bytes += UcSrvWritePesPacket(p_single_request,
						   p_single_response,
						   p_frame,
						   frame_written_bytes,
						   space_left);
	
	UpdateResponsePositions(p_single_response, p_frame);
	
	space_left =
	    (p_single_request->num_bytes + p_single_request->num_bytes_aux) -
	    (p_single_response->num_bytes + p_single_response->num_bytes_aux);
    }

    *p_bytes_written = frame_written_bytes;

    if (frame_written_bytes == p_frame->bufferSize)
    {
	p_single_response->frames_returned++;
	ret_is_frame_complete = XTRUE;
    }

    return ret_is_frame_complete;

}

PRVFUNC SYSTEM_STATUS UcSrvHandleReadRequest(MSG                             *p_msg,
					     UCSRV_READ_RESPONSE_NFY_DATA    *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvHandleReadRequest");

    AVCU_API_FRAME                frame;
    SYSTEM_STATUS                 avcu_status = AVCU_API_STATUS_OK;
    UCSRV_READ_REQUEST           *p_read_request = &p_msg->data.read_request_data.request;
   
    UCSRV_SINGLE_STREAM_REQUEST  *p_single_request;
    UCSRV_SINGLE_STREAM_RESPONSE *p_single_response;
    XBOOL                         limit_reached = XFALSE;

    XBOOL                         was_seek_done;

    int                           offset_in_frame = p_read_request->position_in_incomplete_frame;

    uint32_t                      current_time=0U;
    uint32_t                      read_expiration_time=0U;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    XULONG                        duration;
    char                          *duration_string;

    if (p_read_request->set_duration_limit == XTRUE)
    {
	if (p_read_request->duration_limit.type == E_MS_DURATION_TYPE_BY_TIME)
	{
	    duration = p_read_request->duration_limit.u.time;
	    duration_string="milliseconds";
	}
	else
	{
	    MS_ASSERT(p_read_request->duration_limit.type == E_MS_DURATION_TYPE_BY_FRAMES);
	    duration = p_read_request->duration_limit.u.frames;
	    duration_string="frames";
	}	    
    }
    else
    {
	duration = 0;
	duration_string="no limit";
    }
#endif

    
    XDEBUG_TRACE1_9("Context [%d], [%d] requests, cancel_token [%s], seek position [%d],"
		    "min position [%d], max position [%d], "
		    "duration limit [%d %s], "
		    "position in incomplete frame [%d]",
		    p_read_request->context,
		    p_read_request->num_requests,
		    XBOOL_TO_STRING(*(p_read_request->p_cancel_token)),
		    (p_read_request->do_seek == XTRUE) ? p_read_request->seek_position : 0xffffffff,
		    (p_read_request->set_min_position == XTRUE) ? p_read_request->minimum_position : 0xffffffff,
		    (p_read_request->set_max_position == XTRUE) ? p_read_request->maximum_position : 0xffffffff,
		    duration,
		    duration_string,
		    p_read_request->position_in_incomplete_frame);   

    /* we don't do anything different if seek failed. We continue as usuall. */
    avcu_status = UcSrvSeekIfRequired(p_read_request, &was_seek_done);
    
    if(was_seek_done == XTRUE)
    {
	offset_in_frame = 0;
    }

    InitializeResponse(p_read_request, p_response);	

    if(p_read_request->timeout != UCSRV_REQUEST_TIMEOUT_INVALID)
    {
        read_expiration_time = MS_PORT_GetTimeInMilli();
        read_expiration_time += (uint32_t)p_read_request->timeout;
        XDEBUG_TRACE1_1("read expiration time has been set to %d", read_expiration_time);
    }

    
    while(avcu_status == AVCU_API_STATUS_OK &&
	  limit_reached == XFALSE &&
	  p_response->is_frame_complete == XTRUE &&
	  *p_read_request->p_cancel_token == XFALSE)
    {

        avcu_status = AVCU_API_GetCurrentFrame(p_read_request->context, &frame);

        if (*p_read_request->p_cancel_token == XTRUE || avcu_status != AVCU_API_STATUS_OK)
        {
	        break;
        }
	
        UcSrvGetSingleRequestResponseByStreamId(frame.streamId, p_read_request, p_response, &p_single_request, &p_single_response);
	    
        p_response->is_frame_complete = UcSrvWriteFrameFullOrPartial(&frame, 
                                    p_single_request, 
                                    p_single_response, 
                                    offset_in_frame,
                                    &(p_response->position_in_last_frame));		
	
        offset_in_frame = 0; /* offset can be non-zero only for the first frame in the request*/

        limit_reached = UcSrvIsLimitReached(&frame, p_read_request, p_single_response);

        if (p_response->is_frame_complete)
        {
            avcu_status = AVCU_API_AdvanceFrame(p_read_request->context);
        }

        if((p_read_request->timeout != UCSRV_REQUEST_TIMEOUT_INVALID) )
        {
            /* Check if timetout has been expired each 5 frames read  */
            current_time = MS_PORT_GetTimeInMilli();
            if(current_time >= read_expiration_time)
            {
                XDEBUG_TRACE1_2("read expiration time arrived, current_time=%d, expiration_time=%d, exit read loop", current_time, read_expiration_time);
                break;
            }
        }
        /* TBD: need to take care of case where there is no space even for the first frame */
    } 
    

    if (avcu_status == AVCU_API_STATUS_EOF_REACHED)
    {
	XDEBUG_TRACE1_0("reached EOF");
	p_response->is_eof = 1;
    }
    else if (avcu_status != AVCU_API_STATUS_OK)
    {
	XDEBUG_ERR1_1("Exiting with avcu status %d", avcu_status);
    }

    if(*p_read_request->p_cancel_token == XTRUE)
    {
	XDEBUG_TRACE1_0("cancel token set");
    }
       
    return avcu_status;
}

PRVFUNC void UcSrvGetSingleRequestResponseByStreamId(AVCU_API_STREAM_ID                  stream_id,
						      UCSRV_READ_REQUEST            	 *p_read_request,
						      UCSRV_READ_RESPONSE_NFY_DATA  	 *p_read_response,
						      UCSRV_SINGLE_STREAM_REQUEST   	**pp_single_request, 
						      UCSRV_SINGLE_STREAM_RESPONSE  	**pp_single_response)
{    
    XDEBUG_DEFINE_FUNC_INFO("UcSrvGetSingleRequestResponseByStreamId");
    int i;
    
    *pp_single_request = XNULL;
    *pp_single_response = XNULL;
    /* find the respone entry by frame's ID */
    for(i=0; i<p_read_request->num_requests; i++)
    {
	if(stream_id == p_read_request->requests[i].id)
	{
	    break;
	}
    }

    MS_ASSERT(i<p_read_request->num_requests);

    if (i<p_read_request->num_requests)
    {
	*pp_single_request  = &p_read_request->requests[i];
	*pp_single_response = &p_read_response->responses[i];
    }
}


PUBFUNC void UCSRV_SelectStreams(AVCU_API_CONTEXT_HANDLE ctx,
				   AVCU_API_STREAM_ID      video,
				   AVCU_API_STREAM_ID      audio,
				   AVCU_API_STREAM_ID      subs)
{
    XDEBUG_DEFINE_FUNC_INFO("UCSRV_SelectStreams");
    
    SYSTEM_STATUS            sys_status;
    AVCU_API_SELECTED_STREAM selection;
    
    XDEBUG_TRACE1_4("Context [%d], vid [%d], aud [%d], subs [%d]",
		    ctx, video, audio, subs);
    
    selection.audioStreamId = audio;
    selection.videoStreamId = video;
    selection.subtitleStreamId = subs;
   
    sys_status = AVCU_API_SelectStreamInfo(ctx, &selection);
    
/* Should never fail. The AVCU provided these streams and they should be valid and selectable. */   
    MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_status)); 

}

PUBFUNC void UCSRV_SetSubtitlesOffset(AVCU_API_CONTEXT_HANDLE ctx,
				      AVCU_API_STREAM_ID      subs,
				      AVCU_API_TIME_OFFSET    offset)
{
    XDEBUG_DEFINE_FUNC_INFO("UCSRV_SetSubtitlesOffset");

    SYSTEM_STATUS            sys_status;

    XDEBUG_TRACE1_3("Context [%d], subs [%d], offset [%d]", ctx, subs, offset);    
    
    sys_status = AVCU_API_SetStreamOffset(ctx, subs, offset);
    MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_status));
}

PUBFUNC void UCSRV_SetPosition(AVCU_API_CONTEXT_HANDLE avcu_context,
				 XI64 pos_time64,
				 AVCU_API_SEEK_DIRECTION seek_direction,
				 UCSRV_NFY_FUNC cb,
				 void *p_user_data)
{
    /*    XDEBUG_DEFINE_FUNC_INFO("CDISERVER_CallMeNow"); */
    MSG msg;
    
    /* Create the msg and send it to the background thread */
    msg.type = E_MSG_TYPE_SEEK; 
    
    msg.cb = cb;
    msg.p_user_data = p_user_data;
    msg.data.seek_request_data.seek_time64 = pos_time64;
    msg.data.seek_request_data.seek_direction = seek_direction;
    msg.data.seek_request_data.context = avcu_context; 
    UcSrvSendMsgToThread(&msg);


}

PUBFUNC void UCSRV_CancelCurrentAvcuOperation(AVCU_API_CONTEXT_HANDLE contextHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("UCSRV_CancelCurrentAvcuOperation");

    XDEBUG_TRACE1_1("going to cancel the current download from avcu for context - %d", contextHandle);
    AVCU_API_HaltContext(contextHandle,1);

}

PUBFUNC void UCSRV_ResumeAvcu(AVCU_API_CONTEXT_HANDLE contextHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("UCSRV_ResumeAvcu");

    XDEBUG_TRACE1_1("going to resume avcu for context - %d", contextHandle);
    AVCU_API_HaltContext(contextHandle,0);


}

PUBFUNC void UCSRV_GetDuration(
    AVCU_API_CONTEXT_HANDLE avcu_context,
    uint32_t *p_content_duration)
{
    XDEBUG_DEFINE_FUNC_INFO("UCSRV_GetDuration");
    SYSTEM_STATUS avcu_status;
	
    avcu_status = AVCU_API_GetDuration(avcu_context, p_content_duration);

	/* Should never fail. Duratoin is basedon streams selection, where streams provided by AVCU */	
    MS_ASSERT(avcu_status == AVCU_API_STATUS_OK);
}

PUBFUNC MS_STATUS UCSRV_ConvertAvcuError2MsError(SYSTEM_STATUS avcu_status)
{

    XDEBUG_DEFINE_FUNC_INFO("UCSRV_ConvertAvcuError2MsError");

    MS_STATUS ms_status = MS_STATUS_AVCU_IO_ERROR;
    switch(avcu_status)
    {
	case AVCU_API_STATUS_OK:
	case AVCU_API_STATUS_EOF_REACHED:
	case AVCU_API_STATUS_OPERATION_HALTED:
	    MS_ASSERT("status not expected");
	    break;
	case AVCU_API_STATUS_IO_ERROR:
	    ms_status = MS_STATUS_AVCU_IO_ERROR;
	    break;
	case AVCU_API_STATUS_OPEN_FILE_FAILURE:
	case AVCU_API_STATUS_FAILURE:
	case AVCU_API_STATUS_OS_FAILURE:
	case AVCU_API_STATUS_NO_AVAIL_MEM:
	case AVCU_API_STATUS_NO_AVAIL_CONTEXT:
	case AVCU_API_STATUS_ILLEGAL_PARAMETER:
	case AVCU_API_STATUS_NO_STREAM_SELECTED:
	case AVCU_API_STATUS_READ_WHILE_STALLED:
	case AVCU_API_STATUS_NOT_SUPPORTED:
	case AVCU_API_STATUS_OS_TIMEOUT:
	case AVCU_API_STATUS_INVALID_URL:
	case AVCU_API_STATUS_OBJECT_REDIRECTED:
	case AVCU_API_STATUS_ACCESS_FORBIDDEN:
	case AVCU_API_STATUS_CONTENT_NOT_FOUND:
	case AVCU_API_STATUS_CONTENT_GONE:
	case AVCU_API_STATUS_SERVER_ERROR:
	case AVCU_API_STATUS_IP_NETWORK_DOWN:
	case AVCU_API_STATUS_CONNECTION_ERROR:
	case AVCU_API_STATUS_NAME_LOOKUP_FAILED:
	    ms_status = MS_STATUS_AVCU_IO_ERROR;

#ifdef SYSTEM_TYPE_MOR_CDI
	    /* in evolution we need to convert the AVCU error into FLM and then 
	       into MS error but in fusion we always return MS_STATUS_AVCU_IO_ERROR*/
	    XSTATUS x_status;
	    x_status = AVCU_PORT_ConvertStatus2FLM(avcu_status);
	    ms_status = FLM_NET_LAYER_XStatusToMSStatus(x_status);
#endif
    }

    return ms_status;
}


PRVFUNC int UcSrvWriteVc1PesPacket(UCSRV_SINGLE_STREAM_REQUEST    *p_request,
				   UCSRV_SINGLE_STREAM_RESPONSE   *p_response,
				   PES_PREFIX                     *p_pes_prefix,
				   AVCU_API_FRAME                 *p_frame,
				   int                             position,
				   int                             space_left)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvWriteVc1PesPacket");

    int        length;  /* PES packet length as defined in the PES header */   
    
    int        max_packet = MIN(space_left - p_pes_prefix->size - 1 /* for 0x80 (trailing_bit_byte) at end of EBDU */, 
				MAX_BYTES_IN_PES_PACKET);

    XBOOL      stop_processing;
    const unsigned char *p_first_byte_to_process = (unsigned char*)p_frame->pBuffer + position; 
    
    const unsigned char *p_last_byte_in_frame = (unsigned char*)p_frame->pBuffer + p_frame->bufferSize - 1;
    const unsigned char *p_last_byte_to_process = 
	p_first_byte_to_process + /* first unprocessed byte in frame */ 
	MIN(p_frame->bufferSize - position, /* what's left of the frame */
	    max_packet - VC1_MAX_START_CODES_PER_PES_PACKET /* space left */) 
	-1 /* point to the last byte in the buffer */;
    
    /* 
       p_position must be a pointer to UNSIGNED char because we later compare the value it 
       points to with 0x03. So if it points to, say, 0xFE and is signed, then the condition (*p_position <= 0x03U)
       would return true.
    */
    unsigned char       *p_position = (unsigned char*)p_first_byte_to_process;
    
    int        zero_counter = 0; /* counts the number of zeroes encounted in sequence */    
    
    int        i;
    
    VC1_EMU_START_CODE_INSTANCE emu_code_list[VC1_MAX_START_CODES_PER_PES_PACKET];
    
    int        start_code_counter = 0;
    
    int        chunk_position;

    int        last_chunk_size = 0;
    
    unsigned char trailing_bit_byte = 0x80; /* Annex E, section E.3 step 1 of SMPTE 421m requires a trailing bit to be added to the end of the RBDU. */
       
    /* Now we make two passes:
       
       First pass - find all start code emulations in the portion of the frame that we intend
       to write to the current PES packet.
       
       Second pass - write the data into the response buffers after emulation prevention.
       
       This is not most efficient way but simpler.

       The reason is that the header file includes the length which is only known after 
       passing over the entire packet. And fixing it in the buffer requires handling the case
       where it was split between two buffers (because of buffer's circularity).
       
    */
    
    stop_processing=XFALSE;
    /* first pass - read frame byte by byte build a table with locations of emulated start codes */
    while( (p_position <= p_last_byte_to_process) &&
	   (start_code_counter < VC1_MAX_START_CODES_PER_PES_PACKET) &&
	   (stop_processing ==  XFALSE)
	)
    {
	if (*p_position == 0)
	{
	    zero_counter++;
	}
	else
	{
	    zero_counter = 0;
	}
	if ((zero_counter == 2) &&
	     (p_position != p_last_byte_in_frame) && /* to make sure it's not the last byte in the frame*/
	     (*(p_position+1) <= 0x03U) ) /* takes care of "0x00 0x00 0x00", "0x00 0x00 0x01", "0x00 0x00 0x02", "0x00 0x00 0x03" */
	{
	    emu_code_list[start_code_counter].position = p_position - p_first_byte_to_process;     
/* subtraction by 2 is necessary so that the position points to the first byte of the start code. */
	    
	    start_code_counter++;
	    zero_counter = 0;		
	}
	if ((zero_counter == 1) &&
	    (p_position != p_last_byte_in_frame) &&
	    (p_position == p_last_byte_to_process))
	{
	    stop_processing=XTRUE;
	}
	else
	{
	    p_position++;
	}
    }

    if(start_code_counter == VC1_MAX_START_CODES_PER_PES_PACKET)
    {
	XDEBUG_TRACE1_1("Reached VC1_MAX_START_CODES_PER_PES_PACKET [%d] in single PES packet", VC1_MAX_START_CODES_PER_PES_PACKET);
    }
    
    /* now we have:
       1. p_position pointing one byte after the last one processed in the original data. 
       2. emu_code_list and start_code_counter updated.
    */    
    
    /* update length in the pes prefix */    
    length = (p_position - p_first_byte_to_process) + /* number of bytes processed */
	start_code_counter + /* extra byte for every start code that needs replacement (because replacement pattern replaces 3 bytes with 4 bytes) */
	p_pes_prefix->size - UNACCOUNTED_FOR_PES_BYTES; /* size of pes header + payload after the length field */
    
    /* If we completed processing the entire frame, we need to add the last byte (stop bit) appended at the end of the BDU 
       (see SMPTE 421m Annex E, section E.3, step 1.) We increment the length to account for that. */ ;
    if((p_position-1) == p_last_byte_in_frame )
    {
	length++;
    }

    p_pes_prefix->buffer[4] = ((length & 0xFF00) >> 8);
    
    p_pes_prefix->buffer[5] = (length & 0xFF);
    
    /* Now that everything is ready - copy data to buffers */
    
    /* Copy the prefix into the requested buffers*/
    UcSrvSplitCopy(p_request, p_response, p_pes_prefix->buffer, p_pes_prefix->size);	
    
    /* chunks are areas between start codes. chunk position identifies the position in the 
       currently handled source buffer (in the frame) where the current chunk being handled is. */	
    
    chunk_position = 0;
    for (i=0 ; i<start_code_counter; i++)
    {
	UcSrvSplitCopy(p_request, p_response, 
		       p_first_byte_to_process + chunk_position, 
		       emu_code_list[i].position - chunk_position + 1);

	/* now write the replacement pattern */
	UcSrvSplitCopy(p_request, p_response,
		       &vc1_emu_replacement_pattern,
		       VC1_EMU_PEPLACEMENT_PATTERN_SIZE);

	chunk_position = emu_code_list[i].position + 1;
	
    }
    
    /* write the last chunk */
    last_chunk_size = p_position - (p_first_byte_to_process + chunk_position);
    if (last_chunk_size > 0)
    {
	UcSrvSplitCopy(p_request, p_response,
			 p_first_byte_to_process + chunk_position,
			 last_chunk_size);
    }
    
    if((p_position-1) == p_last_byte_in_frame)
    {
    UcSrvSplitCopy(p_request, p_response,
		     &trailing_bit_byte, 1);
    }
    
    /* return bytes processed in the frame */
    return (p_position - p_first_byte_to_process);    
    
}

PRVFUNC int UcSrvWritePesPacket(UCSRV_SINGLE_STREAM_REQUEST    *p_request,
				UCSRV_SINGLE_STREAM_RESPONSE   *p_response,
				AVCU_API_FRAME                 *p_frame,
				int                             position,
				int                             max_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("UcSrvWritePesPacket"); 

    PES_PREFIX *p_pes_prefix;
    int        frame_bytes_processed=0;
    XBOOL      is_first_frame = XFALSE;
    XBOOL      is_start_of_frame = XFALSE;
    XBOOL      is_pts_needed = XTRUE;

    PES_CONTENT_DESCRIPTION pes_content_description;
    int64_t                       pts = 0LL;
    /* init the pes_content_description structure needed to create a PES header */
    pes_content_description.stream_type 		   = ProcessingFalgs2MsComponnetType(p_request->processing_flags);
    pes_content_description.data_length 		   = p_frame->bufferSize - position;

    if(p_request->processing_flags & F_PROCESSING_FLAGS_HANDLE_VC1)
    {
	pes_content_description.is_VC1 = XTRUE;
    }
    else
    {
	pes_content_description.is_VC1 = XFALSE;
    }

    pes_content_description.should_add_vc1_sequence_header = (p_request->processing_flags & F_PROCESSING_FLAGS_ADD_VC1_SEQUENCE_HEADER);
    pes_content_description.extra_data_length 		   = p_request->p_es_params->extraDataSize;
    pes_content_description.p_extra_data 		   = p_request->p_es_params->pExtraData;
    pes_content_description.video_height 		   = p_request->p_es_params->height;
    pes_content_description.video_width 		   = p_request->p_es_params->width;


    /* Setting the PTS to be included in the PES header */    
    if(p_frame->is_timeposition_accurate != 1 || p_frame->timePosition == AVCU_API_TIME_STAMP_ILLEGAL)
    {
	is_pts_needed = XFALSE;
    }
    else
    {	
	if (p_request->display_offset != 0)
	{
	    XDEBUG_TRACE1_3("changing PES time from %d to %d milli (offset=%d)", 
			    p_frame->timePosition, 
			    (MAX((int)p_frame->timePosition + p_request->display_offset, 0)), 
			    p_request->display_offset);
	}
	
	pts = 90 * MAX((int)p_frame->timePosition + p_request->display_offset, 0);	       
    }    

    if ( (position == 0) &&
	 (p_response->frames_returned == 0) )
    {
	XDEBUG_TRACE2_0("is_first_frame = XTRUE");

	is_first_frame = XTRUE;
    }

    if (position == 0)	
    {
	XDEBUG_TRACE2_0("is_start_of_frame = XTRUE");

	is_start_of_frame = XTRUE;
    }

    if (pes_content_description.is_VC1 == XTRUE)
    {
	XDEBUG_TRACE2_0("going to generate a VC1 PES header");

	p_pes_prefix = PES_UTILS_GetHeader(&pes_content_description,
					   pts,
					   is_pts_needed,
					   is_start_of_frame,
					   is_first_frame,
					   max_bytes,
					   NULL);
	    
	frame_bytes_processed = UcSrvWriteVc1PesPacket(p_request, p_response, p_pes_prefix, p_frame, position, max_bytes);	
    }
    else if (p_request->processing_flags & F_PROCESSING_FLAGS_ADD_PES)
    {
	p_pes_prefix = PES_UTILS_GetHeader(&pes_content_description,
					   pts,
					   is_pts_needed,
					   is_start_of_frame,
					   is_first_frame,
					   max_bytes,
					   &frame_bytes_processed);

	UcSrvSplitCopy(p_request, p_response, p_pes_prefix->buffer, p_pes_prefix->size);

	SwapBytesIfNeeded(p_request,p_frame,position,frame_bytes_processed);

	UcSrvSplitCopy(p_request, p_response, (unsigned char*)p_frame->pBuffer + position, frame_bytes_processed);
    }
    else /* no PES header - just pass raw frame */
    {
	XDEBUG_TRACE1_0("no need PES header (passing raw frame)");

	frame_bytes_processed=MIN(max_bytes, (p_frame->bufferSize - position));

	SwapBytesIfNeeded(p_request,p_frame,position,frame_bytes_processed);

	UcSrvSplitCopy(p_request, p_response, (unsigned char*)p_frame->pBuffer + position, frame_bytes_processed);
    }
  
    return frame_bytes_processed;
}

PRVFUNC void UpdateResponsePositions(UCSRV_SINGLE_STREAM_RESPONSE *p_single_response,
				     AVCU_API_FRAME               *p_frame)
{
    if ( (p_single_response->first_frame_time == UCSRV_ILLEGAL_TIME_STAMP) &&
	 (p_frame->timePosition != AVCU_API_TIME_STAMP_ILLEGAL))
    {
	p_single_response->first_frame_time = p_frame->timePosition;
    }
    if (p_frame->timePosition != UCSRV_ILLEGAL_TIME_STAMP)
    {
	p_single_response->last_frame_time = p_frame->timePosition;
    }
}





PRVFUNC void UcSrvRaiseAvcuError(SYSTEM_STATUS 	 avcu_status, 
				 AVCU_API_CONTEXT_HANDLE avcu_context,
				 UCSRV_NFY_FUNC  cb,
				 void           *p_user_data)
{

    XDEBUG_DEFINE_FUNC_INFO("UcSrvRaiseAvcuError");
    RESPONSE        res;
		
    res.p_func 						       = cb;
    res.nfy_data.p_user_data 				       = p_user_data;
    res.nfy_data.type 					       = UCSRV_NFY_TYPE_UNSOLICITED_ERROR;
    res.nfy_data.data.unsolicited_error_data.avcu_context      = avcu_context;
    res.nfy_data.status 				       = avcu_status;

    XDEBUG_ERR1_1("Raising unsolicited avcu error - %d ",avcu_status);


    EVENTMGR_CallNfyFunc(UcSrvEventMgrCallback,
			  XNULL,
			  &res,
			  sizeof(res));
}

PRVFUNC MS_STATUS UcSrvHandleSetStreamingRequest(MSG                         *p_msg)
{
    SYSTEM_STATUS avcu_status;
    uint8_t stall_streaming;
    XBOOL                   is_streaming = p_msg->data.set_streaming_data.is_streaming;
    AVCU_API_CONTEXT_HANDLE avcu_context = p_msg->data.set_streaming_data.avcu_context;

    XDEBUG_DEFINE_FUNC_INFO("UcSrvHandleSetStreamingRequest");    
    if(is_streaming)
    {
	stall_streaming = 0;
    }
    else
    {
	stall_streaming = 1;
    }

    XDEBUG_TRACE1_1("calling avcu with stall_streaming=%d",stall_streaming);
    avcu_status = AVCU_API_StallContext(avcu_context,stall_streaming);

    MS_ASSERT(avcu_status == AVCU_API_STATUS_OK);
    
    return MS_STATUS_OK;
}

PRVFUNC void AvcuErrorNotifyCallback(void *p_user_data,AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status)
{
    UcSrvRaiseAvcuError(status,
			avcu_context,
			((UCSRV_ERROR_HANDLING_USER_DATA*)p_user_data)->cb,
			((UCSRV_ERROR_HANDLING_USER_DATA*)p_user_data)->p_user_data);
}

PRVFUNC void SwapBytesIfNeeded(UCSRV_SINGLE_STREAM_REQUEST    *p_request,
			       AVCU_API_FRAME                 *p_frame,
			       int                             position,
			       int                             frame_bytes_processed)
{
    XDEBUG_DEFINE_FUNC_INFO("SwapBytesIfNeeded");    

    int i;
    char temp;
    char *pos_to_swap = (char *)p_frame->pBuffer + position;
    if ( p_request->should_swap_endianes == XTRUE )
    {
	XDEBUG_TRACE1_0(" need to make a swap");
	
	/* if the sample size is 16 we need to swap only 2 bytes. otherwise we need to swap 4 bytes */
	if (p_request->p_es_params->sample_size == 16)
	{
	    XDEBUG_TRACE1_0(" sample size is 16 - performing byte swap between 2 bytes only");
	        
	    for (i=0; i<frame_bytes_processed; i+=2)
	    {
		temp=pos_to_swap[i];
		pos_to_swap[i]=pos_to_swap[i+1];
		pos_to_swap[i+1]=temp;
	    }
	}
	else
	{
	    XDEBUG_TRACE1_0(" sample size is bigger then 16 bytes  - performing byte swap between 4 bytes");

            for (i=0; i<frame_bytes_processed; i+=4)
            {
		/* first swap between the first and the last byte*/
                temp=pos_to_swap[i];
                pos_to_swap[i]=pos_to_swap[i+3];
                pos_to_swap[i+3]=temp;

		/* then swap between the two in the middle*/
		temp=pos_to_swap[i+1];
                pos_to_swap[i+1]=pos_to_swap[i+2];
                pos_to_swap[i+2]=temp;

            }


	}
    }
}

PRVFUNC MS_COMPONENT_TYPE  ProcessingFalgs2MsComponnetType(F_PROCESSING_FLAGS processing_flags)
{
    MS_COMPONENT_TYPE ms_componnet_type = MS_COMPONENT_TYPE_INVALID;
    
    if(processing_flags & F_PROCESSING_FLAGS_VIDEO)
    {
	ms_componnet_type = MS_COMPONENT_VIDEO;
    }
    else if(processing_flags & F_PROCESSING_FLAGS_AUDIO)
    {
	ms_componnet_type = MS_COMPONENT_AUDIO;
    }
    else if(processing_flags & F_PROCESSING_FLAGS_SUBS)
    {
	ms_componnet_type = MS_COMPONENT_SUBTITLES;
    }          
    
    return   ms_componnet_type;
}
