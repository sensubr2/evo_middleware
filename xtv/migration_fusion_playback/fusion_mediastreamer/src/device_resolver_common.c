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

/**
 *
 * @file   device_resolver_common.c
 * @author Gal Moshitch
 * @date   Thu Jul 27 11:46:09 2006
 *
 * @brief  Skeleton of all device resolvers. Implements a background thread
 *         on which the device resolution is done. The actual call to
 *         resolve a device depends on the project and is implemented in
 *         a differt c file.
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <string.h>

#include "ms_xdebug.h"
#include "xporting.h"
#include "ms_types.h"
#include "event_mgr.hpp"
#include "ms_port.h"
#include "initerm.hpp"
#include "device_resolver.h"
#include "device_resolver_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_POSITIONER_FILE_ID, "DEVRESOLVER_COMMON");

/* max devices that the device resolver can resolve in one request */
#define MAX_DEVICES_PER_REQUEST 5

/**
 * @brief Possible requests that can be sent to the background thread
 */
typedef enum
{
    E_DEV_RESOLVER_REQ_TYPE_INVALID,   /*!< @brief Invalid request */
    E_DEV_RESOLVER_REQ_TYPE_RESOLVE,   /*!< @brief Request to resolve a device */
    E_DEV_RESOLVER_REQ_TYPE_TERMINATE, /*!< @brief request to terminate */
    E_DEV_RESOLVER_REQ_TYPE_LAST       /*!< @brief Last value for bounds check */
}DEV_RESOLVER_REQ_TYPE;

/**
 * @brief Wrapper for the paramters of the #DEVRESOLVER_ResolveDevice.
 */
typedef struct _DEV_RESOLVER_RESOLVE_REQUEST
{
    /* paramters for the DEVRESOLVER_ResolveDevice request */
    XCONNECTION 	         xconnection;
    MS_DEVICE_TYPE         	 dev_types[MAX_DEVICES_PER_REQUEST];
    int                          num_dev_types;
    void               		*p_user_data;
    DEV_RESOLVER_RESOLVE_CB 	*p_func;
}DEV_RESOLVER_RESOLVE_REQUEST;

/**
 * @brief Wrapper for all the requests that can be sent to the
 *        background thread.
 */
typedef struct _DEV_RESOLVER_REQUEST
{
    DEV_RESOLVER_REQ_TYPE type;
    union
    {
	DEV_RESOLVER_RESOLVE_REQUEST resolve_req;
    }u;
}DEV_RESOLVER_REQUEST;

/**
 * @brief Wrapper for the results of #DEVRESOLVER_ResolveDevice.
 */
typedef struct _DEV_RESOLVER_RESOLVE_RESPONSE_TO_EVENT_MANAGER
{
    /*
       paramters which will be returned in the callback.
       see CB typedef for more information
    */
    void*                   *p_user_data;
    XCONNECTION              xconnection;
    RESOLVE_DEVICE_RESULT    results[MAX_DEVICES_PER_REQUEST];
    int                      num_results;

    /* notify function (to be called in event_mgr context) */
    DEV_RESOLVER_RESOLVE_CB *p_func;
}DEV_RESOLVER_RESOLVE_RESPONSE_TO_EVENT_MANAGER;

/**
 * @brief Wrapper for the results of the asyc calls to the device resolver.
 *        The results are wrapped on sent back to the context
 *        of the event manager thread, so that the client callback
 *        will be called on the event manager's thread context
 */
typedef struct _DEV_RESOLVER_RESPONSE_TO_EVENT_MGR
{
    DEV_RESOLVER_REQ_TYPE type;
    union
    {
	DEV_RESOLVER_RESOLVE_RESPONSE_TO_EVENT_MANAGER   resolve_response;
    }u;
}DEV_RESOLVER_RESPONSE_TO_EVENT_MGR;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* handle the background thread */
static uint32_t BackgroundThreadMsgQhandle = MS_PORT_ILLEGAL_THREAD_HANDLE;

/*
   semaphore which is used to block the background thread until the
   CreateProcess returns. This is needed to assure that when the background
   thread calls GetMessage, it will have a valid task handle
*/
static void  *server_sem = XNULL;


/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/
PRVFUNC void *DevResolverBackgroundThread(void* p);

PRVFUNC void DevResolverEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);

PRVFUNC void SendMsgToBgThread(DEV_RESOLVER_REQUEST  *p_request);

PRVFUNC void HandleTermServerRequest(int *p_is_running);

/*****************************************************************************\
  \Public functions implementation
\*****************************************************************************/

/*============================================================================*/
PUBFUNC MS_STATUS DEVRESOLVER_Init(void)
{
    /* create & lock the semaphore so that the background thread will block
       until the BackgroundThreadMsgQhandle is valid */
    MS_PORT_CreateSemaphore(&server_sem, 0);

    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_DEV_RES_WT),
	DevResolverBackgroundThread,
	E_MS_PORT_THREAD_TYPE_DEV_RES_WT,
	XTRUE, /* create msg_q */
	&BackgroundThreadMsgQhandle);

    MS_PORT_ReleaseSemaphore(server_sem);

    /* this call will block until thread is up */
    INITERM_ThreadCreated("device_resolver_thread");

    return MS_STATUS_OK;
}

/*============================================================================*/
PUBFUNC MS_STATUS DEVRESOLVER_ResolveDevice(
    XCONNECTION 	        xconnection,
    const MS_DEVICE_TYPE          *p_dev_types,
    int                         num_dev_types,
    void 		       *p_user_data,
    DEV_RESOLVER_RESOLVE_CB    *p_func)
{
    XDEBUG_DEFINE_FUNC_INFO("DEVRESOLVER_ResolveDevice");

    DEV_RESOLVER_REQUEST request;
    MS_STATUS status = MS_STATUS_OK;

    /* check that our message is big enough */
    if (num_dev_types > MAX_DEVICES_PER_REQUEST)
    {
	MS_ASSERT_ZERO("Device resolver does not support so many devices "
			   "in one request");
	XERR_RAISE(status, MS_STATUS_ERROR);
    }
    else
    {
	/* copy request */
	request.type = E_DEV_RESOLVER_REQ_TYPE_RESOLVE;
	request.u.resolve_req.xconnection = xconnection;
	memcpy(request.u.resolve_req.dev_types,
	       p_dev_types,
	       num_dev_types*sizeof(MS_DEVICE_TYPE));
	request.u.resolve_req.num_dev_types = num_dev_types;
	request.u.resolve_req.p_user_data = p_user_data;
	request.u.resolve_req.p_func = p_func;

	/* send to background thread */
	SendMsgToBgThread(&request);
    }

XDEBUG_EXIT_POINT:
    return status;
}

/*============================================================================*/
PUBFUNC MS_STATUS DEVRESOLVER_ResolveDeviceImmediate(
    XCONNECTION 	        xconnection,
    MS_DEVICE_TYPE        	dev_type,
    char     	               *p_dev_path)
{
    /* resolve devices */
    return HandleResolveDeviceRequest(xconnection, dev_type,
				      p_dev_path, NDS_MAX_DEV_LENGTH);
}


/*============================================================================*/
PUBFUNC void DEVRESOLVER_Term(void)
{
    DEV_RESOLVER_REQUEST request;
    request.type = E_DEV_RESOLVER_REQ_TYPE_TERMINATE;

    SendMsgToBgThread(&request);
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/*============================================================================*/
PUBFUNC const char* DEVRESOLVER_DevTypeToString(MS_DEVICE_TYPE dev_type)
{
    switch (dev_type)
    {
	case E_MS_DEV_TYPE_INVALID:
	    return "E_MS_DEV_TYPE_INVALID";
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	    return "E_MS_DEV_TYPE_VIDEO_DECODER";
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	    return "E_MS_DEV_TYPE_AUDIO_DECODER";
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	    return "E_MS_DEV_TYPE_SUBTITLES_DECODER";
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	    return "E_MS_DEV_TYPE_CLOCK_SYNC";
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	    return "E_MS_DEV_TYPE_CHUNK_INPUT";
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	    return "E_MS_DEV_TYPE_DEMUX_OUTPUT";
	case E_MS_DEV_TYPE_TRANSCODER:
		return "E_MS_DEV_TYPE_TRANSCODER";
	case E_MS_DEV_TYPE_REMUX:
	    return "E_MS_DEV_TYPE_REMUX";
	case E_MS_DEV_TYPE_MUXER:
	    return "E_MS_DEV_TYPE_MUXER";
	case E_MS_DEV_TYPE_IP_FRONTEND:
	    return "E_MS_DEV_TYPE_IP_FRONTEND";
	case E_MS_DEV_TYPE_IP_DGREADER:
	    return "E_MS_DEV_TYPE_IP_DGREADER";
    case E_MS_DEV_TYPE_GPDMA_CHANNEL:
        return "E_MS_DEV_TYPE_GPDMA_CHANNEL";
	case E_MS_DEV_TYPE_GPDMA:
	    return "E_MS_DEV_TYPE_GPDMA";
	case E_MS_DEV_TYPE_CMD:
	    return "E_MS_DEV_TYPE_CMD";
	case E_MS_DEV_TYPE_IPTV_INPUT:
            return "E_MS_DEV_TYPE_IPTV_INPUT";
	case E_MS_DEV_TYPE_AUDIO_ENCODER:
		return "E_MS_DEV_TYPE_AUDIO_ENCODER";
	case E_MS_DEV_TYPE_VIDEO_ENCODER:
		return "E_MS_DEV_TYPE_VIDEO_ENCODER";
	case E_MS_DEV_TYPE_LAST:
	    return "E_MS_DEV_TYPE_LAST";
    }
    return "";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*****************************************************************************\
  \Private function implementation
\*****************************************************************************/

/**
 * @brief Sends the given request to the background thread.
 *
 * @param p_request Pointer to the request to send to the background thread
 */
PRVFUNC void SendMsgToBgThread(DEV_RESOLVER_REQUEST  *p_request)
{
    XDEBUG_DEFINE_FUNC_INFO("SendMsgToBgThread");

    XDEBUG_TRACE3_0("Sending message to background thread");

    MS_PORT_SendMessage(BackgroundThreadMsgQhandle, p_request, sizeof(*p_request));
}


/**
 * @brief The background thread start routine.
 *
 */
PRVFUNC void *DevResolverBackgroundThread(void *p_arg)
{
    XDEBUG_DEFINE_FUNC_INFO("DevResolverBackgroundThread");

    int is_running = 1;
    DEV_RESOLVER_REQUEST req;
    DEV_RESOLVER_RESPONSE_TO_EVENT_MGR response;
    int i;

    XDEBUG_TRACE3_0("IN");

    /*
       request and release the server semaphore - this guarantees that when
       the semaphore is released, the task handle is valid and we ca read
       from the message queue
    */
    MS_PORT_AcquireSemaphore(server_sem);
    MS_PORT_ReleaseSemaphore(server_sem);

    XDEBUG_TRACE1_2("device resolver thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    INITERM_ThreadIsUp("device_resolver", E_MS_PORT_THREAD_TYPE_DEV_RES_WT);

    /* Start running the server until server termination request is received */
    while (is_running)
    {
        XDEBUG_TRACE3_0("Reading message");

        /* block until a request is received */
        MS_PORT_GetMessage(BackgroundThreadMsgQhandle, &req, sizeof(req));

        XDEBUG_TRACE3_0("Received message");

	response.type = req.type;
	switch (req.type)
	{
	    case E_DEV_RESOLVER_REQ_TYPE_RESOLVE:
		/* resovle each device */
		for (i=0 ; i<req.u.resolve_req.num_dev_types ; ++i)
		{
		    /* copy dev type to result */
		    response.u.resolve_response.results[i].dev_type =
			req.u.resolve_req.dev_types[i];
		    /* resolve the device */
		    response.u.resolve_response.results[i].resolve_status =
			HandleResolveDeviceRequest(
			    req.u.resolve_req.xconnection,
			    req.u.resolve_req.dev_types[i],
			    response.u.resolve_response.results[i].dev_path,
			    sizeof(response.u.resolve_response.results[i].dev_path));
		}
		/* copy other client params */
		response.u.resolve_response.num_results =
		    req.u.resolve_req.num_dev_types;
		response.u.resolve_response.p_user_data =
		    req.u.resolve_req.p_user_data;
		response.u.resolve_response.xconnection =
		    req.u.resolve_req.xconnection;
		response.u.resolve_response.p_func =
		    req.u.resolve_req.p_func;

                /* send notification via eventmgr */
		EVENTMGR_CallNfyFunc(DevResolverEventMgrCallback, XNULL, &response,
				     sizeof(response));
		break;

	    case E_DEV_RESOLVER_REQ_TYPE_TERMINATE:
		/* terminate the background thread */
		HandleTermServerRequest(&is_running);
		break;

	    case E_DEV_RESOLVER_REQ_TYPE_INVALID:
	    case E_DEV_RESOLVER_REQ_TYPE_LAST:
		MS_ASSERT_ZERO("Invalid request type");
		break;
	}
    }
    return NULL;
}

/**
 * @brief Callback from the event manager. The background thread sent its
 *        results to this function and the device resolver client callback
 *        function is called from this context.
 *
 * @param nfy_data Data sent to the event manager which wraps the results
 *                 from the background thread.
 */
PRVFUNC void DevResolverEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO("DevResolverEventMgrCallback");

    DEV_RESOLVER_RESPONSE_TO_EVENT_MGR *p_response;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
		  sizeof(DEV_RESOLVER_RESPONSE_TO_EVENT_MGR));

    /* retrieve the response struct from the arg */
    p_response = (DEV_RESOLVER_RESPONSE_TO_EVENT_MGR*)nfy_data.data.
	nfy_requested_data.p_arg;

    switch (p_response->type)
    {
	case E_DEV_RESOLVER_REQ_TYPE_RESOLVE:
	    /* make sure that a function is registered */
	    MS_ASSERT(p_response->u.resolve_response.p_func != XNULL);



	    /* call the callback function */
	    p_response->u.resolve_response.p_func(
		p_response->u.resolve_response.p_user_data,
		p_response->u.resolve_response.xconnection,
		p_response->u.resolve_response.results,
		p_response->u.resolve_response.num_results);

	    break;
	case E_DEV_RESOLVER_REQ_TYPE_TERMINATE:
	case E_DEV_RESOLVER_REQ_TYPE_INVALID:
	case E_DEV_RESOLVER_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid type");
	    break;
    }
}

/**
 * @brief Handles termination of the Device Resolver thread
 *
 * @param p_is_running pointer to the running condition of
 * the device resolver thread main while loop
 */
PRVFUNC void HandleTermServerRequest(int *p_is_running)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTermServerRequest");

    /* time to stop the loop, and exit this thread */
    *p_is_running = 0;

    /* deallocate all common resources */
    XDEBUG_TRACE3_0("Device resolver closes server_sem\n");
    MS_PORT_DestroySemaphore(server_sem);
    server_sem = XNULL;

    INITERM_ThreadIsDown("device_resolver");

    XDEBUG_TRACE3_0("Device resolver thread exiting\n");
    return;
}
