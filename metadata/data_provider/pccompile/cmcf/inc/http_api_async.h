/*
    Copyright (c) NDS Limited 20010

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef _HTTP_API_ASYNC_H_
#define _HTTP_API_ASYNC_H_

#include <sys/types.h>
#include "system_common.h"
#include "systemutil_thread.h"

#include "http_api.h"


/**
 * @defgroup HTTP_API_ASYNC HTTP_API_ASYNC : HTTP client API for asynchronous requests
 *
 * In addition to the regular APIs for HTTP transfer, the HTTP component offers
 * an API for asynchronous requests including parallele queries.
 *
    @par Example Code for a basic use case.
    @par
    @code

    SYSTEM_STATUS status = HTTP_API_E_OK;
    HTTP_API_ASYNC_Handle_t *queueHandle = NULL;
    HTTP_API_Handle_t *handle = NULL;
    uint32_t max_download_with_this_queue = 0U;


    // First init the library
    status = HTTP_API_Init();
    //Check that status is ok.


    //Init the asynchrounous API.
    status = HTTP_API_ASYNC_Init();
    //Check that status is ok.


    // Create the queue hdl that will be used for download.
    queueHandle = HTTP_API_ASYNC_CreateQueue(priority_of_the_thread, &max_download_with_this_queue);
    //Check that status is ok.


    // Create a session.
    handle = HTTP_API_SessionCreate();
    //Check that status is ok.


    //Set some download option (please refers to http_api.h).
    status = HTTP_API_Setopt(handle,option,value);
    //Check that status is ok.


    // Add the download to the queue. The download will start once a slot is available.
    // Pass a callback AsyncCallback that will be called once the download is finished.
    //There is no requirement on what you should do in this callback.
    status = HTTP_API_ASYNC_Perform(queueHandle,handle,AsyncCallback,(void *)&userData);
    //Check that status is ok.


    //The download will process. And then it is finished.
    //The async callback will be called with an event and a status.
    //The event tells you if the process of the transfer was successful and not if you have your data or not.
    // => CANCEL : download was canceled by API client and no internal errors happened.
    // => ERROR : internal error occurred.
    // => SUCCEED : process of download was successful. (even if a 404 http status is returned).
    //To check that you have received your data, you have to check the status.


    //Destroy the session.
    HTTP_API_SessionDestroy(handle);


    // Destroy the queue handle
    status = HTTP_API_ASYNC_DestroyQueue(queueHandle);
    //Check that status is ok.


    //Term the async api.
    status = HTTP_API_ASYNC_Term();
    //Check that status is ok.


    // Term the library
    status = HTTP_API_Term();
    //Check that status is ok.

    @endcode
 *
 */

/** @addtogroup HTTP_API_ASYNC
  *  @{
  */


typedef void HTTP_API_ASYNC_Handle_t; /*!< @brief Handle of an asynchronous request queue. */

/*! @brief HTTP ASYNC Events */
typedef enum HTTP_API_ASYNC_Event_t
{
    HTTP_API_ASYNC_EVENT_UNDEF                 = 0, /*!< @brief  Undefined value */
    HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,        /*!< @brief  The downloading process finished successfully (http status can be something like 404) */
    HTTP_API_ASYNC_EVENT_ERROR,                     /*!< @brief  The downloading process encountered an error */
    HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED,         /*!< @brief  The downloading process was canceled by the API client and no internal errors occured */
    HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT,
    HTTP_API_ASYNC_EVENT_LAST_VALUE                 /*!< @brief  Not used */
}HTTP_API_ASYNC_Event_t;


/*! @brief  HTTP ASYNC ID */
#define HTTP_API_ASYNC_ID       (2)

/*! @brief  Maximum number of paralell downloads has been reached */
#define HTTP_API_ASYNC_E_NO_MORE_CONNECTIONS  \
        SYSTEM_MAKE_COMPONENT_STATUS(HTTP_COMP_ID, HTTP_API_ASYNC_ID, SEVERITY_FATAL, 1)    /*!< @brief Maximum number of connections reached */


#define HTTP_API_ASYNC_THR_PRIORITY_MIN		SYSTEMUTIL_THR_PRIORITY_MIN     /*!< @brief  Minimum priority of the worker thread */
#define HTTP_API_ASYNC_THR_PRIORITY_DEFAULT 5U							              /*!< @brief  Default priority of the worker thred */
#define HTTP_API_ASYNC_THR_PRIORITY_MAX		SYSTEMUTIL_THR_PRIORITY_MAX     /*!< @brief  Maximum priority of the worker thread */



/*!
 * @brief
 *  HTTP notification callback for asynchronous events
 *
 *
 * @param[in] sessionHandle handle of the request which is concerned by the event.
 * @param[in] event         Asynchronous event which is notified.
 * @param[in] status        Return status.
 * @param[in] userData      User data given by the user given during the call to HTTP_API_ASYNC_Perform().
 *
 * @see  HTTP_API_ASYNC_Perform()
 *
 * @warning
 *  This callback blocks all HTTP tranfers in the queue so it must return inmediatly.
 */
typedef void (*HTTP_API_ASYNC_NotificationCB_t) (HTTP_API_Handle_t *sessionHandle,
                                                 HTTP_API_ASYNC_Event_t event,
                                                 SYSTEM_STATUS status,
                                                 void *userData);

/*!
 * @brief
 *  Initializes the HTTP_API_ASYNC api.
 *
 * @pre     HTTP_API_Init() must have been called before.
 *
 * @see HTTP_API_ASYNC_Term()
 */
SYSTEM_STATUS HTTP_API_ASYNC_Init(void);


/*!
 * @brief
 *  Creates a worker thread with the given priority and returns a queue handle
 * @param[in]
 *  priority The priority of the worker thread created. Values should be between: HTTP_ASYNC_THR_PRIORITY_MIN and HTTP_ASYNC_THR_PRIORITY_MAX.
 * @param[out]
 *  maxDlNb Maximum download that can be performed in parallel. NULL pointer is supported as input.
 * @retval  NULL    the creation has failed. Output value of maxDlNb must be ignored.
 * @retval  !NULL   a new queue handle
 * @pre     HTTP_API_Init() must have been called before.
 * @pre     HTTP_API_ASYNC_Init() must have been called before.
 * @pre     In order to follow Fusion rules, this function must be called in the client's initialization.
 * @see
 *  HTTP_API_ASYNC_DestroyQueue()
 *
 *  A new queue handle is created.
 *  This handle can be used to perform multiple downloads in parallel in an asynchronous way.
 *  It must be destroyed when no more downloads are expected using the HTTP_API_ASYNC_DestroyQueue() function.
 */
HTTP_API_ASYNC_Handle_t *
HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb);

/*!
 * @brief
 *  Performs the actual HTTP transfer in an asynchronous way
 * @param[in]
 *  queueHandle a queue handle
 * @param[in]
 *  sessionHandle  a session handle
 * @param[in]
 *  httpAsyncCB Notification CB to be called when an event arrives
 * @param[in]
 *  userData User data to be passed to the notification CB
 * @retval  #HTTP_API_E_OK                        The session handler was successfully inserted in the download queue
 * @retval  #HTTP_API_E_INTERNAL_ERROR            Internal error: the session handler is not inserted in the download queue
 * @retval  #HTTP_API_E_OUT_OF_MEMORY             Out of memory
 * @retval  #HTTP_API_ASYNC_E_NO_MORE_CONNECTIONS Maximum number of paralell downloads has been reached
 *
 * @pre HTTP_API_ASYNC_CreateQueue() must have been called before.
 * @pre The session handle @p sessionHandle has to be created with HTTP_API_SessionCreate() and the mandatory options set.
 *
 * @see
 *  HTTP_API_Setopt(), HTTP_API_SessionCreate(), HTTP_API_ASYNC_CreateQueue()
 *
 *  This function is called after the queue handle has been created with HTTP_API_ASYNC_CreateQueue
 *  and after the session handle has been created with HTTP_API_SessionCreate().
 *  At least options HTTP_API_OPT_URL and HTTP_API_OPT_WRITEFUNCTION must have been set.
 *
 * @warning
 *  The session handle @p sessionHandle should no more be used after calling this function until the end of the http transert associated to it. The user will be notifyed when this happens with @ref HTTP_API_ASYNC_NotificationCB_t.
 *  All callbacks set using the HTTP_API_Setopt() block all HTTP tranfers in the queue so these callbacks must not be blocking.
 *
 */
SYSTEM_STATUS
HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                        HTTP_API_Handle_t *sessionHandle,
                        HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                        void *userData);

/*!
 * @brief
 *  Cancel the HTTP transfer associated to the given @p sessionHandle.
 * @param[in]
 *  queueHandle a queue handle
 * @param[in]
 *  sessionHandle  a session handle
 * @retval  #HTTP_API_E_OK                      The transfer was successfully cancelled or already finished
 * @retval  #HTTP_API_E_INTERNAL_ERROR          Internal error
 *
 * @pre HTTP_API_ASYNC_Perform() must have been called before.
 * @post The event @ref HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED will occurs.
 *
 * @see
 *  HTTP_API_ASYNC_Perform()
 *
 */
SYSTEM_STATUS
HTTP_API_ASYNC_CancelDownload( HTTP_API_ASYNC_Handle_t *queueHandle,
                               HTTP_API_Handle_t *sessionHandle);

/*!
 * @brief
 *  Releases the queue handle and all the session handles associated to it.
 * @param[in]
 *  queueHandle  a queue handle allocated by HTTP_API_ASYNC_CreateQueue()
 * @see
 *      HTTP_API_ASYNC_CreateQueue()
 *
 *      This function must be the last function to call for an HTTP queue handle.\n
 *      It is the counter part of the HTTP_API_ASYNC_CreateQueue() function and must be
 *      called with the same queue handle as input that HTTP_API_ASYNC_CreateQueue() has
 *      returned. If an invalid queue handle is passed, it is silently ignored.\n
 */
SYSTEM_STATUS
HTTP_API_ASYNC_DestroyQueue( HTTP_API_ASYNC_Handle_t *queueHandle);

/*!
 * @brief
 *  Terminates the HTTP_API_ASYNC api.
 *
 * @pre      HTTP_API_ASYNC_Init() must have been called before.
 * @pre      All HTTP_API_ASYNC_Handle_t queue handles should be destroyed using HTTP_API_ASYNC_DestroyQueue() before.
 * @post     HTTP_API_Term() can be called after.
 *
 * @see HTTP_API_ASYNC_Init(), HTTP_API_ASYNC_DestroyQueue()
 */
SYSTEM_STATUS HTTP_API_ASYNC_Term(void);

/*!
 * @brief
 *  Resets the queue handle.
 * @param[in]
 *  queueHandle  a queue handle allocated by HTTP_API_ASYNC_CreateQueue()
 * @see
 *      HTTP_API_ASYNC_CreateQueue(), HTTP_API_ASYNC_DestroyQueue()
 *
 *      This function resets the download queue created with HTTP_API_ASYNC_CreateQueue.\n
 *      It should be called when there are no more downloads in the queue.
 *      If there is any, it would be removed from the queue and an HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT would be notified in the callback.\n
 *
 *      Calling this function will make all the TCP connection stored in the cache to be closed.\n
*/
SYSTEM_STATUS
HTTP_API_ASYNC_ResetQueue( HTTP_API_ASYNC_Handle_t *queueHandle);



/** @}
    * End of group belonging (HTTP_API_ASYNC)
    */

#endif                          /* _HTTP_API_ASYNC_H_ */

