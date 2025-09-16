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

/* ms_export.c
 * Author: Adi Katz
 * Date :  17-January-2010
 *
 * This source file implements the methods outlined in ms_export.h 
 * 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <string.h> /* memset, memcpy, strlen */

#include "ms_export_internal.h"
#include "ms_xdebug.h"
#include "item.h"
#include "event_mgr.h"
#include "config_mgr.h"
#include "frontend_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* wrapper for the client request - sent to the reactor thread */
typedef enum _MS_EXPORT_REQUEST_TYPE
{
    E_MS_EXPORT_REQ_TYPE_INVALID,
    E_MS_EXPORT_REQ_TYPE_READ,
    E_MS_EXPORT_REQ_TYPE_READ_DONE,
    E_MS_EXPORT_REQ_TYPE_RELEASE_BUFFER,
    E_MS_EXPORT_REQ_TYPE_LAST
} MS_EXPORT_REQUEST_TYPE;

typedef struct _MS_EXPORT_REQUEST_READ
{
    MS_EXPORT_OFFSET      		offset;
    MS_EXPORT_LENGTH      		amount;
    MS_EXPORT_DATA_READY_LISTENER  	listener;
    MS_EXPORT_USER_COOKIE 		cookie;
} MS_EXPORT_REQUEST_READ;

typedef struct _MS_EXPORT_REQUEST_READ_DONE
{
    MS_EXPORT_DATA_READY_LISTENER  	 listener;
    char                		*buf_ptr1;
    MS_EXPORT_LENGTH     		 buf_length1;
    char                		*buf_ptr2;
    MS_EXPORT_LENGTH     		 buf_length2;
    MS_EXPORT_BUFFER_ID  		 buf_id;
    MS_EXPORT_USER_COOKIE 		 cookie;
    MS_EXPORT_READ_STATUS 	 	 ms_export_read_status;
} MS_EXPORT_REQUEST_READ_DONE;


typedef struct _MS_EXPORT_REQUEST_RELEASE_BUFFER
{
    MS_EXPORT_BUFFER_ID buf_id;
} MS_EXPORT_REQUEST_RELEASE_BUFFER;

typedef struct _MS_EXPORT_REQUEST
{
    MS_EXPORT_REQUEST_TYPE 	type;
    MS_EXPORT_CONN 		h_media_connection;
    union
    {
	MS_EXPORT_REQUEST_READ        	  	read;
	MS_EXPORT_REQUEST_READ_DONE 		read_done;
	MS_EXPORT_REQUEST_RELEASE_BUFFER  	release_buffer;
    } u;
} MS_EXPORT_REQUEST;


typedef struct _MS_EXPORT_CONNECTION_DATA
{
    MS_EXPORT_CONN 			 h_media_connection;
    XBOOL 				 is_valid;
    MS_FILTER 				*p_filter;
    MS_EXPORT_USER_COOKIE 		 cookie;
    MS_EXPORT_DATA_READY_LISTENER  	 listener;
    MS_EXPORT_READ_FUNC			 read_func; 
    MS_EXPORT_RELEASE_BUFFER_FUNC	 release_buffer_func;
} MS_EXPORT_CONNECTION_DATA;


#define MS_EXPORT_MAX_CONNECTION 10 /* used before we read the config value of number of ms_export connection. */

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_EXPORT_API_FILE_ID, "MS_EXPORT_API");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static MS_EXPORT_CONNECTION_DATA ConnectionsData[MS_EXPORT_MAX_CONNECTION];

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/* switch to Event Mgr thread */
PRVFUNC void ExportAPIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);

/* switch to Frontend thread*/ 
PRVFUNC void ExportAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data);

/* handling api calls on the reactor thread */
PRVFUNC void HandleRead(
    MS_EXPORT_CONN 			h_media_connection,
    MS_EXPORT_OFFSET      		offset,
    MS_EXPORT_LENGTH      		amount,
    MS_EXPORT_DATA_READY_LISTENER  	listener,
    MS_EXPORT_USER_COOKIE 		cookie);

PRVFUNC void HandleReleaseBuffer(
    MS_EXPORT_CONN 		h_media_connection,
    MS_EXPORT_BUFFER_ID 	buf_id);

PRVFUNC void ReadDoneCB(
    ITEM   	 		*p_item,
    char                	*buf_ptr1,
    MS_EXPORT_LENGTH     	 buf_length1,
    char                	*buf_ptr2,
    MS_EXPORT_LENGTH     	 buf_length2,
    MS_EXPORT_BUFFER_ID  	 buf_id,
    MS_EXPORT_READ_STATUS 	 ms_export_read_status);

PRVFUNC int GetConnectionData (XCONNECTION h_media_connection);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
PRVFUNC const char* MsExportReadStatusToString(_in_ MS_EXPORT_READ_STATUS ms_export_status);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_EXPORT_STATUS MS_EXPORT_Read(
    MS_EXPORT_CONN 			h_media_connection,
    MS_EXPORT_OFFSET      		offset,
    MS_EXPORT_LENGTH      		amount,
    MS_EXPORT_DATA_READY_LISTENER  	listener,
    MS_EXPORT_USER_COOKIE 		cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT_Read");
    MS_EXPORT_REQUEST req;

    XDEBUG_TRACE1_4(
	"-MS_EXPORT_API- hMC=0x%x, offset=%ld,%ld "
	"amount=%d",
	h_media_connection,
	XI64Hi(&offset),
	XI64Low(&offset),
	amount);

    memset((void*)&req, 0, sizeof(req));

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_EXPORT_REQ_TYPE_READ;
    req.h_media_connection = h_media_connection;

    req.u.read.offset = offset; /* xi64 */
    req.u.read.amount = amount;
    req.u.read.listener = listener;
    req.u.read.cookie = cookie;

    /* send the request to the event manager context */
    EVENTMGR_CallNfyFunc(ExportAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC MS_EXPORT_STATUS MS_EXPORT_ReleaseBuffer(
    MS_EXPORT_CONN 	h_media_connection,
    MS_EXPORT_BUFFER_ID buf_id)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT_ReleaseBuffer");
    MS_EXPORT_REQUEST req;

    XDEBUG_TRACE1_2("-MS_EXPORT_API- hMC=0x%x buf_id=%d", 
		    h_media_connection,
		    buf_id);

    memset((void*)&req, 0, sizeof(req));

    /* bulid request and send it to the reactor thread */
    req.type = E_MS_EXPORT_REQ_TYPE_RELEASE_BUFFER ;
    req.h_media_connection = h_media_connection;
    req.u.release_buffer.buf_id = buf_id;

    EVENTMGR_CallNfyFunc(ExportAPIEventMgrCallback, NULL, &req, sizeof(req));

    return MS_STATUS_OK;
}


/*===========================================================================*/
PUBFUNC void MS_EXPORT_RegisterHandlerFilter(
    ITEM 				*p_item, 
    MS_FILTER 				*p_filter,
    MS_EXPORT_READ_FUNC 		 read_func,	
    MS_EXPORT_RELEASE_BUFFER_FUNC 	 release_buffer_func)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT_RegisterHandlerFilter");
    int i;

    for (i=0; i < MS_EXPORT_MAX_CONNECTION; ++i)
    {
	if (ConnectionsData[i].is_valid == XFALSE )
	{
	    XDEBUG_TRACE1_0("a filter register at ms_export!");
	    /* store information */
	    ConnectionsData[i].is_valid = XTRUE;
	    ConnectionsData[i].h_media_connection = (MS_EXPORT_CONN)ITEM_GetXconnection(p_item);
	    ConnectionsData[i].p_filter = p_filter;
	    ConnectionsData[i].read_func = read_func;
	    ConnectionsData[i].release_buffer_func = release_buffer_func;
	    ConnectionsData[i].listener = XNULL;
	    ConnectionsData[i].cookie = 0;
	    break;
	}
    }

    /* make sure we found an empty entry */
    MS_ASSERT(i < MS_EXPORT_MAX_CONNECTION); 
    return;
}

/*===========================================================================*/
PUBFUNC void MS_EXPORT_UnregisterHandlerFilter(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_EXPORT_UnregisterHandlerFilter");
    int i;

    for (i=0; i < MS_EXPORT_MAX_CONNECTION; ++i)
    {
	if ((ConnectionsData[i].is_valid == XTRUE) && 
	    (ConnectionsData[i].h_media_connection == ITEM_GetXconnection(p_item)) )
	{
	    /* clear information */
	    ConnectionsData[i].is_valid = XFALSE;
	    ConnectionsData[i].p_filter = XNULL;
	    break;
	}
    }

    /* make sure we found the entry to unregister */
    MS_ASSERT(i < MS_EXPORT_MAX_CONNECTION); 
    return;
}


/* ************************* Private functions ******************************* */
/** 
 * @brief This function runs on the event_mgr callback, and passes user
  requests down to the items.
 * 
 * @param nfy_data data specific for each request
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PRVFUNC void ExportAPIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ExportAPIEventMgrCallback");
    MS_EXPORT_REQUEST  *p_req = XNULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_EXPORT_REQUEST));

    p_req = (MS_EXPORT_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_req->type >= E_MS_EXPORT_REQ_TYPE_INVALID) &&
	      (p_req->type <= E_MS_EXPORT_REQ_TYPE_LAST));

    switch (p_req->type)
    {
        case E_MS_EXPORT_REQ_TYPE_READ:
	    HandleRead(p_req->h_media_connection,
		       p_req->u.read.offset,
		       p_req->u.read.amount,
		       p_req->u.read.listener,
		       p_req->u.read.cookie);
	    break;
	case E_MS_EXPORT_REQ_TYPE_RELEASE_BUFFER:
	    HandleReleaseBuffer(p_req->h_media_connection,
				p_req->u.release_buffer.buf_id);
	    break;

        case E_MS_EXPORT_REQ_TYPE_READ_DONE:
	    MS_ASSERT_ZERO("shouldn't reach here, read_done should be switch to frontend thread");
	    break;
	case E_MS_EXPORT_REQ_TYPE_INVALID:
	case E_MS_EXPORT_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid request");
	    break;
    }
}


/** 
 * @brief Handle MS_EXPORT_Read on the reactor thread.
 * @pre 
 * 
 * @param h_media_connection The Media Connection Handle.
 * @param offset offset to read from
 * @param amount amount of bytes to read
 * @param listener callback function to when finish reading
 * @param cookie user cookie [GIGO]
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
PRVFUNC void HandleRead(
    MS_EXPORT_CONN 			h_media_connection,
    MS_EXPORT_OFFSET      		offset,
    MS_EXPORT_LENGTH      		amount,
    MS_EXPORT_DATA_READY_LISTENER  	listener,
    MS_EXPORT_USER_COOKIE 		cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRead");
    int i;

    i = GetConnectionData(h_media_connection);
    if (i != -1) /* got a valid connection */
    {
	/* save data for latter use*/
	ConnectionsData[i].listener = listener;
	ConnectionsData[i].cookie = cookie;
	
	/* call the filter to perform the job */
	ConnectionsData[i].read_func(ConnectionsData[i].p_filter, offset, amount, ReadDoneCB);
    }
    else
    {
	MS_ASSERT_ZERO("didn't find this connection in ms_export array, was read called before run?");
    }

    return;
}

/** 
 * @brief handle the received read done from the filter by calling 
 fronted_nfy to notify the client
 * @pre 
 * 
 * @param p_item item that match the connaction handle to handle
 * @param buf_ptr1 Pointer to the data, can read from this pointer buf_length1 bytes.
 * @param buf_length1 Number of bytes can be read from buf_ptr1 pointer.
 * @param buf_ptr2 Pointer to continued data, can read from this pointer buf_length2 bytes.
 * @param buf_length2 Number of bytes can be read from buf_ptr2 pointer.
 * @param buf_id buffer id that corresponds this pointers
 * @param ms_export_read_status status of this read
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PRVFUNC void ReadDoneCB(
    ITEM   	 		*p_item,
    char                	*buf_ptr1,
    MS_EXPORT_LENGTH     	 buf_length1,
    char                	*buf_ptr2,
    MS_EXPORT_LENGTH     	 buf_length2,
    MS_EXPORT_BUFFER_ID  	 buf_id,
    MS_EXPORT_READ_STATUS 	 ms_export_read_status)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadDoneCB");
    MS_EXPORT_REQUEST req;
    int i;

    i = GetConnectionData(ITEM_GetXconnection(p_item));
    if (i != -1 ) /* got a valid connection */
    {
    	/* sanity check , so we won't end up calling null */
	MS_ASSERT(ConnectionsData[i].listener != XNULL);
	
	XDEBUG_TRACE1_1("got read done from the client, switch thread to frontend and call the listener return status %s",
			MsExportReadStatusToString(ms_export_read_status));
	
	/* generate a msg with all the info for nty client thread and switch to it's context
	   when it get the msg, should call listner */
	memset((void*)&req, 0, sizeof(req));
	
	/* bulid request and send it to the frontend thread */
	req.type = E_MS_EXPORT_REQ_TYPE_READ_DONE;
	req.h_media_connection = (MS_EXPORT_CONN)ITEM_GetXconnection(p_item);
	
	req.u.read_done.listener = ConnectionsData[i].listener;
	req.u.read_done.buf_ptr1 = buf_ptr1;
	req.u.read_done.buf_length1 = buf_length1;
	req.u.read_done.buf_ptr2 = buf_ptr2;
	req.u.read_done.buf_length2 = buf_length2;
	req.u.read_done.buf_id = buf_id;
	req.u.read_done.cookie = ConnectionsData[i].cookie;
	req.u.read_done.ms_export_read_status = ms_export_read_status;
	
	FRONTEND_CallNfyFunc(ExportAPIFrontEndCallback, NULL, &req, sizeof(req));
    }
    else
    {
	MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}


/** 
 * @brief Handle MS_EXPORT_ReleaseBuffer on the reactor thread.
 * 
 * @param h_media_connection The Media Connection Handle.
 * @param buf_id the buffer id to be release.
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
PRVFUNC void HandleReleaseBuffer(
    MS_EXPORT_CONN 		h_media_connection,
    MS_EXPORT_BUFFER_ID 	buf_id)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReleaseBuffer");
    int i;
    
    i = GetConnectionData(h_media_connection);
    if (i != -1 ) /* got a valid connection */
    {
	/* call the filter to perform the job */
	ConnectionsData[i].release_buffer_func(ConnectionsData[i].p_filter, buf_id);
    }
    else
    {
	MS_ASSERT_ZERO("didn't find this connection in ms_export array");
    }

    return;
}


/** 
 * @brief This function runs on the front end callback, and passes user
 requests up to the client.
 * 
 * @param nfy_data data specific for each request
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
PRVFUNC void ExportAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ExportAPIFronEndCallback");
    MS_EXPORT_REQUEST  *p_req = XNULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_FRONTEND_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(MS_EXPORT_REQUEST));

    p_req = (MS_EXPORT_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;

    MS_ASSERT((p_req->type >= E_MS_EXPORT_REQ_TYPE_INVALID) &&
	      (p_req->type <= E_MS_EXPORT_REQ_TYPE_LAST));

    switch (p_req->type)
    {
        case E_MS_EXPORT_REQ_TYPE_READ_DONE:
	    XDEBUG_TRACE1_5("-MS_EXPORT_API- call the listener on h_media = %d, buf_length1 = %d,"
			    " buf_length2 = %d, buf_id = %d with status %d",
			    p_req->h_media_connection,
			    p_req->u.read_done.buf_length1,
			    p_req->u.read_done.buf_length2,
			    p_req->u.read_done.buf_id,
			    p_req->u.read_done.ms_export_read_status);

	    /* just call the cb */
	    p_req->u.read_done.listener(p_req->h_media_connection,
					p_req->u.read_done.buf_ptr1,
					p_req->u.read_done.buf_length1,
					p_req->u.read_done.buf_ptr2,
					p_req->u.read_done.buf_length2,
					p_req->u.read_done.buf_id,
					p_req->u.read_done.cookie,
					p_req->u.read_done.ms_export_read_status);
	    break;

	case E_MS_EXPORT_REQ_TYPE_READ:
	case E_MS_EXPORT_REQ_TYPE_RELEASE_BUFFER:
	    MS_ASSERT_ZERO("Invalid request");
	    break;
	case E_MS_EXPORT_REQ_TYPE_INVALID:
	case E_MS_EXPORT_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid request");
	    break;
    }
}

/** 
 * @brief get the index in the ConnectionsData for the given h_media_connection
 * 
 * @param h_media_connection 
 * 
 * @return the index array, incase of error return -1
 * 
 * @temporal synchronous, immediate 
 */
PRVFUNC int GetConnectionData (XCONNECTION h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("GetConnectionData");
    int i;

    for (i=0; i < MS_EXPORT_MAX_CONNECTION; ++i)
    {
	if ((ConnectionsData[i].is_valid == XTRUE) && 
	    (ConnectionsData[i].h_media_connection == (MS_EXPORT_CONN) h_media_connection) )
	{
	    return i;
	}
    }
    
    XDEBUG_WARN1_1("didn't find h_media_connection %d in ms_export data array, was it register?", h_media_connection);
    return -1;
}


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

PRVFUNC const char* MsExportReadStatusToString(_in_ MS_EXPORT_READ_STATUS ms_export_status)
{
    XDEBUG_DEFINE_FUNC_INFO("MsExportReadStatusToString");
    switch(ms_export_status)
    {
	case MS_EXPORT_READ_STATUS_INVALID:
	    return "MS_EXPORT_READ_STATUS_INVALID";
	case MS_EXPORT_READ_STATUS_OK:
	    return "MS_EXPORT_READ_STATUS_OK";
	case MS_EXPORT_READ_STATUS_CONTINUE:
	    return "MS_EXPORT_READ_STATUS_CONTINUE";	    
	case MS_EXPORT_READ_STATUS_ERROR_OUT_OF_EXPORTED_FILE_BOUNDARIES:
	    return "MS_EXPORT_READ_STATUS_ERROR_OUT_OF_EXPORTED_FILE_BOUNDARIES";
	case MS_EXPORT_READ_STATUS_ERROR:
	    return "MS_EXPORT_READ_STATUS_ERROR";	    
	case MS_EXPORT_READ_STATUS_ERROR_IO:
	    return "MS_EXPORT_READ_STATUS_ERROR_IO";
	case MS_EXPORT_READ_STATUS_LAST:
	    return "MS_EXPORT_READ_STATUS_LAST";
    }
    MS_ASSERT_ZERO("Invalid MS_EXPORT_STATUS to print");
    return "Illegal MS_EXPORT_STATUS";
}
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
