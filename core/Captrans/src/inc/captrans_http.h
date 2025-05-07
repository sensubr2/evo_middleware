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

#ifndef CAPTRANS_HTTP_H_
#define CAPTRANS_HTTP_H_

#include <stdint.h>
#include "systemlocator.h"
#include "httpserver_types.h"
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_output.h"
#include "captrans_connection.h"


/**
 * @defgroup CAPTRANS_CONTROL_types CAPTRANS Control types
 * @ingroup MediaServices
 *
 * @{
 */

#define CAPTRANS_HTTP_EVT_UNDEF            0U
#define CAPTRANS_HTTP_EVT_REQUEST_RECEIVED 1U
#define CAPTRANS_HTTP_EVT_ERROR            2U
#define CAPTRANS_HTTP_EVT_TERMINATE        3U

#define CAPTRANS_HTTP_MAX_IP_LEN    39U /* This is the lengh of a IPV6 string. */
#define CAPTRANS_HTTP_MAX_MIME_LEN  64U

/** @brief A handle that uniquely identifies a client's request for stream delivery.
 */
typedef CAPTRANS_CONNECTION_Handle CAPTRANS_HTTP_Handle;

typedef struct
{
    SYSTEMLOCATOR_Handle content_loc;
    uint8_t mime_type[CAPTRANS_HTTP_MAX_MIME_LEN];
    char destination[CAPTRANS_HTTP_MAX_IP_LEN];    /* EVO_PORT */
    CAPTRANS_CONNECTION_TYPE connection_type;
}CAPTRANS_ConnPset;

typedef struct
{
    CAPTRANS_HTTP_Handle handle;
    HTTPSERVER_API_Connection_t http_conn_handle;
    int socket_fd;
    CAPTRANS_ConnPset pset;
    uint32_t play_session_id;   /* EVO_PORT */
}CAPTRANS_HTTP_JobData;

typedef struct
{
    HTTPSERVER_API_Connection_t conn_handle;
    HTTPSERVER_API_CB_STATUS_t  status;
}CAPTRANS_HTTP_MSG_PAYLOAD;

/*===========================================================================*/
/**  @brief Performs the initialisation of the CAPTRANS_HTTP module. This
  *  includes the allocation of dynamic memory.
  *
  * @param[in] connection_request_func - calback function to call when a new request is recieved
  * @param[in] connection_closed_func - calback function to call when a connection closes
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_Init(CAPTRANS_CONNECTION_ConnectionRequest connection_request_func, CAPTRANS_CONNECTION_ConnectionClosed connection_closed_func);

/*===========================================================================*/
/**  @brief Performs the termination of the CAPTRANS_HTTP module. This
  *  includes the freeing of previously allocated dynamic memory.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_Term(void);

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS CONTROL, called when
  *  Control associates a Control Job with a HTTP request.
  *
  *  @param[in] job_handle - identifies the http job
  *  @param[in] chunk_list - data to send
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_SendData(CAPTRANS_HTTP_Handle job_handle, const CAPTRANS_UTILS_ChunkList* chunk_list);

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS CONTROL, called when
  *  Control associates a Control Job with a HTTP request. This API is different from
  *  CAPTRANS_HTTP_SendData API on the parameters. This API accepts single buffer
  *  and writes it in to socket wheres CAPTRANS_HTTP_SendData API gets linked list
  *..of buffers and writes it in to socket
  *
  *  @param[in] job_handle - identifies the http job
  *  @param[in] chunk_list - data to send
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_SendDataEx(CAPTRANS_HTTP_Handle job_handle, uint8_t    *buffer, uint32_t size_of_buffer);

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS CONTROL, called when
  *  a Control job terminates, or the request is removed from the pending queue.
  *
  *  @param[in] job_handle - identifies the http job
  *
  *  @return MPM_ESDECODE_STATUS_OK upon successful completion
  *  @return MPM_ESDECODE_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_HTTP_Close(CAPTRANS_HTTP_Handle job_handle);

/* @} */

#endif  /* CAPTRANS_HTTP_H_ */



