/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: MediaStreamer's interface for the server-side functionality
  in Fusion-Shared-Planner project.
  In Shared-Planner: The server and the client communicates by HTTP protocol. The client requests range of bytes,
  relative to some NFF file. This interface enables the server to send the required data to the client,
  in 2 ways:
  1. MDI/MFS data - the data is provided by outer component to MS, and MS sends it to the client.
  2. Content data - MS gets the required range, reads the data from the disk and sends it to the client.
\*****************************************************************************/

#ifndef MS_EXPORT_H_
#define MS_EXPORT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#if defined MS_STREAM_EXPORT_FUSION || defined MS_STREAM_IMPORT_FUSION 
#define MS_EXPORT_CONN MCM_MEDIACONN_HANDLE
#include "mcm_mediaconn.h"
#include "xi64_conversion.h"
#include "systemlocator.h"
#else  /* non fusion project */
#define MS_EXPORT_CONN XCONNECTION
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* MS EXPORT Length type */
typedef XI64 MS_EXPORT_LENGTH;

/* MS EXPORT Offset type */
typedef XI64 MS_EXPORT_OFFSET;

/* MS EXPORT operation's statuses */
typedef enum _MS_EXPORT_STATUS
{
    MS_EXPORT_STATUS_INVALID = 0,                           /*!< @brief invalid value (don't use it) */
    MS_EXPORT_STATUS_OK,                                    /*!< @brief All the available data has been provided */
    MS_EXPORT_STATUS_OK_PARTIAL,                            /*!< @brief complaint to HTTP 206*/
    MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES,          /*!< @brief Requested read range crosses the exported file range, data was provided only until the end of the exported file */
    MS_EXPORT_STATUS_ERROR,                                 /*!< @brief Data cannot be provided due to error */
    MS_EXPORT_STATUS_ERROR_IO,                              /*!< @brief Data cannot be provided due to I/O error */
    MS_EXPORT_STATUS_ERROR_SOCKET_ERROR,                    /*!< @brief Data cannot be provided due to network socket error*/
    MS_EXPORT_STATUS_ERROR_CONNECTION_CLOSED_BY_PEER,       /*!< @brief Network connection was closed by peer */
    MS_EXPORT_STATUS_ERROR_CONNECTION_TIMEOUT,              /*!< @brief Timeout on a network operation (send/recv) */
    MS_EXPORT_STATUS_ERROR_COULDNT_CONNECT,                 /*!< @brief complaint to HTTP could not connect error*/
    MS_EXPORT_STATUS_ERROR_BAD_REQUEST,                     /*!< @brief complaint to HTTP 400 BAD_REQUEST */
    MS_EXPORT_STATUS_ERROR_UNAUTHORIZED,                    /*!< @brief complaint to HTTP 401 UNAUTHORIZED */
    MS_EXPORT_STATUS_ERROR_FORBIDDEN,                       /*!< @brief complaint to HTTP 403 FORBIDDEN */
    MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_RESTRICTED,       /*!< @brief complaint to HTTP 403.1 CONTENT_EXPORT_RESTRICTED */
    MS_EXPORT_STATUS_ERROR_RESOURCE_CONFLICT,               /*!< @brief complaint to HTTP 403.2 RESOURCE_CONFLICT */
    MS_EXPORT_STATUS_ERROR_PROXIMITY_CHECK_FAILED,          /*!< @brief complaint to HTTP 403.3 PROXIMITY_CHECK_FAILED */
    MS_EXPORT_STATUS_ERROR_AUTHENTICATION_FAILED,           /*!< @brief complaint to HTTP 403.4 AUTHENTICATION_FAILED */
    MS_EXPORT_STATUS_ERROR_SERVER_ENTITLEMENT_FAILED,       /*!< @brief complaint to HTTP 403.5 SERVER_ENTITLEMENT_FAILED */
    MS_EXPORT_STATUS_ERROR_CONTENT_EXPORT_DISABLED,         /*!< @brief complaint to HTTP 403.6 CONTENT_EXPORT_DISABLED */
    MS_EXPORT_STATUS_ERROR_REQUESTED_RANGE_NOT_SATISFIABLE, /*!< @brief complaint to HTTP 416 REQUESTED_RANGE_NOT_SATISFIABLE */
    MS_EXPORT_STATUS_ERROR_NOT_FOUND,                       /*!< @brief complaint to HTTP 404 NOT_FOUND */
    MS_EXPORT_STATUS_ERROR_METHOD_NOT_ALLOWED,              /*!< @brief complaint to HTTP 405 METHOD_NOT_ALLOWED */
    MS_EXPORT_STATUS_ERROR_NOT_ACCEPTABLE,                  /*!< @brief complaint to HTTP 406 NOT_ACCEPTABLE */
    MS_EXPORT_STATUS_ERROR_PROXY_AUTHENTICATION_REQUIRED,   /*!< @brief complaint to HTTP 407 PROXY_AUTHENTICATION_REQUIRED */
    MS_EXPORT_STATUS_ERROR_REQUEST_TIMEOUT,                 /*!< @brief complaint to HTTP 408 REQUEST_TIMEOUT */
    MS_EXPORT_STATUS_ERROR_CONFLICT,                        /*!< @brief complaint to HTTP 409 CONFLICT */
    MS_EXPORT_STATUS_ERROR_GONE,                            /*!< @brief complaint to HTTP 410 GONE */
    MS_EXPORT_STATUS_ERROR_LENGTH_REQUIRED,                 /*!< @brief complaint to HTTP 411 LENGTH_REQUIRED */
    MS_EXPORT_STATUS_ERROR_PRECONDITION_FAILED,             /*!< @brief complaint to HTTP 412 PRECONDITION_FAILED */
    MS_EXPORT_STATUS_ERROR_REQUEST_ENTITY_TOO_LARGE,        /*!< @brief complaint to HTTP 413 REQUEST_ENTITY_TOO_LARGE */
    MS_EXPORT_STATUS_ERROR_REQUEST_URI_TOO_LONG,            /*!< @brief complaint to HTTP 414 REQUEST_URI_TOO_LONG */
    MS_EXPORT_STATUS_ERROR_UNSUPPORTED_MEDIA_TYPE,          /*!< @brief complaint to HTTP 415 UNSUPPORTED_MEDIA_TYPE */
    MS_EXPORT_STATUS_ERROR_EXPECTATION_FAILED,              /*!< @brief complaint to HTTP 417 EXPECTATION_FAILED */
    MS_EXPORT_STATUS_ERROR_INTERNAL_SERVER_ERROR,           /*!< @brief complaint to HTTP 500 INTERNAL_SERVER_ERROR */
    MS_EXPORT_STATUS_ERROR_NOT_IMPLEMENTED,                 /*!< @brief complaint to HTTP 501 NOT_IMPLEMENTED */
    MS_EXPORT_STATUS_ERROR_BAD_GATEWAY,                     /*!< @brief complaint to HTTP 502 BAD_GATEWAY */
    MS_EXPORT_STATUS_ERROR_SERVICE_UNAVAILABLE,             /*!< @brief complaint to HTTP 503 SERVICE_UNAVAILABLE */
    MS_EXPORT_STATUS_ERROR_GATEWAY_TIMEOUT,                 /*!< @brief complaint to HTTP 504 GATEWAY_TIMEOUT */
    MS_EXPORT_STATUS_ERROR_ERROR_VERSION_NOT_SUPPORTED,     /*!< @brief complaint to HTTP 505 ERROR_VERSION_NOT_SUPPORTED */
    MS_EXPORT_STATUS_LAST                                   /*!< @brief Last value (don't use it)*/
} MS_EXPORT_STATUS;


/* MS EXPORT bytes-range request */
typedef struct _MS_EXPORT_REQUEST
{
    MS_EXPORT_OFFSET offset;
    MS_EXPORT_LENGTH length;
    XBOOL            length_infinite;
} MS_EXPORT_REQUEST;

/** struct that describes a request that arrived from the client */
typedef struct _MS_EXPORT_CLIENT_REQUEST
{
    MS_EXPORT_OFFSET offset;
    MS_EXPORT_LENGTH length;
    XBOOL            length_infinite;
    XBOOL            is_range_valid; 
    char             url[SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE + 1]; 
    XBOOL            is_url_valid;
} MS_EXPORT_CLIENT_REQUEST;

/* MS EXPORT status-response, relative to a previous bytes-range request */
typedef struct _MS_EXPORT_REQUEST_STATUS
{
    MS_EXPORT_STATUS status;         /*!< @brief the status of a bytes-range request*/
    MS_EXPORT_OFFSET       actual_offset;
    MS_EXPORT_LENGTH       actual_length;  /*!< @brief the actual number of bytes that will be provided. 
					     This number can be less or equal to the client's requested length, according to the range-status */
    MS_EXPORT_LENGTH       file_length;
} MS_EXPORT_REQUEST_STATUS;


/*****************************************************************************\
  \MS EXPORT Callback definitions
\*****************************************************************************/

/** 
 * @brief A callback function that notifies about the succcess or failure 
 *  of a write operation. 
 * 
 * @param[in] h_media_connection Media connection handle.
 * @param[in] status MS_EXPORT_STATUS_OK or MS_EXPORT_STATUS_ERROR.
 * 
 * @sa MS_EXPORT_Write, MS_EXPORT_WriteNullBytes
 */
typedef void (*MS_EXPORT_WRITE_COMPLETE_CB)(MS_EXPORT_CONN      h_media_connection,
					    MS_EXPORT_STATUS    status);

/** 
 * @brief A callback function that notifies about the succcess or failure 
 *  of a read_and_write operation. 
 * 
 * @param[in] h_media_connection Media connection handle.
 * @param[in] status MS_EXPORT_STATUS_OK / MS_EXPORT_STATUS_ERROR / MS_EXPORT_STATUS_ERROR_OUT_OF_FILE_BOUNDARIES / MS_EXPORT_STATUS_ERROR_IO
 * 
 * @sa MS_EXPORT_Read_And_Write
 */
typedef void (*MS_EXPORT_READ_WRITE_COMPLETE_CB)(MS_EXPORT_CONN      h_media_connection,
						 MS_EXPORT_STATUS    status);

/** 
 * @brief A callback function that notifies about a new request
 *  that was received from the client. 
 * 
 * @param[in] h_media_connection Media connection handle.
 * @param[in] request the request, as received from the client.
 * @param[in] status
 * @sa MS_EXPORT_WaitForRequests
 */
typedef void (*MS_EXPORT_NEW_REQUEST_CB)(MS_EXPORT_CONN             h_media_connection,
					 MS_EXPORT_CLIENT_REQUEST   request, 
					 MS_EXPORT_STATUS           status);


/* MS IMPORT status-response, relative to a previous bytes-range request */
typedef struct _MS_IMPORT_LISTENER_DATA
{
    MS_EXPORT_STATUS status;         /*!< @brief the status of a bytes-range request*/
    MS_EXPORT_LENGTH       length;  /*!< @brief the actual number of bytes that will be provided.
				      This number can be less or equal to the client's requested length, according to the range-status */
    char                   *p_user_buff; /*!< @brief the user-supplied buffer, as received in MS_IMPORT_Read function. */
} MS_IMPORT_LISTENER_DATA;

/* Callback function for MS_IMPORT_Read. The callback will be called once the read operation is done */
typedef void (*MS_IMPORT_LISTENER)(const void* p_user_data, MS_IMPORT_LISTENER_DATA data);

/* Callback function for MS_IMPORT_AllocateResources/MS_IMPORT_DestroyResources.
   The callback will be called once the resources configuration operation is done */
typedef void (*MS_IMPORT_RESOURCES_CALLBACK_FUNC)(MS_EXPORT_STATUS status,
                                                  MS_EXPORT_CONN h_media_connection);

/*****************************************************************************\
  \Functions prototypes - server-side
\*****************************************************************************/

/*===========================================================================*/
/** 
 * @brief Instructs MS to wait for requests from the client
 * 
 * @param[in] h_media_connection Media connection handle.
 * @param[in] new_request_cb the callback that should be called upon receiving of a new request.
 * 
 * @return MS_EXPORT_STATUS_OK, MS_EXPORT_STATUS_ERROR
 * 
 * @temporal synchronous 
 * @sa 
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_EXPORT_WaitForRequests(
    MS_EXPORT_CONN 			h_media_connection,
    MS_EXPORT_NEW_REQUEST_CB            new_request_cb);

    
/*===========================================================================*/
/** 
 * @brief Notifies MS about the request's validity, relative to the NFF file's boundaries.
 * 
 * @param[in] h_media_connection Media connection handle.
 * @param[in] request the original request as received from the client.
 * @param[in] req_status the status of the above request.
 * @param[in] write_complete_cb
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
/*===========================================================================*/
void MS_EXPORT_NotifyRequestStatus(
    MS_EXPORT_CONN 	 h_media_connection,
    MS_EXPORT_CLIENT_REQUEST request,
    MS_EXPORT_REQUEST_STATUS req_status,
    MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb);
    

/*===========================================================================*/
/** 
 * @brief Writes the data in the specified buffer - to the client.
 * 
 * @param[in] h_media_connection Media connection handle.
 * @param[in] p_buf 
 * @param[in] num_bytes 
 * @param[in] p_buf_aux 
 * @param[in] num_bytes_aux 
 * @param[in] write_complete_cb 
 * 
 * @return MS_EXPORT_STATUS_OK, MS_EXPORT_STATUS_ERROR
 * 
 * @temporal asynchronous, long 
 * @sa 
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_EXPORT_Write(
    MS_EXPORT_CONN 	        h_media_connection,
    char                       *p_buf,
    MS_EXPORT_LENGTH            num_bytes,
    char                       *p_buf_aux,
    MS_EXPORT_LENGTH            num_bytes_aux,
    MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb);

/*===========================================================================*/
/** 
 * @brief Writes NULL bytes, according to specified length, to the client.
 * 
 * @param h_media_connection Media connection handle.
 * @param null_length The number of null-bytes that should be sent to the client
 * @param write_complete_cb the callback that should be called when write operation is completed.
 * 
 * @return 
 * 
 * @temporal asynchronous, long 
 * @sa 
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_EXPORT_WriteNullBytes(
    MS_EXPORT_CONN 	        h_media_connection,
    MS_EXPORT_LENGTH            null_length,
    MS_EXPORT_WRITE_COMPLETE_CB write_complete_cb);


/*===========================================================================*/
/** 
 * @brief Reads the requested range of bytes from the disk and send it to the client
 * 
 * @param[in] h_media_connection Media connection handle.
 * @param[in] request the requested range
 * @param[in] read_write_complete_cb the callback that should be called when the operation is completed.
 * 
 * @return 
 * 
 * @temporal asynchronous, long 
 * @sa 
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_EXPORT_Read_And_Write(
    MS_EXPORT_CONN 	              h_media_connection,
    MS_EXPORT_REQUEST                 request,
    MS_EXPORT_READ_WRITE_COMPLETE_CB  read_write_complete_cb);


/*****************************************************************************\
  \Functions prototypes - client-side
\*****************************************************************************/

/*===========================================================================*/
/** 
 * @brief Registers a listener
 * 
 * @param listener the listener handle.
 * 
 * @return MS_EXPORT_STATUS_OK, MS_EXPORT_STATUS_ERROR
 * 
 * @temporal synchronous 
 * @sa 
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_IMPORT_RegisterResponseListener(MS_IMPORT_LISTENER listener);


/*===========================================================================*/
/** 
 * @brief Unregisters a listener
 * 
 * @param listener the listener handle.
 * 
 * @return MS_EXPORT_STATUS_OK, MS_EXPORT_STATUS_ERROR
 * 
 * @temporal synchronous 
 * @sa 
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_IMPORT_UnRegisterResponseListener(MS_IMPORT_LISTENER listener);

/*===========================================================================*/
/**
 * @brief Allocates the required resources for the client.
 *          The caller will be notified that the operation is done using the
 *          registered response listener.
 * @param h_media_connection Media connection handle.
 * @param callback_func                 callback function to return once the operation is complete
 * @return MS_EXPORT_STATUS_OK, MS_EXPORT_STATUS_ERROR
 *
 * @temporal asynchronous
 * @sa
 */
/*===========================================================================*/
     MS_EXPORT_STATUS MS_IMPORT_AllocateResources(
	 MS_EXPORT_CONN                    h_media_connection,
	 MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func);


/*===========================================================================*/
/**
 * @brief Deallocates the client's resources.
 *          The caller will be notified that the operation is done using the
 *          registered response listener.
 * @param h_media_connection Media connection handle.
 * @param callback_func                 callback function to return once the operation is complete
 * @return MS_EXPORT_STATUS_OK, MS_EXPORT_STATUS_ERROR
 *
 * @temporal asynchronous
 * @sa
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_IMPORT_DestroyResources(
    MS_EXPORT_CONN                    h_media_connection,
    MS_IMPORT_RESOURCES_CALLBACK_FUNC callback_func);


/*===========================================================================*/
/** 
 * @brief Reads the data, according to offset and length, into the user-supplied buffer - from the network.
 * 
 * @param h_media_connection Media connection handle.
 * @param p_buf              A buffer, allocated by the caller. the length of the buffer 
 *                           must be less or equals the requested num_bytes 
 * @param offset             The offset of the requested data in the file.
 * @param num_bytes          The requested number of bytes to receive.
 * @param p_user_Data        user-data, will be returned in the callback.
 * 
 * @return MS_EXPORT_STATUS_OK, MS_EXPORT_STATUS_ERROR
 * 
 * @temporal asynchronous, long 
 * @sa 
 */
/*===========================================================================*/
MS_EXPORT_STATUS MS_IMPORT_Read(
    MS_EXPORT_CONN 	    h_media_connection,
    char                    *p_buf,
    MS_EXPORT_OFFSET        offset,
    MS_EXPORT_LENGTH        num_bytes,
    void*                   p_user_data);

#endif  /* MS_EXPORT_H_ */
